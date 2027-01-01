// Optional, explicitly requested city weather. No geolocation, account or local server.
(() => {
  const geo='https://geocoding-api.open-meteo.com/v1/search';
  const wx='https://api.open-meteo.com/v1/forecast';
  const check=(v,lo,hi)=>Number.isFinite(v)&&v>=lo&&v<=hi;
  const fields='temperature_2m,weather_code,cloud_cover,wind_speed_10m,wind_direction_10m';
  let active='',location=null,last=null,controller=null,next=0,failures=0;
  async function get(base,q,sig){
    const u=new URL(base); u.search=new URLSearchParams(q);
    const res=await fetch(u,{signal:sig,referrerPolicy:'no-referrer',credentials:'omit',redirect:'error'});
    if(!res.ok)throw Error('Weather service unavailable');
    return res.json()
  }
  async function load(key,setStatus){
    const abort=new AbortController();
    controller=abort;
    const tid=setTimeout(()=>abort.abort(),12500);
    try{
      if(!location){
        const {results}=await get(geo,{name:key,count:1,language:'en'},abort.signal);
        const first=results?.[0];
        if(!first||!check(first.latitude,-90,90)||!check(first.longitude,-180,180))throw Error('City not found');
        if(controller!==abort)return;
        location={lat:+first.latitude.toFixed(2),lon:+first.longitude.toFixed(2),
          name:[first.name,first.country_code].filter(Boolean).join(', ')};
      }
      const result=await get(wx,{latitude:location.lat,longitude:location.lon,current:fields,
        wind_speed_unit:'kmh',timeformat:'unixtime',forecast_days:1},abort.signal);
      const q=result.current;
      if(controller!==abort)return;
      if(!q||!check(q.temperature_2m,-100,75)||!check(q.cloud_cover,0,100)||
        !check(q.wind_speed_10m,0,450)||!check(q.wind_direction_10m,0,360)||
        !check(q.weather_code,0,99)||!check(q.time,Date.now()/1000-5400,Date.now()/1000+1200))
        throw Error('Incomplete weather');
      const code=q.weather_code,storm=code>=95,snow=(code>=71&&code<=77)||code===85||code===86;
      const rain=!snow&&(code>=51||storm);
      last={...location,temp:q.temperature_2m,cover:q.cloud_cover/100,
        rain:rain?(code<60?.45:1):0,snow:+snow,storm:+storm,
        wind:q.wind_speed_10m*(q.wind_direction_10m>=45&&q.wind_direction_10m<225?1:-1),at:Date.now()};
      next=Date.now()+900000;failures=0;
      setStatus(location.name+' · '+Math.round(last.temp)+' °C · Open-Meteo')
    }catch(error){
      if(controller!==abort)return;
      next=Date.now()+Math.min(3600000,300000*2**failures++);
      setStatus((error.message==='City not found'?'City not found':'Weather offline')+
        (last&&Date.now()-last.at<3600000?' · last reading':' · local sky'))
    }finally{
      clearTimeout(tid);if(controller===abort)controller=null
    }
  }
  function stop(){
    if(controller){const was=controller;controller=null;was.abort();next=Date.now()+15000}
  }
  window.WCWeather={
    stop,
    read(settings,notify){
      const key=settings.sky==='live'?settings.city.trim().slice(0,64):'';
      if(key!==active){
        stop();active=key;location=last=null;failures=0;next=Date.now()+1500;
        notify(key?'Looking up city…':'');
      }
      if(!key)return null;
      if(!controller&&Date.now()>=next)load(key,notify);
      return last&&Date.now()-last.at<3600000?last:null
    }
  };
})();
