// Nearby traffic from Frame Rust's fixed regional feed. Only eligible public
// callsigns go to ADSBDB. The wallpaper keeps all flight state in memory.
(() => {
  'use strict';
  const REGION='/working-clock-air.json', ROUTE='https://api.adsbdb.com/v0/callsign/';
  const INTERVAL=120000, HOUR=3600000, RAD=Math.PI/180, CENTRE=null;
  const recent=new Map();
  let next=0,controller=null,pending=null,active=null;

  function stop(){
    controller?.abort();controller=null;
    pending=active=null;
    // Keep the poll deadline and seen flights across pauses and previews.
  }
  function wait(ms,signal){
    return new Promise(resolve=>{
      const done=()=>{clearTimeout(timer);signal.removeEventListener('abort',done);resolve()};
      const timer=setTimeout(done,ms);
      signal.addEventListener('abort',done,{once:true})
    })
  }
  function retry(header,now){
    if(/^\d+$/.test(header))return Math.max(INTERVAL,1000*Number(header));
    const when=Date.parse(header);
    return when>now?Math.max(INTERVAL,when-now):900000
  }
  async function json(response,limit){
    if(!/^application\/json\b/i.test(response.headers.get('content-type'))||
       Number(response.headers.get('content-length'))>limit)return null;
    const reader=response.body.getReader(),decoder=new TextDecoder('utf-8',{fatal:true});
    let text='',size=0;
    for(;;){
      const {done,value}=await reader.read();
      if(done)return JSON.parse(text+decoder.decode());
      size+=value.byteLength;
      if(size>limit)return null;
      text+=decoder.decode(value,{stream:true})
    }
  }
  async function request(url,signal,timeout){
    const job=new AbortController(),cancel=()=>job.abort();
    signal.addEventListener('abort',cancel,{once:true});
    const timer=setTimeout(cancel,timeout);
    try{
      const response=await fetch(url,{signal:job.signal,cache:'no-store',credentials:'omit',
        redirect:'error',referrerPolicy:'no-referrer',headers:{Accept:'application/json'}});
      if(signal.aborted)return null;
      const status=response.status,now=Date.now();
      if(status===202&&url===REGION)return 'waiting';
      if(status===429||status===503)next=now+retry(response.headers.get('retry-after'),now);
      if([400,401,403].includes(status))next=now+HOUR;
      if(status!==200)return null;
      return await json(response,url===REGION?2<<20:65536)
    }catch{return null}
    finally{clearTimeout(timer);signal.removeEventListener('abort',cancel);cancel()}
  }
  async function snapshot(signal,start){
    // A cold native feed responds 202 while its background request runs.
    for(let i=0;i<14&&!signal.aborted;i++){
      const left=start+14000-Date.now();
      if(left<=0)return null;
      const data=await request(REGION,signal,Math.min(9000,left));
      if(data!=='waiting'||signal.aborted)return data;
      if(i<13)await wait(1000,signal)
    }
    return null
  }
  const {sin,cos,asin,sqrt,atan2,abs,min,max,round}=Math;
  function point(lat,lon){
    if(Number.isFinite(lat)&&Number.isFinite(lon)&&abs(lat)<=90&&abs(lon)<=180&&(lat||lon))
      return [lat,lon]
  }
  function distance(a,b){
    const u=sin((b[0]-a[0])*RAD/2),v=sin((b[1]-a[1])*RAD/2);
    return 12742*asin(min(1,sqrt(u*u+cos(a[0]*RAD)*cos(b[0]*RAD)*v*v)))
  }
  function fresh(stamp,seen){
    const age=(Date.now()-stamp)/1000;
    return age>=-5&&age<=25&&Number.isFinite(seen)&&seen>=0&&seen+max(0,age)<=25
  }
  function candidates(data){
    const matches=[];
    if(!Number.isSafeInteger(data?.now)||!Array.isArray(data.ac))return matches;
    for(const a of data.ac){
      if(a?.type!=='adsb_icao'||(a.dbFlags??a.dbflags??0)!==0||
         typeof a.category!=='string'||!/^A[1-5]$/.test(a.category)||
         (a.emergency&&a.emergency!=='none')||![0,false,null,undefined].includes(a.alert)||
         !Number.isFinite(a.alt_baro)||a.alt_baro<1||a.alt_baro>60000||
         !Number.isFinite(a.gs)||a.gs<60||a.gs>700||!Number.isFinite(a.track)||a.track<0||a.track>=360||
         !fresh(data.now,a.seen_pos)||typeof a.flight!=='string'||typeof a.hex!=='string')continue;
      const call=a.flight.trim(),plane=a.hex.toLowerCase(),pos=point(a.lat,a.lon);
      if(!/^[A-Z]{3}[0-9][A-Z0-9]{0,4}$/.test(call)||!/^[a-f0-9]{6}$/.test(plane)||
         recent.has(call)||recent.has(plane)||!pos)continue;
      const km=distance(CENTRE,pos);
      if(km<=20)matches.push({call,plane,pos,km,heading:round(a.track)%360,seen:a.seen_pos,aircraft:a})
    }
    return matches.sort((a,b)=>a.km-b.km)
  }
  const cities={
    BER:'BERLIN',FRA:'FRANKFURT',MUC:'MUNICH',CGN:'COLOGNE',NUE:'NUREMBERG',STR:'STUTTGART',
    VIE:'VIENNA',PRG:'PRAGUE',WAW:'WARSAW',CPH:'COPENHAGEN',GVA:'GENEVA',ZRH:'ZURICH',
    LHR:'LONDON',LGW:'LONDON',STN:'LONDON',LTN:'LONDON',CDG:'PARIS',ORY:'PARIS',
    AMS:'AMSTERDAM',BRU:'BRUSSELS',FCO:'ROME',MXP:'MILAN',VCE:'VENICE',LIS:'LISBON',
    ATH:'ATHENS',JFK:'NEW YORK',LGA:'NEW YORK',KEF:'REYKJAVIK'
  };
  const folds={Ł:'L',Ø:'O',Æ:'AE',Đ:'D',Œ:'OE',ẞ:'SS'};
  function label(airport){
    if(typeof airport.iata_code==='string'&&Object.hasOwn(cities,airport.iata_code))return cities[airport.iata_code];
    if(typeof airport.municipality!=='string')return '';
    const name=airport.municipality.split(/[(,/]/,1)[0].toUpperCase().normalize('NFD')
      .replace(/\p{M}/gu,'').replace(/[ŁØÆĐŒẞ]/g,ch=>folds[ch]).replace(/['’]/g,'')
      .replace(/\./g,' ').trim().replace(/\s+/g,' ');
    if(/^(NO DATA|UNKNOWN|NOT AVAILABLE|NONE|NULL|NIL|NA|TBD)$/.test(name))return '';
    return WCEvents.cityWidth(name)?name:''
  }
  function code(value,pattern){
    const text=typeof value==='string'?value.trim().toUpperCase():'';
    return pattern.test(text)&&!/^(?:NIL|UNK|NONE|NULL|UNKNOWN)$/.test(text)?text:''
  }
  function airportCode(airport){
    return code(airport.iata_code,/^[A-Z]{3}$/)||code(airport.icao_code,/^[A-Z]{4}$/)
  }
  function name(value){
    if(typeof value!=='string'||value.length>100)return '';
    const text=value.trim().replace(/\s+/g,' ');
    return /^[\p{L}\p{N}][\p{L}\p{M}\p{N} .&'’()/,+-]*$/u.test(text)&&
      !/^(?:N\/A|NONE|NULL|UNKNOWN|NO DATA)$/i.test(text)?text:''
  }
  function details(c,r,length,flown,remain){
    const a=c.aircraft;
    // readsb fields: feet, knots and feet per minute. Preserve a reported zero.
    const speed=a.gs*1.852;
    const rate=[a.baro_rate,a.geom_rate].find(n=>Number.isFinite(n)&&abs(n)<=12000);
    // Straight-line legs at the observed ground speed, without a timetable or
    // track history. Suppress estimates at low speed or implausible durations.
    const path=flown+remain,estimate=a.gs>=180&&path/speed<=24;
    return {
      call:c.call,airline:name(r.airline?.name),
      from:airportCode(r.origin),to:airportCode(r.destination),
      type:code(a.t,/^[A-Z0-9]{2,4}$/)||name(a.desc),reg:code(a.r,/^[A-Z0-9]{1,6}-?[A-Z0-9]{1,6}$/),
      altitude:round(a.alt_baro*0.3048),speed:round(speed),
      climb:rate==null?null:round(rate*0.3048/60*10)/10,
      km:round(remain),total:round(length),progress:flown/path,
      elapsed:estimate?round(flown*60/speed):null,remaining:estimate?round(remain*60/speed):null,
      near:round(c.km*10)/10
    }
  }
  function verify(c,r){
    if(!r||(r.callsign_icao||r.callsign)!==c.call||r.midpoint!=null)return null;
    const from=point(r.origin?.latitude,r.origin?.longitude);
    const to=point(r.destination?.latitude,r.destination?.longitude);
    if(!from||!to)return null;
    const city=label(r.destination),length=distance(from,to),remain=distance(c.pos,to);
    const flown=distance(c.pos,from);
    if(!city||!length||flown+remain>1.15*length+150)return null;
    const lat=c.pos[0]*RAD,y=to[0]*RAD,dx=(to[1]-c.pos[1])*RAD;
    const course=atan2(sin(dx)*cos(y),cos(lat)*sin(y)-sin(lat)*cos(y)*cos(dx))/RAD;
    if(remain>65&&abs((c.heading-course+540)%360-180)>70)return null;
    let color=0x811c9dc5;
    for(const ch of c.call)color=Math.imul(color^ch.charCodeAt(0),0x01000193);
    return {origin:label(r.origin),city,heading:c.heading,paint:color&15,info:details(c,r,length,flown,remain)}
  }
  async function poll(job,start){
    const signal=job.signal;
    try{
      for(const [key,until] of recent)if(until<=start)recent.delete(key);
      const data=await snapshot(signal,start);
      if(signal.aborted)return;
      const seen=new Set();
      let attempts=0;
      for(const c of candidates(data)){
        if(attempts===3)break;
        if(seen.has(c.call)||seen.has(c.plane))continue;
        seen.add(c.call);seen.add(c.plane);
        await wait(1100,signal);
        if(signal.aborted)return;
        if(!fresh(data.now,c.seen))continue;
        attempts++;
        const route=await request(ROUTE+c.call,signal,9000);
        if(signal.aborted||next>start+INTERVAL)return;
        if(!fresh(data.now,c.seen))continue;
        const flight=verify(c,route?.response?.flightroute);
        if(!flight)continue;
        const time=Date.now();
        pending={...flight,time};
        recent.set(c.plane,time+HOUR);recent.set(c.call,time+HOUR);
        return
      }
    }finally{if(job===controller)controller=null}
  }
  function read(enabled,blocked){
    if(!CENTRE||!enabled||document.hidden||location.protocol==='file:'){
      if(controller||pending||active)stop();
      return null
    }
    const now=Date.now();
    if(!controller&&now>=next){
      next=now+INTERVAL;
      controller=new AbortController();
      poll(controller,now)
    }
    if(active){
      active.age=(now-active.start)/1000;
      if(active.age>=14||active.age<0)active=null
    }
    if(pending&&(now-pending.time>65000||now<pending.time))pending=null;
    if(pending&&!active&&!blocked){
      const {origin,city,heading,paint,info}=pending;
      pending=null;active={origin,city,heading,paint,info,start:now,age:0}
    }
    return active
  }
  window.WCFlights={read,stop};
})();
