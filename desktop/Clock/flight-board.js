// River District / flight information display. All lettering is drawn on the
// city's integer art grid. Cache the enamel board for the life of one flight.
(() => {
  'use strict';
  const {min,max,round,floor}=Math, finite=Number.isFinite;
  const ink='#0e1c32',shade='#14273d',strip='#203852',rim='#54728a',line='#33536a';
  const white='#fff4d8',gold='#ffbc63',cool='#a8c6d9',mint='#63e4cd';
  const glyphs={
    A:[14,17,17,31,17,17,17],B:[30,17,17,30,17,17,30],C:[15,16,16,16,16,16,15],
    D:[30,17,17,17,17,17,30],E:[31,16,16,30,16,16,31],F:[31,16,16,30,16,16,16],
    G:[15,16,16,23,17,17,15],H:[17,17,17,31,17,17,17],I:[7,2,2,2,2,2,7],
    J:[7,2,2,2,2,18,12],K:[17,18,20,24,20,18,17],L:[16,16,16,16,16,16,31],
    M:[17,27,21,21,17,17,17],N:[17,25,25,21,19,19,17],O:[14,17,17,17,17,17,14],
    P:[30,17,17,30,16,16,16],Q:[14,17,17,17,21,18,13],R:[30,17,17,30,20,18,17],
    S:[15,16,16,14,1,1,30],T:[31,4,4,4,4,4,4],U:[17,17,17,17,17,17,14],
    V:[17,17,17,17,17,10,4],W:[17,17,17,21,21,21,10],X:[17,17,10,4,10,17,17],
    Y:[17,17,10,4,4,4,4],Z:[31,1,2,4,8,16,31],
    0:[14,17,17,17,17,17,14],1:[4,12,4,4,4,4,14],2:[14,17,1,2,4,8,31],
    3:[30,1,1,14,1,1,30],4:[2,6,10,18,31,2,2],5:[31,16,16,30,1,1,30],
    6:[14,16,16,30,17,17,14],7:[31,1,2,4,8,8,8],8:[14,17,17,14,17,17,14],
    9:[14,17,17,15,1,1,14],'-':[0,0,0,31,0,0,0],'.':[0,0,0,0,0,3,3],
    ':':[0,3,3,0,3,3,0],'/':[1,1,2,4,8,16,16],'%':[25,26,2,4,8,11,19],
    '°':[6,9,9,6,0,0,0],'+':[0,4,4,31,4,4,0],'~':[0,0,9,21,18,0,0],
    '&':[12,18,20,8,21,18,13],"'":[2,2,4,0,0,0,0],'>':[0,8,4,2,4,8,0]
  };
  const cw=ch=>ch===' '?3:ch==='I'?4:":.'".includes(ch)?3:ch==='°'?5:6;
  function width(s){let w=0;for(const c of s)w+=cw(c);return max(0,w-1)}
  function duration(n){
    if(!finite(n)||n<0)return '--:--';
    n=round(n);
    return floor(n/60)+':'+String(n%60).padStart(2,'0')
  }
  // An airport's IATA/ICAO code and the city are distinct. Never invent
  // an airport for an unrecognised city. Keep unknown fields optional.
  function board(flight,W,H){
    const data=flight.info||{},sample=!!flight.example;
    const c=document.createElement('canvas');c.width=W;c.height=H;
    const g=c.getContext('2d');
    const box=(x,y,w,h,t)=>{g.fillStyle=t;g.fillRect(round(x),round(y),round(w),round(h))};
    const text=(s,x,y,space,q=1,color=white,align='left')=>{
      s=String(s||'').toUpperCase().normalize('NFD').replace(/\p{M}/gu,'')
        .replace(/[^A-Z0-9 °%&.'~+:/>-]/g,' ').trim();
      if(!s||space<6)return;
      q=max(1,min(q,floor(space/width(s))));
      if(width(s)>space){
        if(space<11)return;
        while(s&&width(s+'..')>space)s=s.slice(0,-1);
        s=s.trimEnd()+'..'
      }
      const dx=space-width(s)*q;
      x=round(x+(align==='center'?dx/2:align==='right'?dx:0));y=round(y-3.5*q);
      for(const ch of s){
        const bits=glyphs[ch],w=cw(ch)-1;
        if(bits)for(let j=0;j<7;j++)for(let i=0;i<w;i++)
          if(bits[j]>>(w-i-1)&1)box(x+q*i,y+q*j,q,q,color);
        x+=q*(w+1)
      }
    };
    const center=(s,x,y,w,q,t)=>text(s,x,y,w,q,t,'center');
    const end=(s,x,y,w,q,t)=>text(s,x,y,w,q,t,'right');
    const call=data.call||'FLIGHT',origin=flight.origin||data.from||'DEPARTURE',dest=flight.city;
    const track=finite(flight.heading)?round(flight.heading)%360:null;
    const heading=track===null?'--':String(track).padStart(3,'0')+'°';
    const alt=finite(data.altitude)?String(round(data.altitude)):'--';
    const speed=finite(data.speed)?String(round(data.speed)):'--';
    const pct=finite(data.progress)?max(0,min(1,data.progress)):null;
    const left=finite(data.km)?round(data.km)+' KM LEFT':'';
    const time=duration(data.remaining);
    const tiny=H<69;
    function bevel(n,t){
      const cut=tiny?2:4;
      box(n+cut,n,W-2*(n+cut),H-2*n,t);
      box(n,n+cut,cut,H-2*(n+cut),t);box(W-cut-n,n+cut,cut,H-2*(n+cut),t);
      if(!tiny)for(const x of [n+2,W-n-4])box(x,n+2,2,H-2*n-4,t)
    }
    bevel(0,'#071327');bevel(1,rim);bevel(2,ink);
    box(6,1,W-12,1,'#93a7ac');box(6,H-2,W-12,1,'#2c415f');
    if(tiny){
      const note=call+'  '+(sample?'DEMO':'LIVE');
      text(note,6,8,W-12,1,gold);
      center(origin+' > '+dest,5,19,W-10,1,white);
      if(H>=36)center(left+(finite(data.remaining)?'  EST '+time:''),5,30,W-10,1,mint);
      if(H>=47)center(alt+' M   '+speed+' KM/H   '+heading,5,41,W-10,1,cool);
      return c
    }
    const full=W>=400&&H>=110;
    const bar=full?26:18,margin=full?12:8,mid=round(W/2);
    box(3,5,W-6,bar-5,strip);box(5,3,W-10,2,strip);
    box(3,bar,W-6,1,'#40627b');
    const idWidth=full?max(80,width(call)*2+18):max(52,width(call)+10);
    box(5,4,idWidth,bar-5,gold);
    for(let i=0;i<bar-5;i++)box(5+idWidth,i+4,floor((bar-5-i)*.42),1,gold);
    center(call,6,(bar+4)/2,idWidth-2,full?2:1,ink);
    const sx=idWidth+(full?23:16),sw=W-59-sx;
    const airline=data.airline||'';
    const equipment=[data.type,(full||!airline)&&data.reg].filter(Boolean).join('  ');
    const reserve=min(width(equipment),airline?floor(sw*.46):sw);
    text(airline,sx,(bar+4)/2,sw-(equipment?reserve+10:0),full?2:1,white);
    if(equipment)end(equipment,sx+sw-reserve,(bar+4)/2,reserve,1,cool);
    box(W-52,7,1,bar-11,rim);
    end(sample?'DEMO':'LIVE',W-37,(bar+4)/2,26,1,sample?gold:mint);
    box(W-44,floor(bar/2),5,5,sample?gold:mint);
    if(!full){
      const span=mid-16;
      text(origin,margin,31,span,2,white);
      end(dest,W-margin-span,31,span,2,white);
      center('>',mid-6,31,12,2,gold);
      box(5,43,W-10,1,line);
      center([data.from,left,data.to].filter(Boolean).join('   '),margin,52,W-2*margin,1,mint);
      center(alt+' M   '+speed+' KM/H   '+heading,margin,64,W-2*margin,1,white);
      if(H>82)center('EST  '+duration(data.elapsed)+' FLOWN   '+time+' LEFT',margin,76,W-2*margin,1,gold);
      return c
    }
    const bottom=H-40,ry=bar+round((bottom-bar)*.39),by=bottom-11;
    const wing=floor(W*.286),a=margin+wing,b=W-margin-wing;
    function airport(name,code,x,right){
      const put=right?end:text;
      put(code||name,x,ry,wing-7,code?3:2,white);
      put(code?name:right?'TO':'FROM',x,by,wing-7,code?2:1,code?mint:cool)
    }
    airport(origin,data.from,margin,false);airport(dest,data.to,W-margin-wing+7,true);
    // The marker is fixed to the measured journey, independent of the
    // decorative aircraft's fourteen-second crossing.
    const tip=pct===null?mid:round(a+16+(b-a-32)*pct);
    const py=ry+(bottom-bar>=50?5:0);
    if(py!==ry){
      const local=finite(data.near)?data.near.toFixed(1)+' KM FROM CENTRE':
        finite(data.total)?'ROUTE  '+data.total+' KM':'';
      center(local,a,bar+9,b-a,1,cool)
    }
    for(let x=a;x<b;x+=6)box(x,py,3,2,pct!==null&&x<tip?mint:rim);
    for(const x of [a,b]){
      box(x-3,py-2,6,6,ink);box(x-2,py-1,4,4,x===a?mint:gold);
    }
    box(tip-11,py-3,23,8,ink);
    for(let n=0;n<10;n++){
      const len=n<2?21-n:n===2?9:n<8?5:3;
      for(const dir of [-1,1]){
        const x=n<2?-10:n===2?-5:-1-floor((n-2)*.77);
        box(tip+x,py+(dir===1?1+n:-n),len,1,n<2?white:gold);
        if(n>=2&&n<=4)box(tip-10,py+(dir===1?1+n:-n),5-n,1,gold)
      }
    }
    center([pct===null?'':round(pct*100)+'%',left].filter(Boolean).join('  /  '),a,by,b-a,1,cool);
    box(3,bottom,W-6,1,line);box(3,bottom+1,W-6,36,shade);
    const compass=track===null?'':['N','NE','E','SE','S','SW','W','NW'][round(track/45)%8];
    const total=finite(data.elapsed)&&finite(data.remaining)?data.elapsed+data.remaining:null;
    const cells=[['ALTITUDE',alt,'M'],['GROUND SPEED',speed,'KM/H'],['TRACK',heading,compass],
       ['EST. ELAPSED',duration(data.elapsed)],['EST. LEFT',time],['EST. TOTAL',duration(total)]];
    let x=5;
    for(let k=0;k<6;k++){
      const [tag,value,unit]=cells[k],stop=5+round((W-10)*[.18,.37,.52,.68,.84,1][k]);
      const space=stop-x;
      if(k)box(x,bottom+6,1,26,k===3?rim:line);
      center(tag,x,bottom+10,space,1,k===4?gold:cool);
      if(k===0&&finite(data.climb)&&Math.abs(data.climb)>=1){
        const sign=data.climb>0?1:-1;
        const pos=x+round(space/2)+27;
        for(let i=0;i<4;i++)box(pos-i,bottom+10+sign*(i-3),1+2*i,1,mint);
        box(pos-1,bottom+10+(sign<0?-3:0),3,4,mint)
      }
      const tail=unit?width(unit)+5:0;
      const start=x+round((space-width(value)*2-tail)/2);
      text(value,start,bottom+25,space-tail,2,k===4?gold:white);
      if(unit)text(unit,start+width(value)*2+5,bottom+28,tail,1,mint);
      x=stop
    }
    return c
  }
  let cache=null;
  function draw(f,{flightboardx=100,flightboardy=0}={}){
    const t=f.flight;
    if(!t){cache=null;return}
    const k=min(1,t.age/.38,(14-t.age)/.42);
    if(!(k>0))return;
    // Both axes span the available travel of the complete board. Its size
    // and position depend only on the viewport, detail level and board sliders.
    const d=f.detail,pad=4*d;
    const left=pad+f.insetX,top=4+f.insetY;
    const width=f.w*d-2*left,height=f.h*d-2*top;
    const natural=d===4?496:d===3?366:d===2?244:165;
    const W=min(width,natural,max(145,floor(width*.48)));
    const H=min(height,W>=400?120:W>=186?86:52);
    if(W<48||H<26)return;
    const place=(span,v)=>round(span*max(0,min(100,v))/100);
    const x=left+place(width-W,flightboardx),y=top+place(height-H,flightboardy);
    if(!cache||(!t.example&&cache.info!==t.info)||cache.sample!==t.example||cache.W!==W||cache.H!==H||cache.name!==t.city)
      cache={info:t.info,name:t.city,sample:t.example,W,H,canvas:board(t,W,H)};
    const g=f.ctx;
    g.save();g.setTransform(1,0,0,1,0,0);g.imageSmoothingEnabled=false;
    const alpha=k*k*(3-2*k);
    g.globalAlpha=alpha*.35;g.drawImage(cache.canvas,x+2,y+3);
    g.globalAlpha=alpha;g.drawImage(cache.canvas,x,y);
    if(H>=69&&!t.example&&t.age%2<.35){
      g.globalAlpha=alpha*(1-t.age%2/.35);g.fillStyle='#beffee';
      g.fillRect(x+W-44,y+(H>=110&&W>=400?13:9),5,5)
    }
    g.restore()
  }
  window.WCFlightBoard={draw};
})();
