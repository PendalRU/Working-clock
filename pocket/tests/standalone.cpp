#include "Scene.hpp"
#include "OpenMeteo.hpp"
#include <cassert>
#include <cstring>

int main() {
  using crew::OpenMeteo;
  using pixel::wide_detail::label;
  for (int code=0; code<=99; ++code) {
    const auto kind=OpenMeteo::map(code);
    if (!kind)continue;
    assert(label(kind,false)!="NO DATA");
    assert(label(kind,true)!="NO DATA");
  }
  assert(label(OpenMeteo::map(0),false)=="SUNNY");
  assert(label(OpenMeteo::map(0),true)=="CLEAR");

  // A late-evening request must include the following morning and afternoon.
  constexpr int64_t day=1800000000LL/86400*86400;
  constexpr int64_t now=day+19*3600+1800;
  struct Local {int hour,minute,day_of_week;};
  auto local=[](int64_t t) {
    return Local{int((t/3600)%24),int((t/60)%60),int((t/86400+4)%7)+1};
  };
  OpenMeteo::Hour rows[]={{day+20*3600,0,9.5f},{day+32*3600,61,8.5f},{day+38*3600,2,13}};
  auto &weather=crew::meteo;
  auto &feed=crew::forecast::feed;
  weather.tick(0,now,true,50,5,true,false);
  assert(weather.accept({now,0,10,90,5,11.5f},now,0));
  assert(weather.fresh(1) && weather.temperature==11.5f);
  assert(OpenMeteo::outlook(rows,3,now,local));
  const auto page=feed.page(now,local,50,5);
  assert(page.any && page.cols[0].hour==20 && page.cols[1].hour==8 && page.cols[2].hour==14);
  assert(page.cols[0].day!=page.cols[1].day && page.cols[1].day==page.cols[2].day);
  assert(page.cols[2].sample.tenths==130);
  assert(!std::strcmp(page.cols[1].sample.condition,"rainy"));
  pixel::Panel p;
  pixel::weatherCard(p,0,weather.condition(),weather.temperature,weather.windKmh,page);
  weather.tick(1000,now+1,false,50,5,true,false);
  assert(!weather.fresh(1000) && !feed.page(now+1,local).any);
  std::puts("Standalone weather symbols, forecast across midnight and opt-out passed.");
}
