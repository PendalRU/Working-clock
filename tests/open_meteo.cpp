#include <cassert>
#include <cmath>
#include <cstring>
#include "OpenMeteo.hpp"
#include "WeatherFeed.hpp"

int main() {
  using crew::Weather;
  using crew::OpenMeteo;
  using crew::fromCondition;
  for (int c:{0,1,2,3}) assert(fromCondition(OpenMeteo::map(c))==Weather::Clear);
  for (int c:{45,48}) assert(fromCondition(OpenMeteo::map(c))==Weather::Fog);
  for (int c:{51,53,55,56,57,61,63,66,80,81}) assert(fromCondition(OpenMeteo::map(c))==Weather::Rain);
  for (int c:{65,67,82}) assert(fromCondition(OpenMeteo::map(c))==Weather::Downpour);
  for (int c:{71,73,75,77,85,86}) assert(fromCondition(OpenMeteo::map(c))==Weather::Snow);
  for (int c:{95,96,97,99}) assert(fromCondition(OpenMeteo::map(c))==Weather::Lightning);
  assert(!OpenMeteo::map(-1) && !OpenMeteo::map(100));
  assert(!std::strcmp(OpenMeteo::map(0),"sunny") && !std::strcmp(OpenMeteo::map(1),"sunny"));
  OpenMeteo feed;
  constexpr int64_t utc=1800000000;
  constexpr uint32_t ms=UINT32_MAX-9000;
  assert(!std::strcmp(feed.tick(ms,utc,false,1,1,true,false),"Open-Meteo off"));
  assert(!std::strcmp(feed.tick(ms,utc,true,0,0,true,false),"Set weather coordinates"));
  assert(!std::strcmp(feed.tick(ms,0,true,1,1,true,false),"Waiting for time"));
  assert(!std::strcmp(feed.tick(ms,utc,true,1,1,false,false),"Waiting for Wi-Fi"));
  assert(!feed.fresh(ms));
  assert(feed.accept({utc-900,75,10,120,87},utc,ms));
  assert(feed.fresh(ms+1799999) && !feed.fresh(ms+1800000));
  assert(feed.windKmh==10 && feed.bearing==120 && feed.cover==87);
  assert(!feed.accept({utc,0,NAN,0,0},utc,ms));
  assert(!feed.accept({utc,0,0,361,0},utc,ms));
  assert(!feed.accept({utc,0,0,0,-1},utc,ms));
  assert(!feed.accept({utc+301,0,0,0,0},utc,ms));
  assert(!feed.accept({utc-2700,0,0,0,0},utc,ms));
  assert(!feed.accept({utc,100,0,0,0},utc,ms));
  assert(fromCondition(feed.condition())==Weather::Snow);
  assert(std::strstr(feed.tick(ms+11,utc,true,1,1,false,false),"cached"));
  feed.tick(ms+12,utc,true,1,2,true,false);
  assert(!feed.fresh(ms+12));
  assert(feed.accept({utc,3,7,90,82},utc,ms+15));
  feed.tick(ms+20,utc,false,1,2,true,false);
  assert(!feed.fresh(ms+20));
  // 08:00, 14:00, 20:00 local with UTC+1. Ignore the wrong hours and invalid rows.
  constexpr int64_t day=1800000000LL/86400*86400;
  OpenMeteo::Hour rows[]={{day+3600,51,5},{day+7*3600,75,-2.5f},{day+13*3600,1,7},
                           {day+19*3600,2,4.2f},{day+25*3600,70,NAN}};
  struct Local {int hour,minute,day_of_week;};
  auto local=[](int64_t t){return Local{int((t/3600+1)%24),0,1};};
  assert(OpenMeteo::outlook(rows,5,day,local));
  auto page=crew::forecast::feed.page(day,local);
  assert(page.any && page.cols[0].sample.tenths==-25 && page.cols[2].sample.tenths==42);
  assert(!std::strcmp(page.cols[0].sample.condition,"snowy"));
  assert(!std::strcmp(page.cols[1].sample.condition,"sunny"));
  assert(!crew::forecast::feed.page(day+90*60,local).any);
  std::puts("Open-Meteo weather codes, expiry, wraparound, offline and location changes OK");
}
