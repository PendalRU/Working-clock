// Lantern walk. All local coordinates use four samples per logical pixel.
// The painter snaps endpoints to the active raster, including the 3x mode.
(() => {
  'use strict';
  const {min,max,abs,round,floor,ceil,sqrt,sin,cos,PI}=Math;
  const unit=t=>min(1,max(0,t));
  const wrap=(v,m)=>v-floor(v/m)*m;
  const random=seed=>size=>(seed=(Math.imul(seed,1664525)+1013904223)>>>0,floor(seed*size/4294967296));
  function blend(a,b,t){
    const channel=s=>round((a>>s&255)*(1-t)+(b>>s&255)*t);
    return channel(16)<<16|channel(8)<<8|channel(0);
  }
  const hex=v=>'#'+v.toString(16).padStart(6,'0');
  function paper(w,h){
    const el=document.createElement('canvas');
    el.width=w;el.height=h;
    return el.getContext('2d');
  }
  function brush(c,k){
    function rect(x,y,w,h,ink){
      const u=round(k*x),v=round(k*y);
      c.fillStyle=ink;
      c.fillRect(u,v,max(1,round(k*(x+w))-u),max(1,round(k*(y+h))-v));
    }
    function line(a,b,x,y,ink,width=1){
      const n=max(1,abs(x-a),abs(y-b));
      for(let i=0;i<=n;i++)rect(a+(x-a)*i/n,b+(y-b)*i/n,width,width,ink);
    }
    function oval(x,y,w,h,ink){
      for(let i=-h;i<=h;i++){
        const d=round(w*sqrt(1-i*i/((h+.26)**2)));
        rect(x-d,y+i,d*2+1,1,ink);
      }
    }
    function halo(x,y,r,ink,alpha){
      if(alpha<=.005)return;
      const g=c.createRadialGradient(x*k,y*k,0,x*k,y*k,r*k);
      g.addColorStop(0,ink);g.addColorStop(.4,ink+'5a');g.addColorStop(1,ink+'00');
      c.save();c.globalAlpha=alpha;rect(x-r,y-r,2*r,2*r,g);c.restore();
    }
    return {rect,line,oval,halo};
  }
  function palette(f){
    const tone=(n,d,s)=>hex(blend(blend(n,d,unit(f.day)),s,unit(f.dusk)));
    const night=f.lights===false?0:unit(1-f.day*.95+.36*f.dusk);
    return {
      tone,night,ink:tone(0x080f20,0x263344,0x28182f),
      dark:tone(0x111932,0x425369,0x37203b),steel:tone(0x284463,0x778893,0x764052),
      edge:tone(0x567c8c,0xc3bca4,0xe68c69),tile:tone(0x14283a,0x45767a,0x2c4752),
      patina:tone(0x246574,0x5ca39b,0x4d817f),jade:tone(0x67a9a0,0xb7e6bd,0x87c9b0),
      planks:tone(0x763e36,0xb05d43,0xa84b3b),cedar:tone(0x43252d,0x814636,0x692c30),
      rim:tone(0xef9459,0xffd288,0xffac62),red:tone(0xbe413e,0xc34637,0xf05439),
      lamp:f.lights===false?'#8a6151':tone(0xff982e,0xf7a648,0xff9a32),
      sun:f.lights===false?'#bf8460':tone(0xffe786,0xffdd94,0xffd867),
      shine:f.lights===false?'#dca978':tone(0xfffcd3,0xffefb8,0xfffbd0),
      skin:tone(0xd78860,0xe8a57e,0xffa66d),snow:tone(0x84a5be,0xfff7ea,0xffc7ba)
    };
  }
  // An old cast-iron post with a ceramic cap. The finial at y=-80
  // is exactly at foot-19, matching the landing point used by the birds.
  function post(b,x,p,snow){
    const {rect:r,oval,line,halo}=b;
    oval(x,-7,11,2,p.ink);
    r(x-1,-57,4,50,p.ink);r(x,-56,2,43,p.steel);r(x+1,-53,1,27,p.edge);
    for(const y of [-51,-48,-23,-13]){
      r(x-2,y,6,3,p.ink);r(x-1,y,4,1,p.edge);
    }
    r(x-3,-20,8,12,p.ink);r(x-2,-18,3,9,p.steel);r(x+1,-18,1,9,p.edge);
    r(x-5,-10,12,4,p.ink);r(x-4,-10,9,1,p.steel);
    for(const dir of [-1,1]){
      line(x,-50,x+dir*6,-57,p.ink,2);line(x,-49,x+dir*6,-57,p.edge);
      line(x+dir*5,-56,x+dir*7,-72,p.ink,2);
    }
    for(let i=0;i<14;i++){
      const d=i>9?4:i>4?5:6;
      r(x-d,-71+i,d*2+1,1,p.lamp);
      r(x-d+2,-71+i,d*2-3,1,p.sun);
    }
    r(x-1,-68,3,9,p.shine);
    for(const y of [-71,-57]){r(x-8,y,17,2,p.ink);r(x-6,y,13,1,p.planks)}
    for(const i of [-4,4])r(x+i,-70,1,13,p.cedar);
    for(let j=0;j<6;j++){
      const d=[1,3,4,6,8,10][j];
      r(x-d,-77+j,d*2+1,1,j===5?p.ink:p.tile);
      r(x-d,-77+j,2,1,snow?p.snow:p.jade);
    }
    r(x-1,-80,3,3,p.ink);r(x,-80,1,1,p.rim);
    r(x-10,-74,2,2,p.patina);r(x+9,-74,2,2,p.edge);
    halo(x,-64,30,'#ff8531',p.night*.54);
    halo(x,-64,10,'#ffc549',p.night*.5);
    halo(x,-7,21,'#ff9840',p.night*.18);
  }
  function paperLamp(k,p,red){
    const c=paper(round(k*48),round(k*48));c.translate(c.canvas.width/2,c.canvas.height/2);
    const {rect:r,oval,halo}=brush(c,k);
    halo(0,0,23,red?'#ff3e1e':'#ffaf39',.61*p.night);
    r(-1,-10,2,4,p.ink);r(-3,-8,7,2,p.ink);
    oval(0,0,5,7,red?p.red:p.planks);
    oval(0,0,4,6,red?'#fb6036':p.lamp);
    oval(0,-1,2,5,red?p.lamp:p.sun);
    for(let y=-4;y<=5;y+=3){
      r(-5,y,3,1,red?p.planks:'#d6762e');
      r(3,y,3,1,red?p.planks:'#d6762e');
    }
    r(-1,-4,1,6,red?p.sun:p.shine);
    r(-3,6,7,2,p.ink);r(-2,6,5,1,p.cedar);
    r(0,8,1,4,p.lamp);r(-1,11,3,3,p.red);
    return c.canvas;
  }
  function bench(b,x,y,p){
    const {rect:r,line}=b;
    for(const i of [-12,11]){
      r(x+i,y-12,2,13,p.ink);r(x+i-1,y-6,5,1,p.edge);
      line(x+i,y-3,x+i+2,y,p.ink);
    }
    for(const j of [13,10,6]){
      r(x-15,y-j,31,3,p.ink);
      r(x-15,y-j,30,2,p.planks);
      r(x-14,y-j,29,1,j===6?p.rim:p.edge);
      for(const i of [-12,11])r(x+i,y-j,1,1,p.ink);
    }
  }
  function bicycle(b,x,y,p){
    const {rect:r,line}=b;
    for(const axle of [x-10,x+10]){
      for(let i=0;i<8;i++)line(axle,y-7,axle+round(6*cos(i*.785)),y-7+round(6*sin(i*.785)),p.steel);
      for(let i=0;i<42;i++){
        const v=round(7*sin(i*.15));
        r(axle+round(7*cos(i*.15)),y-7+v,1,1,v< -5?p.edge:p.ink)
      }
    }
    for(const [a,d,u,v] of [[-10,-7,0,-6],[-10,-7,-4,-16],[-4,-16,0,-6],[0,-6,7,-15],[-4,-15,6,-15],[10,-7,5,-20]]){
      line(x+a,y+d,x+u,y+v,p.dark,2);line(x+a,y+d,x+u,y+v,p.jade)
    }
    r(x-7,y-18,6,2,p.ink);r(x+4,y-21,6,2,p.steel);r(x+10,y-19,6,5,p.planks);
    r(x+9,y-20,8,1,p.edge);r(x-15,y-16,9,1,p.ink);r(x-16,y-16,2,2,p.red);
  }
  function tree(b,x,y,size,kind,p,rng,snow){
    const {line,rect:r,oval}=b;
    const rose=kind===1,rust=kind===3,winter=kind===0;
    const {tone}=p;
    const colors=rose?[tone(0x392745,0x813855,0x8c3d62),tone(0x814762,0xdf6e90,0xd5476a),
      tone(0xc97391,0xf998a8,0xf88086),tone(0xfcaab1,0xffd6ca,0xffbfa7)]:
      rust?[tone(0x452331,0x743135,0x7d2939),tone(0x7a3d32,0xc45526,0xc3462d),
      tone(0xae5d37,0xef922f,0xf57736),tone(0xe4a153,0xffdc61,0xffb34d)]:
      [tone(0x0b1c2a,0x143c42,0x152633),tone(0x0e3c42,0x17625b,0x205054),
       tone(0x226254,0x46935e,0x488667),tone(0x589065,0xa8c64b,0xaca659)];
    const main=size>35,center=y-round(size*(main ? .68 : .37)),width=round(size*(main ? .43 : .61));
    if(main){
      line(x-2,y,x+2,center,p.ink,5);line(x,y-2,x+4,center,p.cedar,2);
      for(let i=0;i<7;i++){
        const d=(i&1)?1:-1,tx=x+2+d*(6+rng(13)),ty=center-rng(9);
        line(x,y-13-i,tx,ty+3,p.ink,3);line(x,y-15-i,tx,ty+2,p.planks);
        line(tx,ty+5,tx-d*2,ty-7,p.ink);
      }
    }else{
      oval(x,y-3,width-2,4,colors[0]);
      line(x-width+1,y-2,x+width-2,y-2,colors[1]);
    }
    // Offset clusters and short broken highlights avoid round, repeated crowns.
    const height=round(size*.32);
    for(let i=0;i<(main?30:14);i++){
      const angle=i*2.39,dist=i<9?.36:.75+rng(27)/100;
      const u=x+round(cos(angle)*width*dist*.8);
      const v=center+round(sin(angle)*height*dist*.77);
      const span=main?6+rng(5):3+rng(3),depth=round(span*.7);
      const lit=v<center+3&&u<x+width*.65;
      oval(u,v,span,depth,colors[0]);
      oval(u-1,v-2,span-1,depth-1,colors[lit?2:1]);
      for(let j=0;j<9;j++){
        const a=u-span+rng(span*2),h=v-depth+rng(depth*2);
        r(a,h,2+rng(3),1+rng(2),colors[lit&&h<=v?3:1+rng(2)]);
      }
      if(snow&&lit&&v<=center)r(u-4,v-depth-2,6+rng(4),2,p.snow);
    }
    if(!main||winter)return;
    for(let j=0;j<18;j++)r(x-width+rng(width*2),center+rng(height+4),2,1,colors[2]);
  }
  function kiosk(b,x,y,p,cool){
    const {line,rect:r,oval,halo}=b;
    const cloth=cool?p.patina:p.red,bright=cool?p.jade:p.rim;
    // Open-sided yatai, slatted roof and foot rail. Leave the counter and
    // curtain separated so the lights and the cook are visible from afar.
    r(x-29,y-4,61,5,p.ink);
    for(const q of [-21,21]){oval(x+q,y-3,5,5,p.ink);oval(x+q,y-3,2,2,p.steel)}
    r(x-25,y-48,51,43,p.cedar);
    r(x-21,y-44,43,23,p.planks);
    for(let j=-20;j<=20;j+=5){r(x+j,y-42,4,16,p.lamp);r(x+j,y-40,3,5,p.sun)}
    r(x-20,y-29,42,2,p.cedar);
    for(let i=-1;i<5;i++){
      const u=x+i*4-12;
      r(u,y-32,3,8,i%2?p.tile:p.red);r(u+1,y-35,1,3,p.ink);r(u,y-30,3,2,p.shine);
    }
    oval(x+9,y-25,7,6,p.tile);oval(x+9,y-32,4,5,p.skin);
    r(x+5,y-37,9,3,p.ink);r(x+4,y-36,10,2,p.shine);
    r(x+7,y-32,1,1,p.ink);r(x+10,y-32,1,1,p.ink);r(x+8,y-29,3,1,p.cedar);
    for(let j=-24;j<=24;j+=4){
      r(x+j,y-19,3,14,p.planks);r(x+j,y-19,1,13,p.cedar);
    }
    for(let j of [-21,-7]){r(x-29,y+j,59,3,p.ink);r(x-28,y+j,58,1,p.rim)}
    for(let j of [-7,6,16]){
      r(x+j-3,y-24,7,3,p.edge);r(x+j-4,y-25,9,1,p.shine);
      r(x+j-2,y-26,5,1,p.lamp);
    }
    for(let i=0;i<7;i++){
      const u=x-23+i*7,h=8+(i%3);
      r(u,y-48,6,h,cloth);r(u,y-49+h,6,1,p.cedar);r(u+1,y-45,4,1,bright);
      r(u+3,y-46,1,5,bright);
    }
    for(let j=0;j<11;j++){
      const w=23+j;
      r(x-w,y-59+j,2*w+1,1,j===10?p.ink:j<2?p.patina:p.tile);
      for(let i=-w+2;i<w;i+=5)r(x+i,y-59+j,2,1,p.steel);
    }
    r(x-30,y-50,61,1,bright);r(x-24,y-60,49,1,p.jade);
    for(let i of [-1,1]){
      const u=x+i*28;
      line(u,y-49,u+i*6,y-53,p.ink,2);
      r(u-2,y-46,5,3,p.ink);oval(u,y-37,4,6,p.red);
      oval(u,y-37,3,5,p.lamp);r(u-1,y-40,2,7,p.sun);
      r(u-2,y-31,5,2,p.ink);r(u,y-29,1,4,cloth);
    }
    r(x-11,y-64,23,11,p.ink);r(x-10,y-63,21,9,cloth);
    r(x-8,y-61,17,2,bright);r(x-6,y-59,12,2,bright);r(x-2,y-57,4,1,bright);
    for(let j=0;j<2;j++)r(x-5+8*j,y-62,1,4,p.shine);
    halo(x,y-32,36,'#ff7b32',.35*p.night);
    halo(x,y-5,28,'#ffae46',.16*p.night);
  }

  function walkFrame(c,k,p,look,phase,wet){
    const {rect:r,line,oval}=brush(c,k);
    const long=look%3===0,cap=look%3===2;
    const wave=sin(phase),gait=cos(phase),rise=round(abs(gait));
    const coats=[p.red,p.patina,p.planks,p.steel,p.jade,p.lamp,p.patina,p.red];
    const coat=coats[look],hair=look===3?p.planks:p.ink;
    const scarf=look%3===0?p.shine:cap?p.red:p.jade;
    oval(0,0,9,1,p.ink+'a0');
    // Shoulder and hip counter-rotation. The back shoe is motionless over
    // the ground during the support phase, the front toe lifts at push-off.
    for(const dir of [-1,1]){
      const x=dir*round(6*wave),y=-2-round(3*max(0,gait*dir));
      const knee=round(x*.55)+1+round(max(0,gait*dir)*2);
      line(dir-1,-14,knee-1,-8,p.ink,3);line(knee-1,-8,x-1,y-2,p.ink,3);
      if(dir===1){
        line(dir,-13,knee,-8,p.steel);
        line(knee,-8,x,y-2,p.steel);
      }
      r(x-1,y,5,2,p.ink);r(x,y,3,1,dir===1?p.edge:p.dark);
    }
    const a=round(4*wave);
    line(2,-22,a+3,-16,p.dark,3);
    r(a+3,-14,2,2,p.skin);
    // Folds, bag, scarf and hair are painted as separate stepped shapes.
    c.save();c.translate(0,rise);
    for(let i=0;i<13;i++){
      const d=(i>9&&long?6:i>6?4:5);
      r(-d,-25+i,d*2,1,p.dark);
      r(-d+1,-25+i,d*2-2,1,coat);
      r(1,-25+i,2,1,i%5===1?p.ink:coat)
    }
    if(long)for(let i=0;i<3;i++)r(-6,-13+i,12,1,coat);
    r(3,-23,1,9,p.rim);r(-5,-14,8,1,p.dark);
    if(look%2){
      line(3,-24,-5,-16,p.ink);
      r(-7,-17,6,6,p.ink);r(-6,-16,5,4,p.planks);r(-6,-16,5,1,p.rim);
    }
    line(-4,-24,-4-a,-17,p.ink,4);line(-3,-24,-3-a,-17,coat,2);
    r(-3-a,-15,2,2,p.skin);
    r(0,-29,3,5,p.skin);oval(0,-31,5,5,hair);
    if(long){
      r(-5,-31,4,8,hair);r(-6,-27,4,3,hair);r(-7,-24,3,2,p.dark)
    }
    r(0,-33,5,6,p.skin);r(0,-28,4,2,p.skin);
    r(1,-30,1,1,p.rim);r(3,-31,1,2,p.ink);r(5,-30,1,2,p.skin);
    r(-1,-33,2,3,hair);r(0,-34,6,2,hair);r(2,-33,1,2,hair);
    r(-4,-35,7,1,p.steel);r(-4,-36,4,1,p.edge);
    if(cap){
      oval(-1,-35,5,3,scarf);r(-6,-35,12,2,p.planks);r(-5,-34,13,1,p.rim)
    }
    r(-4,-26,9,2,scarf);r(-2,-24,2,4,scarf);
    if(wet){
      r(5,-43,1,25,p.edge);r(3,-19,3,1,p.skin);
      for(let j=0;j<8;j++){
        const d=round(13*sqrt(1-((7-j)/7.4)**2));
        r(4-d,-45+j,2*d+1,1,p.ink);
        r(4-d,-45+j,2*d,1,coat);
        r(4-round(d*.54),-45+j,round(d*.62),1,scarf);
      }
      r(4,-47,1,3,p.edge);r(-9,-38,26,1,p.dark);
    }
    c.restore()
  }
  function sprites(k,p,wet){
    const w=round(40*k),h=round(52*k);
    const a=paper(w*12,h*8);
    for(let i=0;i<8;i++)for(let j=0;j<12;j++){
      a.save();a.translate(w*j+w/2,h*i+h-3);
      walkFrame(a,k,p,i,j*PI/6,wet);
      a.restore();
    }
    return {image:a.canvas,w,h};
  }
  function build(f,season,snow,wet){
    const d=f.detail||1,k=d/4,width=f.w*4,H=26*d;
    const c=paper(f.w*d,H),face=paper(f.w*d,H);
    c.translate(0,H);face.translate(0,H);
    const b=brush(c,k),a=brush(face,k),p=palette(f);
    const {line,rect:r,oval}=b;
    const center=round(f.w/2),river=f.bridgeX??center;
    const seed=f.seed||0,rng=random(seed+172);
    const strings=[],steam=[],leaves=[],cast=[],posts=[];
    const near=(x,dist)=>f.gates.some(g=>abs(x-4*g)<4*dist);
    // A strip of hand-cut, staggered paving stones along the promenade.
    const top=p.tone(0x243754,0xa37c6c,0x603446);
    const base=p.tone(0x121d36,0x695b62,0x392239);
    r(0,-19,width,19,p.dark);
    for(let j=0;j<4;j++){
      const length=11+j*3;
      for(let x=j%2?-8:0;x<width;x+=length){
        const y=-18+j*4;
        r(x,y,length-1,4,rng(3)===0?p.steel:j<2?top:base);
        r(x,y,length-2,1,rng(5)?top:p.edge);
        if(rng(3)===0)r(x+1+rng(4),y+2,2+rng(3),1,p.steel);
      }
    }
    r(0,-20,width,2,p.ink);r(0,-18,width,1,snow?p.snow:p.edge);
    r(0,-3,width,1,p.ink);r(0,-2,width,1,p.steel);
    if(wet)r(0,-17,width,15,'#14283d73');
    for(let x=0;x<width;x+=48){
      r(x,-4,9,1,p.ink);
      for(let j=0;j<5;j++)r(x+2*j,-5,1,3,p.ink);
    }
    // A low wrought-iron safety rail. Sparse posts frame the open water.
    const quay=river*4;
    for(let j=-13;j<=13;j++){
      const x=quay+j*20;
      r(x,-35,2,18,p.ink);r(x,-36,1,17,p.edge);r(x-1,-37,4,2,p.ink);
      if(j%3===0)r(x,-37,1,1,p.sun);
      if(j===13)break;
      for(let i=0;i<20;i++){
        const y=-34+round(4*sin(i*PI/20));
        r(x+i,y,1,1,p.ink);r(x+i,y+6,1,1,p.dark);
      }
    }
    // One life ring and a rescue post by the quay.
    const buoy=quay+125;
    r(buoy-1,-45,3,29,p.ink);r(buoy,-46,1,28,p.steel);
    for(let j=0;j<48;j++){
      const u=j*PI/24;
      r(buoy-1+round(6*cos(u)),-34+round(6*sin(u)),3,3,(j+3)%12<6?p.red:p.shine);
    }
    const spans=ceil(f.w/98)+1;
    let stallCount=0;
    for(let i=-spans;i<=spans;i++){
      const x=4*(center+4+i*49);
      if(x<-196||x>width+65)continue;
      posts.push(x);
      const gen=random(seed+1543+i*9773);
      const park=x+55+gen(84),front=abs(park-quay)<244;
      const place=front||near(park,27)?0:wrap(i+2,4);
      const market=place===1||(!stallCount&&i>=0&&place&&park<width-42);
      if(market){
        kiosk(b,park,-14,p,!!(stallCount%2));
        steam.push([park-7,-41,gen(61)]);stallCount++;
      }else if(place){
        tree(b,park,-14,54+gen(17),season,p,gen,snow);
        leaves.push([park+gen(8),gen(11)]);
        if(place===3&&park-x<89&&!near(x+148,26))bench(b,x+148,-13,p);
      }else if(!near(park,26)){
        if(gen(3)===0)bench(b,park,-12,p);
        else if(abs(park-quay)>86)bicycle(b,park,-12,p);
      }
      // A bicycle stand, street bin or low planter in the opposite half.
      const other=x+(park-x>95?34:158);
      if(!near(other,26)&&abs(other-quay)>200&&!(place===3&&park-x<89)){
        if(wrap(i,3)===1)bicycle(b,other,-8,p);
        else if(gen(4)){
          r(other-15,-22,31,9,p.ink);r(other-14,-20,28,5,p.tile);
          r(other-14,-22,29,1,p.edge);
          tree(b,other,-21,18+gen(7),season===0?2:season,p,gen,snow);
        }else{
          r(other-5,-26,10,14,p.ink);r(other-4,-23,8,10,p.tile);
          r(other-5,-27,10,2,p.patina);r(other-2,-21,4,1,p.jade);
        }
      }
      // Slack, unlit cables alternate with short runs of hanging lanterns.
      const active=abs(x+98-quay)>236&&!near(x+98,29)&&wrap(i+3,4)!==0;
      if(active){
        const sag=9+gen(7);
        const wire=u=>-70+round(4*sag*u*(1-u));
        for(let j=0;j<196;j++){
          const v=j/196;
          a.rect(x+j,wire(v),1,1,p.ink);
          if(i%2)a.rect(x+j,wire(v)+round(2+4*sin(PI*v)),1,1,p.dark)
        }
        const count=4+gen(3);
        for(let j=1;j<=count;j++){
          const u=j/(count+1),px=x+round(196*u),py=wire(u);
          if(!near(px,23)&&(!market||abs(px-park)>35))strings.push([px,py+9,gen(100),(j+i)&1]);
        }
      }
    }
    for(const x of posts)post(a,x,p,snow);
    // Distant pedestrians keep their own pace. The street is never as busy
    // as during a digit change, and the two depth lanes have different sizes.
    const count=max(3,round(f.w/85));
    for(let i=0;i<count;i++){
      const dir=rng(2)?1:-1;
      const x=round(width*(i+.1+rng(8)*.1)/count);
      const speed=(27+rng(16))*dir;
      cast.push({x,speed,look:rng(8),far:i%3===1});
      if(i%5===2)cast.push({x:x-22*dir,speed,look:(cast[cast.length-1].look+3)%8,far:true})
    }
    cast.sort((a,b)=>Number(b.far)-Number(a.far));
    return {base:c.canvas,front:face.canvas,cast,steam,strings,leaves,posts,p,
            lamps:[paperLamp(k,p,false),paperLamp(k,p,true)],actors:sprites(k,p,wet)};
  }
  let key='',view;
  function draw(f){
    const c=f.ctx,d=f.detail||1,k=d/4,t=f.t,wind=f.wind||0;
    const season=f.season===false?2:floor((((f.date||new Date()).getMonth()+1)%12)/3);
    const snow=f.snow>.4,wet=f.rain>.21;
    const state=[f.w,d,f.bridgeX,f.seed,...f.gates,f.lights,round(f.day*24),
                 round(f.dusk*22),season,snow,wet].join('/');
    if(state!==key){view=build(f,season,snow,wet);key=state}
    c.save();c.scale(1/d,1/d);
    c.translate(0,(f.foot+1)*d);
    c.imageSmoothingEnabled=false;
    const {base,front,lamps,actors,p}=view;
    c.drawImage(base,0,-base.height);
    const {rect:r,line}=brush(c,k);
    if(wet){
      c.save();
      for(const x of view.posts)for(let i=0;i<7;i++){
        c.globalAlpha=f.rain*(.16+.1*sin(t*4.5+x+i));
        r(x-6+round(3*sin(t*.9+i*31)),-16+2*i,4+round(abs(cos(x+i))*13),1,p.sun);
      }
      c.restore()
    }
    for(const [x,y,phase] of view.steam){
      c.save();
      for(let i=0;i<3;i++){
        const u=wrap(.48*t+.33*i+phase,1);
        c.globalAlpha=.55*(1-u);
        r(x+round(2*sin(9*u)+5*u+wind*u*.21),y-round(21*u),2+round(u*3),2+round(u*2),'#ffedcd');
      }
      c.restore();
    }
    const {image,w,h}=actors;
    for(const a of view.cast){
      const u=wrap(a.x+t*a.speed+36,f.w*4+72)-36;
      const j=floor(wrap(t*abs(a.speed)*.49+a.x,12));
      const width=a.far?round(w*.84):w,height=a.far?round(h*.84):h;
      const y=round((a.far?-12:-5)*k);
      c.save();
      c.translate(round(u*k),y);
      if(a.speed<0)c.scale(-1,1);
      c.drawImage(image,j*w,a.look*h,w,h,-floor(width/2),3-height,width,height);
      c.restore();
    }
    c.drawImage(front,0,-front.height);
    for(const [x,y,phase,type] of view.strings){
      const lamp=lamps[type];
      const dx=round((sin(t*1.7+x*.07+sin(phase))*(1.15+abs(wind)*.035)+wind*.065)*k);
      if(dx)line(x,y-9,x+dx/k,y-5,p.ink);
      c.drawImage(lamp,round(x*k)+dx-lamp.width/2,round(y*k)-lamp.height/2);
    }
    if(season===1||season===3)for(const [x,phase] of view.leaves)for(let i=0;i<3;i++){
      const v=wrap(.32*t+phase*.2+i*.33,1);
      const u=x+round(sin(14*v+phase)*8+wind*.76*v)+i*4;
      r(u,-53+round(45*v),2+round(sin(10*v)),1,season===1?'#ffc9bc':p.rim)
    }
    c.restore();
  }
  window.WCPromenade={draw};
})();
