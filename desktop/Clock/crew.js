// Desktop adapter for the original Quad128 pixel art and 20 Hz choreography.
// All positions refer to the logical canvas. The browser only scales the final scene.
(() => {
  "use strict";
  const model = window.WCCrewData;
  const bytes = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
  model.body = bytes(model.body);
  model.walking = bytes(model.walking);
  for (const clip of model.clips) for (const actor of clip.actors) actor.data = bytes(actor.data);
  const {min,max,abs,round,floor,sin,cos} = Math;
  const unit = x => max(0,min(1,x));
  const ease = t => (t = unit(t), t*t*(3-2*t));
  const dx = [-49,-20,19,48], sx = [0,9,9,0,-9,-9,0], sy = [0,12,36,48,36,12,24];
  const masks = [63,6,91,79,102,109,125,7,127,111];
  const numbers = m => [floor(m/600),floor(m/60)%10,floor(m%60/10),m%10];
  const color = x => "#" + x.toString(16).padStart(6,"0");
  function mix(a,b,q) {
    const channel = shift => round(((a>>shift)&255)*(1-q)+((b>>shift)&255)*q);
    return (channel(16)<<16)|(channel(8)<<8)|channel(0);
  }
  function box(c,x,y,w,h,ink) {
    c.fillStyle=ink;
    c.fillRect(x,y,w,h);
  }
  function dot(c,x,y,ink) {box(c,x,y,1,1,ink)}
  const ridge = [
    [0x4b86aa,0x74c0da,0xddfcff,0xe3fdff,0xb6ecff,0x60a4cb,0x2d5779],
    [0xb66618,0xffb326,0xffe27c,0xffe792,0xffc02e,0xee860d,0x9b4711]
  ];
  let colors=[],scheme="",density=1;
  function palette(f) {
    const key=f.ice+"/"+f.gold;
    if(scheme===key) return;
    scheme=key;
    const ramps=[f.ice||"#a7dff8",f.gold||"#ffbe56"].map((str,i)=>{
      const value=parseInt(str.slice(1),16);
      if(value===[0xa7dff8,0xffbe56][i])return ridge[i];
      return [-.45,-.23,.13,.31,-.09,-.25,-.48].map(q=>mix(value,q>0?0xffffff:0,abs(q)));
    });
    colors=Array.from({length:21},(_,h)=>ramps[0].map((v,i)=>color(mix(v,ramps[1][i],h/20))));
  }
  function bar(c,x,y,a,hue,radius,depth=3) {
    a=(a+360)%180;
    const pal=colors[hue];
    if(density>1)return window.WCEnamel.draw(c,x,y,a,pal,radius,depth,density);
    if((a===0||a===90)&&depth===3) {
      for(let j=-3;j<=3;j++) {
        const d=radius-1-abs(j);
        if(!a)box(c,x-d,y+j,2*d+1,1,pal[j+3]);
        else box(c,x+j,y-d,1,2*d+1,pal[j+3]);
      }
      return;
    }
    let ca=cos(a*Math.PI/180),sa=sin(a*Math.PI/180);
    if(ca<sa){ca=-ca;sa=-sa}
    for(let i=-radius;i<=radius;i++)for(let j=-radius;j<=radius;j++){
      const u=i*ca+j*sa,v=j*ca-i*sa,row=round(abs(v));
      if(row<=depth&&radius-abs(u)>=row+.5)
        dot(c,x+i,y+j,pal[3+(v<0?-1:1)*row*(depth===1?2:1)]);
    }
  }
  function dial(f,mask) {
    f.digitMask=mask;
    const c=f.ctx;
    for(let d=0;d<4;d++)for(let j=0;j<7;j++)if(mask[d]&(1<<j))
      bar(c,f.cx+dx[d]+sx[j],f.top+sy[j],sx[j]?90:0,d<2?0:20,sx[j]?12:9);
    const ink=color(mix(0x2e5c80,0x7de1f9,.5+.5*cos((f.now%2000)*Math.PI/1000)));
    for(const y of [f.top+10,f.top+34]){
      if(density>1){
        const d=density,w=2*d;
        c.save();c.translate(f.cx,y);c.scale(1/d,1/d);
        for(let i=0;i<6*d;i++){
          const k=max(0,d+1-min(i,6*d-i-1)),span=2*(w-k);
          box(c,k-w,i,span,1,'#213352');
          if(i&&i<6*d-1)box(c,k-w+1,i,span-2,1,ink);
          if(i<d*2&&i>0)box(c,k-w+1,i,span-2,1,i<d?'#d6faff9f':'#a8feff65');
          if(i>4*d)box(c,k-w+1,i,span-2,1,'#1b345962')
        }
        box(c,2-w,d+1,1,d*2,'#deffff');c.restore();continue
      }
      box(c,f.cx-1,y,2,6,ink);box(c,f.cx-2,y+1,4,4,ink);box(c,f.cx-1,y+1,2,1,"#a4eafb");
    }
  }
  function ladder(c,x,y,end) {
    if(y>=end)return;
    if(density>1){
      const d=density,h=(end-y)*d;
      c.save();c.translate(x,y);c.scale(1/d,1/d);
      for(let i=h-2*d;i>0;i-=5*d){
        box(c,-2*d,i,5*d,d,'#243556');
        box(c,-2*d,i,5*d,1,'#ade3e5');
        for(const z of [-2,2])box(c,z*d,i,d-1,d-1,'#6b829d')
      }
      for(const z of [-3,3]){
        box(c,z*d,0,d,h,'#293556');
        box(c,z*d,0,1,h,'#b3e4eb');
        box(c,z*d+1,0,1,h,'#6b9db6');
        for(const v of [0,h-d])box(c,z*d-1,v,d+2,d,'#ffaa44')
      }
      c.restore();return
    }
    for(let i=end-2;i>y;i-=5)box(c,x-2,i,5,1,"#627e96cd");
    box(c,x-3,y,1,end-y,"#8dafb9da");box(c,x+3,y,1,end-y,"#63899cdc");
    for(const k of [-3,3]){dot(c,x+k,y,"#ffc36b");dot(c,x+k,end,"#ff923f")}
  }
  // Body data are palette indices. Transparent pixels never touch the scene.
  function person(c,x,y,dir=1,hat=0,phase=24,lean=0,grip=0) {
    if(density>1)return window.WCTeam.draw(c,x,y,dir,hat,phase,lean,grip,density);
    x=round(x);y=round(y);hat&=3;dir=dir<0?-1:1;
    phase=max(0,min(27,floor(phase)));
    const gx=grip?floor((grip-1)/10)-12:0,gy=-1-((grip-1)%10);
    const hold=grip?(gx>=lean?1:-1):0,slot=!hold?0:hold*dir<0?1:2;
    const n=model.period[hat];
    const walking=phase<12;
    const at=walking?model.start[hat]+slot*n+round(phase*n/12)%n:(hat*3+slot)*28+phase;
    const src=walking?model.walking:model.body;
    let k=at*210;
    for(let j=0;j<14;j++)for(let i=-7;i<=7;i++){
      const ink=src[k++];
      if(!ink)continue;
      const xx=x+dir*i+(j<9?lean:0),yy=y-13+j;
      dot(c,xx,yy,model.palette[ink]);

    }
    if(!grip)return;
    const x0=lean+hold,steps=max(1,abs(gx-x0),abs(gy+7));
    for(let i=0;i<=steps;i++)dot(c,x+x0+round((gx-x0)*i/steps),y-7+round((gy+7)*i/steps),"#ff8422");
    dot(c,x+gx,y+gy+1,"#29395b");dot(c,x+gx-hold,y+gy,"#ffbb6d");dot(c,x+gx,y+gy,"#fff4d2");
  }
  const canopy=[["#da3442","#ff5738","#ffc15c"],["#2269ae","#38c6d5","#a0f4ee"],
    ["#a92869","#f363b2","#ffc5da"],["#355ab3","#7d80ff","#d4d3ff"]];
  function gear(f,x,dir,hat) {
    const c=f.ctx,y=f.foot;
    if(f.day<.27&&density>1){
      const d=density,px=round((x+.5)*d)/d,py=y-11.5;
      c.save();c.translate(px,py);c.scale(dir/d,1/d);
      const glow=c.createLinearGradient(3*d,0,26*d,0);
      glow.addColorStop(0,'#ffec847d');glow.addColorStop(1,'#ffe87100');
      c.fillStyle=glow;c.beginPath();c.moveTo(d*3,-1);c.lineTo(d*26,d*4);
      c.lineTo(d*26,11*d);c.lineTo(3*d,d);c.closePath();c.fill();
      box(c,2*d,-d,d+2,2*d,'#253552');box(c,3*d-1,1-d,3,2*d-2,'#fffada');
      c.restore()
    }else if(f.day<.27){
      for(let i=1;i<=21;i++){
        const h=1+floor(i/5);
        box(c,x+dir*(i+4),y-11+floor(i*.4)-h,1,h*2+1,"rgba(255,215,119,"+(.015*(22-i))+")");
      }
      box(c,x+dir*4,y-12,1,3,"#fff5b0");
    }
    if(f.rain<.18||!f.rain)return;
    if(density>1)return window.WCTeam.canopy(c,x,y,hat,density);
    box(c,x,y-22,1,7,"#badddf");
    for(let j=0;j<5;j++){
      const radius=min(9,3+j*2);
      for(let i=-radius;i<=radius;i++)dot(c,x+i,y-21+j,canopy[hat][abs(i)*4>radius*3?0:abs(i)*3>radius?1:2]);
    }
    for(let i=-8;i<=8;i+=4)dot(c,x+i,y-16,"#ffeeb6");
  }
  const stride=(x,dir,hat)=>{
    const n=model.period[hat];
    const phase=round(((dir*x+3*hat)%n+n)%n*12/n);
    return density>1?phase%12:phase;
  };

  // Time is measured in 50 ms source frames, frame 300 is the minute boundary.
  // Source feet run from y=77 (bottom socket) to y=123 (original pavement).
  // Only extend this part of each climb. The rest of the choreography, including
  // two-person handovers, keeps its exact source timing and glove positions.
  function plan(f,before,after,seed) {
    const old=numbers(before),next=numbers(after),parts=[],actors=[];
    const extra=f.foot-f.top-101;
    const delay=round(extra*.8);
    let r=seed;
    const rand=()=>((r=Math.imul(r,1664525)+1013904223>>>0)/4294967296);
    function add(code,digit) {
      const clip=model.clips[code],full=code>=22,offset=f.cx+(full?-64:dx[digit]-112);
      const part={code,digit,clip,full,offset};
      parts.push(part);
      for(const src of clip.actors) {
        // The donor must descend, walk to the middle, hand over the bar,
        // and leave time for the receiver to climb the extra rungs.
        const shift=src.donor?-2*delay:0;
        const actor={src,part,shift,start:src.start+shift-delay,stop:src.stop+shift+delay};
        actors.push(actor);
      }
    }
    if(before===1439)add(24,0);
    else if(before===599)add(23,0);
    else if([59,659,1259].includes(before))add(22,0);
    else for(let j=0;j<4;j++)if(old[j]!==next[j]){
      const job=old[j]===5&&next[j]===0?10:old[j];
      add(job*2+floor(rand()*2),j);
    }
    const gates=f.gates,walks=[];
    for(const a of actors)for(const out of [false,true]){
      const data=a.src.data,i=out?data.length-10:0;
      const x=a.part.offset+data[i];
      const index=floor(rand()*gates.length);
      const dist=abs(x-gates[index]),side=Math.sign(gates[index]-x);
      const drop=Boolean(data[i+9]) && (f.dropPreview ? f.dropPreview===(out?'dropout':'dropin') : dist>=65 && rand()<.05);
      const t=out?a.stop:a.start;
      const leg={actor:a,out,x,index,dist,side,drop,i,t,at:t+(out?1:-1)*(dist*.8+(drop?34:0))};
      walks.push(leg);
    }
    // A depot is a shared service point. Disperse workers that would have
    // walked through the same gate together while keeping street speed fixed.
    for(let index=0;index<gates.length;index++)for(const out of [false,true]){
      const lane=walks.filter(v=>v.out===out&&v.index===index);
      const dir=out?1:-1;
      lane.sort((a,b)=>dir*(a.at-b.at));
      let prior=-Infinity;
      for(const v of lane){
        const wait=max(0,prior+9-dir*v.at);
        v.at+=dir*wait;v.t+=dir*wait;
        prior=dir*v.at;
      }
    }
    return {base:old.map(n=>masks[n]),parts,actors,walks,extra,delay};
  }
  let cache;
  function sample(f){
    const t=f.date.getSeconds()*1000+f.date.getMilliseconds();
    const m=f.date.getHours()*60+f.date.getMinutes(),future=t>=23000;
    const frame=300+(t-(future?60000:0))/50;
    const before=future?m:(m+1439)%1440,after=(before+1)%1440;
    const edge=f.now-t+(future?60000:0);
    const key=[before,edge,f.seed,f.foot,f.top,f.cx,f.dropPreview,...f.gates].join("/");
    if(!cache||cache.key!==key){
      // On a time-zone offset change the adjacent local minute can skip
      // or repeat a full hour. Keep the correct dial on both sides of that cut.
      const neighbor=new Date(f.date.getTime()+(future?60000:-60000));
      const regular=neighbor.getHours()*60+neighbor.getMinutes()===(future?after:before);
      const worker=regular?plan(f,before,after,((edge/60000)^f.seed)>>>0):
        {base:numbers(m).map(n=>masks[n]),parts:[],actors:[],walks:[]};
      cache={key,worker};
    }
    return {work:cache.worker,frame};
  }
  function doors(f) {
    density=f.detail||1;
    const result=f.gates.map(()=>0);
    if(!f.animate)return result;
    const {work,frame}=sample(f);
    for(const trip of work.walks){
      const u=(frame-trip.at)*(trip.out?-1:1);
      const level=ease((u+14)/10)*ease((26-u)/10);
      result[trip.index]=max(level,result[trip.index]);
    }
    return result;
  }
  function spark(c,x,y,age){
    if(density>1){
      const d=density,q=age/4.6;
      c.save();c.translate(x+.5,y+.5);c.scale(1/d,1/d);
      c.globalAlpha*=1-q*q;
      for(let j=0;j<10;j++){
        const a=j*2.399,l=d*(2+(4+j%5)*q),dx=cos(a),dy=sin(a);
        const m=round(d*(.25+(1-q)*(1+j%2)));
        for(let i=0;i<=m;i++){
          const u=round((l+i)*dx),v=round((l+i)*dy+q*q*d);
          box(c,u,v,1,2,i===m?'#ffffdd':j%2?'#ff8b38':'#ffdf67')
        }
      }
      c.restore();return
    }
    const shift=floor(age/1.6);
    for(const dir of [-1,1]){
      const a=4+2*shift,b=7+2*shift;
      if(shift){
        dot(c,x+dir*(a-1),y-a+1,"#fff49e73");
        dot(c,x+dir*(b-1),y+a-2,"#ff933773");
      }
      dot(c,x+dir*a,y-a,"#fff49e");dot(c,x+dir*b,y+a-1,"#ff9337");
    }
  }
  function carry(f,actor,i,x,y){
    const {src,part}=actor,data=src.data,at=data[i+9];
    if(!at)return;
    const hue=part.full?data[i+8]:part.digit<2?0:20;
    bar(f.ctx,x+data[i+5]-32-data[i],y+data[i+6]-data[i+1],data[i+7],hue,floor(at/4),at%4);
  }
  function pose(a,frame,work){
    const t=frame-a.shift,s=a.src,d=work.delay,ground=123+work.extra;
    let pos,y;
    if(t<s.up-d){pos=t+d;y=ground}
    else if(t<s.high){
      const k=(t-s.up+d)/(s.high-s.up+d);
      pos=s.up+k*(s.high-s.up);
      const head=s.data[(s.high-s.start)*10+1];
      y=round((ground+(head-ground)*k)*density)/density;
    }else if(t<=s.low){pos=t}
    else if(t<s.land+d){
      const k=(t-s.low)/(s.land-s.low+d);
      pos=s.low+k*(s.land-s.low);
      const base=s.data[(s.low-s.start)*10+1];
      y=round((base+(ground-base)*k)*density)/density;
    }else{pos=t-d;y=ground}
    const i=10*(min(s.stop,max(s.start,floor(pos)))-s.start);
    const x=a.part.offset+s.data[i],code=s.data[i+2];
    let phase=code%28;
    if(y===undefined)y=s.data[i+1];
    if(y>77&&y<ground&&phase>=12&&phase<24)phase=12+((round((ground-y)*1.2)+s.hat*3)%12);
    const dir=code<28?1:-1;
    return {i,x,y,dir,phase:phase<12?stride(x,dir,s.hat):phase};
  }
  function street(f,v,frame,pass) {
    const {actor:a,i,out,dist,side,drop}=v;
    const elapsed=(frame-v.at)*(out?-1:1);
    if(elapsed<0||(!out?frame>=a.start:frame<=a.stop))return;
    const travel=max(0,(frame-v.t)*(out?1:-1));
    const pause=dist*.4;
    const age=drop&&travel>=pause&&travel<pause+34?out?travel-pause:34-travel+pause:-1;
    const steps=travel-(drop?max(0,min(34,travel-pause)):0);
    const x=v.x+side*round(steps*1.25*density)/density,dir=out?side:-side;
    const {src,part}=a,data=src.data,hat=src.hat;
    const phase=travel>0?stride(x,dir,hat):24;
    const c=f.ctx,y=f.foot,at=data[i+9],radius=floor(at/4);
    const arm=at?Math.sign(data[i+5]-32-data[i]):0;
    const saved=c.globalAlpha;
    c.globalAlpha=saved*unit((elapsed+1)/4);
    if(pass===1&&density>1){
      box(c,x-4,y,9,1,'#12162e63');
      box(c,x-2,y,5,1,'#1014275c')
    }
    if(age<0){
      if(pass===1&&at){
        const hue=part.full?data[i+8]:part.digit<2?0:20;
        const sideX=data[i+5]-32-data[i];
        bar(c,x+sideX,y-8,-arm*(21+round(1.7*sin(phase*.5236))),hue,radius);
      }
      if(pass===2){
        const lean=abs(f.wind)>=30?-(Math.sign(f.wind))*(abs(f.wind)>=50?2:1):0;
        person(c,x,y,dir,hat,phase,lean,at?(12+arm*3)*10+6:0);
        if(!at&&travel>0&&elapsed>=8)gear(f,x+lean,dir,hat);
      }
    }else{
      const k=unit(age/6)*(1-ease((age-23)/9));
      if(pass===1){
        const hue=part.full?data[i+8]:part.digit<2?0:20;
        const bounce=age>6&&age<14?2*abs(sin((age-6)*.7854)):0;
        const stride=density>1?5:7;
        bar(c,x+arm*round(((radius===9?6:7)+stride*k)*density)/density,
            y-8+round((5*k-bounce)*density)/density,-arm*round(21*(1-k)),hue,radius);
      }else{
        const lean=age>=12&&age<30?arm:0;
        const crouch=density>1?round(4*ease((age-15)/5)*ease((31-age)/6)):0;
        const reach=age>=19||age<3?(12+arm*(density>1?4+round(3*k):4))*10+round(6-3*k):0;
        person(c,x,y,age>=4&&age<=30?arm:dir,hat,crouch?30+crouch:24,lean,reach);
        if(age>=8&&age<=20){
          const h=y-23-round(2*sin((age-8)*.262));
          box(c,x-1,h,3,5,"#f35725");box(c,x,h,1,4,"#ffe858");
          box(c,x-1,h+7,3,2,"#ffb62c");dot(c,x,h+7,"#fffce0");
        }
      }
    }
    c.globalAlpha=saved;
  }
  function draw(f) {
    density=f.detail||1;
    palette(f);
    const minutes=f.date.getHours()*60+f.date.getMinutes();
    if(!f.animate){dial(f,numbers(minutes).map(n=>masks[n]));return}
    const {work,frame}=sample(f),mask=work.base.slice(),sparks=[];
    const c=f.ctx;
    for(const part of work.parts){
      const {code,clip,full,digit}=part;
      for(let j=0;j<clip.changes.length;j++){
        const [at,row]=clip.changes[j];
        const age=frame-at+(j===1&&(code===22||code===23)?2*work.delay:0);
        if(age<0&&j)break;
        for(let i=code===22?1:0;i<row.length;i++){
          const d=full?i:digit;
          const fitted=row[i]&~mask[d];
          if(j&&age<4.6&&fitted)for(let bit=0;bit<7;bit++)if(fitted&(1<<bit))
            sparks.push([f.cx+dx[d]+sx[bit],f.top+sy[bit],age]);
          mask[d]=row[i];
        }
      }
    }
    dial(f,mask);
    const rails=new Map(),poses=[];
    for(const a of work.actors){
      const s=a.src;
      const stretch=ease((frame-(s.up+a.shift-work.delay)+8)/15)*
                    ease((s.land+a.shift+work.delay+13-frame)/13);
      if(stretch>0){
        const x=a.part.offset+s.x;
        const target=f.top-22+s.top;
        const y=round(f.foot-(f.foot-target)*stretch);
        rails.set(x,min(y,rails.get(x)??f.foot));
      }
      if(frame<a.start||frame>a.stop)continue;
      const p=pose(a,frame,work);
      p.y+=f.top-22;
      poses.push([a,p]);
    }
    for(const [x,y] of rails)ladder(c,x,y,f.foot);
    for(const [a,p] of poses)carry(f,a,p.i,p.x,p.y);
    for(const v of work.walks)street(f,v,frame,1);
    for(const v of work.walks)street(f,v,frame,2);
    for(const [a,p] of poses){
      const data=a.src.data;
      person(c,p.x,p.y,p.dir,a.src.hat,p.phase,data[p.i+3]-4,data[p.i+4]);
    }
    for(const step of sparks)spark(c,...step);
  }
  window.WCCrew={draw,doors,person,masks:f=>f.digitMask||numbers(f.date.getHours()*60+f.date.getMinutes()).map(n=>masks[n])};
})();
