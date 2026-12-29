#include "WeatherFeed.hpp"
#include <cassert>
#include <cstdio>
using namespace crew;
int main() {
  WeatherFeed feed;
  assert(feed.condition(0,true)==Weather::Clear);
  for(auto value : {"unknown","unavailable","sunny","clear-night","partlycloudy",
                     "windy-variant","cloudy","windy","exceptional","", "rain"}) {
    feed.receive(value);
    assert(feed.condition(0,true)==Weather::Clear);
  }
  assert(fromCondition("snowy-rainy")==Weather::Sleet);
  assert(fromCondition("pouring")==Weather::Downpour);
  assert(fromCondition("lightning")==Weather::DryStorm);
  assert(fromCondition("lightning-rainy")==Weather::Lightning);
  assert(fromCondition("fog")==Weather::Fog);
  feed.receive("rainy");
  assert(feed.condition(0,true)==Weather::Rain);
  assert(feed.condition(1,true)==Weather::Clear);
  assert(feed.condition(0,false)==Weather::Clear);
  assert(feed.condition(0,true)==Weather::Clear);
  feed.receive("snowy");
  assert(feed.condition(0,true)==Weather::Snow);
  for (auto value : {"rainy","snowy","pouring","lightning","snowy-rainy","fog","lightning-rainy"}) {
    feed.receive(value);
    assert(feed.condition(1,true)==Weather::Clear && !feed.clouds(1,true));
    assert(feed.condition(2,true)==Weather::Clear && feed.clouds(2,true));
    assert(!feed.clouds(3,true) && !feed.clouds(0,false) && feed.clouds(0,true));
    auto kind=fromCondition(value);
    Weather only=kind==Weather::Lightning?Weather::Rain:
        (kind==Weather::Fog || kind==Weather::DryStorm)?Weather::Clear:kind;
    assert(feed.condition(3,true)==only && feed.condition(0,true)==kind);
  }
  for (auto start : {2000u, 0xfffffff0u}) for (size_t base=0;base<4;++base) {
    feed.started=start;
    assert(feed.mode(base,base,start+30001)==base);
    for (auto i : {4u,5u}) {
      assert(feed.mode(i,base,start+29999)==i);
      assert(feed.mode(i,base,start+30000)==base);
      assert(feed.condition(i,false)==(i==4?Weather::Rain:Weather::Snow));
    }
  }
  assert(feed.mode(25,255,1)==0);
  puts("Weather mapping, loss of subscription, temporary modes and wraparound passed");
}
