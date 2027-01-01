// Working Clock • Skyline. Coordinates are logical pixels throughout the scene.
(() => {
  'use strict';
  const {min,max,sin,cos,abs,round,ceil,floor,PI}=Math;
  const clamp=(n,lo=0,hi=1)=>max(lo,min(hi,n));
  const ease=x=>{x=clamp(x);return x*x*(3-2*x)};
  const mix=(a,b,t)=>a+(b-a)*t;
  const mod=(a,b)=>a-b*floor(a/b);
  const c=document.getElementById('skyline'),stage=document.getElementById('stage');
  const ctx=c.getContext('2d',{alpha:false});
  const controls=window.WCControls,s=controls.settings;
  const f={ctx,t:0,dt:0,wind:0,cover:0,rain:0,snow:0,storm:0};
  let layoutPending=true,was=0,raf=0,next=0;
  function fit(){
    const bounds=stage.getBoundingClientRect();
    // Use the physical pixel grid at fractional Windows display scales.
    const dpr=window.__frameBridge?window.devicePixelRatio||1:1;
    const vw=Math.round(bounds.width*dpr),vh=Math.round(bounds.height*dpr);
    if(vw<1||vh<1)return false;
    const target=18000/s.zoom;
    // Each canvas pixel occupies the same square on screen. Crop only subpixel remainders.
    let scale=max(1,round(vh/target));
    if(vh/scale<144&&scale>1)scale--;
    if(vh/scale>270)scale++;
    let h=ceil(vh/scale),w=ceil(vw/scale);
    if(h<144||h>270||w<204||w>960||controls.lab){
      h=clamp(round(target),144,270);w=round(h*vw/vh);
      if(w<204){w=204;h=round(w*vh/vw)}
      if(w>960){w=960;h=round(w*vh/vw)}
      h=clamp(h,128,390);scale=max(vw/w,vh/h)
    }
    const cw=w*scale,ch=h*scale;
    c.style.width=cw/dpr+'px';c.style.height=ch/dpr+'px';
    c.style.left=Math.floor((vw-cw)/2)/dpr+'px';c.style.top=Math.floor((vh-ch)/2)/dpr+'px';
    // Keep clock and walkway geometry intact, with a second, finer pixel grid
    // for the city. At native monitor sizes each subpixel has an integer scale.
    let detail=+s.detail;
    if(!controls.lab&&Number.isInteger(scale)&&scale>=2)
      while(detail>1&&scale%detail!==0)--detail;
    if(detail===1&&+s.detail>1)detail=Math.min(+s.detail,scale>=3?3:2);
    if(c.width!==w*detail||c.height!==h*detail){c.width=w*detail;c.height=h*detail}
    ctx.setTransform(detail,0,0,detail,0,0);ctx.imageSmoothingEnabled=false;
    const foot=h-4-round(h*s.clearance/100);
    const cx=round(mix(80,w-81,s.clockx/100));
    const top=round(mix(max(22,foot-192),max(22,min(foot-95,foot*.34)),s.clocky/100));
    const gates=[];
    for(const dir of [-1,1]){
      const x=round((cx+dir*108)/8)*8;
      if(x>=23&&x<=w-24)gates.push(x)
    }
    if(!gates.length)gates.push(cx<w/2?w-24:23);
    // A very tall or wide viewport can crop the logical canvas at both edges.
    const insetX=ceil(max(0,(cw-vw)/2)*detail/scale);
    const insetY=ceil(max(0,(ch-vh)/2)*detail/scale);
    Object.assign(f,{w,h,cx,top,foot,gates,scale,detail,insetX,insetY});
    controls.dims(c.width+' × '+c.height+' px  ·  '+gates.length+(gates.length===1?' depot':' depots'));
    layoutPending=false;
    return true
  }
  const tau=PI*2,rad=PI/180;
  function sky(location){
    const d=f.date;
    const hour=d.getHours()+d.getMinutes()/60+d.getSeconds()/3600;
    const civil=Date.UTC(d.getFullYear(),d.getMonth(),d.getDate());
    const doy=(civil-Date.UTC(d.getFullYear(),0,0))/86400000;
    const a=location?location.lat*rad:49*rad;
    const dec=23.44*rad*sin(tau*(doy-81)/365.2422);
    const b=tau*(doy-81)/364;
    const equation=9.87*sin(2*b)-7.53*cos(b)-1.5*sin(b);
    const time=location?mod(hour+d.getTimezoneOffset()/60+location.lon/15+equation/60,24):hour;
    const noon=sin(a)*sin(dec)+cos(a)*cos(dec);
    const z=sin(a)*sin(dec)-cos(a)*cos(dec)*cos(tau*time/24);
    const angle=Math.asin(clamp(z,-1,1))/rad;
    f.day=ease((angle+5)/20);f.dusk=(1-ease(abs(angle-1)/12))*(1-f.day*.55);
    const edge=Math.acos(clamp(-Math.tan(a)*Math.tan(dec),-1,1))*12/PI;
    const arc=(t,r)=>round(f.w*(.5+.47*clamp((t-12)/max(1,r),-1,1)));
    const horizon=f.foot-31,high=f.foot*.70;
    f.sunX=arc(time,edge);
    f.sunY=angle< -2?Infinity:horizon-high*clamp(z/max(.08,noon));
    f.moonPhase=mod((f.now-947182440000)/86400000/29.530588853,1);
    const mt=mod(time-f.moonPhase*24,24);
    f.moonX=arc(mt,6);
    f.moonY=mt<6||mt>18?Infinity:horizon-high*sin((mt-6)*PI/12);
    if(s.light!=='auto'){
      f.day=s.light==='day'?1:0;f.dusk=s.light==='sunset'?1:0;
      f.sunX=f.w*.215;f.sunY=f.day?f.foot*.29:f.dusk?f.foot-57:Infinity;
      f.moonX=f.w*.75;f.moonY=s.light==='night'?f.foot*.22:Infinity
    }
  }
  const weather={fair:[.32,0,0,0],clear:[0,0,0,0],cloudy:[.98,0,0,0],rain:[.92,1,0,0],
    thunder:[1,1,0,1],snow:[.86,0,1,0]};
  let target,current,startAt,duration,mode='';
  let lastReading=null,checkAt=0,prevCity='';
  function atmosphere(){
    const cityKey=s.sky+'/'+s.city;
    if(checkAt<=f.t||prevCity!==cityKey){
      lastReading=window.WCWeather.read(s,controls.notify);
      checkAt=f.t+1;prevCity=cityKey
    }
    const q=lastReading;
    sky(q);
    f.temp=q?q.temp:null;
    const wt=weather[s.sky]||weather.fair;
    const key=cityKey+'/'+(q?q.at:0)+'/'+s.wind;
    if(mode!==key){
      const live=!!target&&s.sky==='live'&&mode.startsWith('live/');
      mode=key;
      current=target?{cover:f.cover,wind:f.wind,rain:f.rain,snow:f.snow,storm:f.storm}:null;
      target=q||{cover:wt[0],rain:wt[1],snow:wt[2],storm:wt[3],wind:s.wind};
      duration=!current?0:live&&q&&f.temp!==null&&startAt+5<f.t?120:controls.lab?2:10;
      startAt=f.t
    }
    const v=duration?clamp((f.t-startAt)/duration):1;
    for(const field of ['wind','cover','rain','snow','storm']){
      if(v===1){f[field]=target[field];continue}
      const isCloud=field==='cover',goingUp=target[field]>current[field];
      const wt=field==='wind'?v:goingUp===isCloud?v/.78:(v-.22)/.78;
      f[field]=mix(current[field],target[field],ease(wt))
    }
  }
  // Keep a jittered lane per particle in each depth layer. Reusing the same
  // linear sequence for x and y makes diagonals line up on wide screens.
  function noise(x){
    x=Math.imul(x^(x>>>16),0x7feb352d);
    x=Math.imul(x^(x>>>15),0x846ca68b);
    return ((x^(x>>>16))>>>0)/4294967296
  }
  function particles(snow){
    const d=f.detail,area=(f.w+16)*f.foot;
    const count=ceil(area*(snow?(.74+.26*d)/480:(.36+.64*d)/500)/3);
    const field=[];
    let seed=f.seed*16384+(snow?8192:0);
    const random=()=>noise(++seed);
    for(let layer=0;layer<3;layer++){
      const depth=.75+layer*.2;
      for(let i=0;i<count;i++){
        const speed=snow?9+layer*4+random()*5:62+layer*19+random()*20;
        const size=snow?max(1,round(d*(.25+layer*.25+random()*.35))):
          round(d*(2.5+layer*1.1+random()*1.5));
        field.push({lane:i,count,depth,speed,size,key:floor(random()*0x7fffffff),
          phase:random(),start:random()*.94,alpha:.34+layer*.13+random()*.12});
      }
    }
    return field
  }
  // Rasterize a tapered trail in whole art pixels. Group vertical runs so
  // calm rain only takes two fills and strong winds still have no gaps.
  function streak(x,y,n,slope,alpha){
    let start=0,px=0;
    const fade=ceil(n*.6);
    ctx.globalAlpha=alpha;
    for(let j=1;j<=n;j++){
      const dx=round(j*slope);
      if(dx===px&&j!==n&&j!==fade)continue;
      ctx.fillRect(x-px,y-j+1,1,j-start);
      if(j===fade)ctx.globalAlpha=alpha*.48;
      start=j;px=dx
    }
  }
  let drift=0,fieldKey='',drops,flakes;
  function precipitation(){
    if(f.rain<.003&&f.snow<.003)return;
    const d=f.detail,width=f.w+16,ground=(f.foot+1)*d;
    const key=[f.w,f.foot,d,f.seed].join('/');
    if(fieldKey!==key){fieldKey=key;drops=particles(false);flakes=particles(true)}
    const wind=clamp(f.wind*1.08,-80,80);
    drift+=f.dt*wind;
    ctx.save();ctx.setTransform(1,0,0,1,0,0);
    ctx.beginPath();ctx.rect(0,0,f.w*d,ground);ctx.clip();
    ctx.fillStyle='#cef1ff';
    if(f.rain>0)for(const p of drops){
      if(f.rain<=p.start)continue;
      const span=ground+p.size,pass=p.phase+f.t*p.speed*d/span,lap=floor(pass);
      const y=floor((pass-lap)*span);
      const u=(p.lane+noise(p.key+lap))*width/p.count;
      const x=floor((mod(u+drift*p.depth,width)-8)*d);
      const alpha=p.alpha*min(1,(f.rain-p.start)/.06);
      streak(x,y,p.size,wind*p.depth/p.speed,alpha)
    }
    ctx.fillStyle='#fff9ee';
    if(f.snow>0)for(const p of flakes){
      if(f.snow<=p.start)continue;
      const n=p.size,span=ground+n,pass=p.phase+f.t*p.speed*d/span,lap=floor(pass);
      const y=floor((pass-lap)*span)-n;
      const u=(p.lane+noise(p.key+lap))*width/p.count;
      const sway=4*sin(p.start*tau+f.t*p.speed*.06);
      const x=floor((mod(u+drift*p.depth*.8+sway,width)-8)*d);
      ctx.globalAlpha=(p.alpha+.19)*min(1,(f.snow-p.start)/.06);
      if(n<3)ctx.fillRect(x,y,n,n);
      else {ctx.fillRect(x+1,y,n-2,n);ctx.fillRect(x,y+1,n,n-2)}
    }
    ctx.restore()
  }
  const weekdays=['SUN','MON','TUE','WED','THU','FRI','SAT'];
  // The calendar only changes at midnight, on a weather update or on a
  // palette change. Stamp it at the same integer scale as the digits.
  const calendar=document.createElement('canvas');
  calendar.width=156;calendar.height=15;
  const label=calendar.getContext('2d');
  let dateKey='';
  function header(){
    if(!s.calendar)return;
    const font=window.WCCrewData.font;
    if(!font)return;
    const d=f.date,two=n=>String(n).padStart(2,'0');
    const date=two(d.getDate())+'.'+two(d.getMonth()+1);
    const temp=f.temp!==null?round(f.temp)+'°':'';
    const key=[temp,d.getDay(),date,f.gold,f.ice].join('/');
    function word(str,x,ink){
      for(const ch of str){
        const index='0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.-°'.indexOf(ch);
        for(let v=0;v<14;v++){
          const bits=font[14*index+v];
          for(let u=0;u<10;u++)if(bits>>u&1){
            label.fillStyle='#0611288a';label.fillRect(x+u+1,v+1,1,1);
            label.fillStyle=ink;label.fillRect(x+u,v,1,1)
          }
        }
        x+=index===36?6:index===38?8:12
      }
    }
    if(dateKey!==key){
      label.clearRect(0,0,calendar.width,calendar.height);
      if(temp)word(temp,0,f.gold);
      word(weekdays[d.getDay()],temp?50:24,'#85e9ec');
      word(date,temp?100:77,f.ice);
      dateKey=key
    }
    ctx.drawImage(calendar,f.cx-76,f.top-21)
  }
  function draw(ts){
    if(layoutPending&&!fit())return;
    f.dt=was?min(.2,max(0,(ts-was)/1000)):0;was=ts;
    f.now=controls.clock();f.date=new Date(f.now);f.t+=f.dt;
    f.ice=s.hours;f.gold=s.minutes;f.animate=s.animate;f.events=s.events;f.eventPreview=controls.eventPreview;
    f.lights=s.lights;f.celestial=s.celestial;f.season=s.season;f.seconds=s.seconds;f.seed=s.seed;
    f.newYear=s.newyear;f.music=controls.music;
    atmosphere();window.WCScenes.begin(f,s);
    window.WCCity.draw(f);
    window.WCScenes.behind(f);
    if(f.detail>1)window.WCPromenade?.draw(f);
    window.WCStreet.draw(f);
    window.WCScenes.street(f);
    precipitation();
    const opacity=WCScenes.opacity;
    if(opacity>0){
      ctx.save();ctx.globalAlpha=opacity;header();window.WCCrew.draw(f);ctx.restore()
    }
    WCScenes.front(f);
    WCFlightBoard.draw(f,s)
  }
  function frame(ts){
    raf=0;if(controls.paused)return;
    const stride=1000/controls.fps;
    if(ts+.5>=next){
      next=ts-next>stride?ts+stride:next+stride;
      draw(ts)
    }
    raf=requestAnimationFrame(frame)
  }
  function wake(){
    next=was=0;checkAt=0;
    if(!raf&&!controls.paused)raf=requestAnimationFrame(frame)
  }
  function resize(){layoutPending=true;next=0}
  window.WCApp={wake,layout:resize};
  document.addEventListener('visibilitychange',()=>{
    if(controls.paused){window.WCWeather.stop();window.WCFlights.stop()}else wake()
  });
  new ResizeObserver(resize).observe(stage);
  window.addEventListener('resize',resize);
  c.addEventListener('click',e=>{
    if(controls.noUI)return;
    const rect=c.getBoundingClientRect();
    const x=(e.clientX-rect.left)*f.w/rect.width,y=(e.clientY-rect.top)*f.h/rect.height;
    if(abs(x-f.cx)<69&&y>=f.top-23&&y<=f.top+53)controls.open()
  });
  wake()
})();
