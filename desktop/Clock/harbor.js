// Riverside lights and the little commuter ferry. All motion is tied to
// scene time, including the reflection pass when an actor crosses the river.
(() => {
  "use strict";
  const {min,max,sin,cos,round,floor,ceil,abs,sqrt}=Math;
  const unit=x=>min(1,max(0,x));
  const ease=x=>(x=unit(x),x*x*(3-2*x));
  const mod=(a,n)=>a-floor(a/n)*n;
  const rgb=n=>"#"+(0x1000000|n).toString(16).slice(1);
  function tint(a,b,t){
    t=unit(t);
    const channel=s=>round((a>>s&255)*(1-t)+(b>>s&255)*t);
    return (channel(16)<<16)|(channel(8)<<8)|channel(0);
  }
  function palette(f){
    const cover=max(f.storm,ease((f.cover-.46)/.51));
    const sun=f.day*(1-.32*cover),dusk=f.dusk*(1-.62*cover);
    return (a,b,z)=>rgb(tint(tint(a,b,sun),z,dusk));
  }
  function random(seed){
    return n=>{
      seed=(Math.imul(seed,1664525)+1013904223)>>>0;
      return floor(seed*n/4294967296);
    };
  }
  function surface(w,h){
    const img=document.createElement("canvas");
    img.width=w;img.height=h;
    return img.getContext("2d");
  }
  // Vector-free, integer raster coordinates. One design unit is 1/4 of an
  // original logical pixel. Even in the lighter modes a rivet stays visible.
  function brushes(c,d){
    const s=d*.25,px=x=>round(x*s);
    function box(x,y,w,h,color){
      c.fillStyle=color;
      c.fillRect(px(x),px(y),max(1,px(x+w)-px(x)),max(1,px(y+h)-px(y)));
    }
    function line(x,y,u,v,color){
      const count=max(1,px(max(abs(u-x),abs(v-y))));
      c.fillStyle=color;
      for(let j=0;j<=count;j++)c.fillRect(px(x+(u-x)*j/count),px(y+(v-y)*j/count),1,1);
    }
    return {box,line};
  }
  function glow(c,x,y,r,color,a){
    if(a<.01)return;
    const g=c.createRadialGradient(x,y,0,x,y,r);
    g.addColorStop(0,color);g.addColorStop(1,color+"00");
    c.globalAlpha=unit(a);c.fillStyle=g;c.fillRect(x-r,y-r,r*2,r*2);
    c.globalAlpha=1;
  }
  const memory={};
  function buildBridge(f,d){
    const c=surface(144*d,72*d),rear=surface(144*d,72*d);
    const paint=palette(f),rng=random(f.seed+707);
    for(const layer of [c,rear])layer.translate(72*d,72*d);
    const {box:b,line:l}=brushes(c,d),{box:fill,line:wire}=brushes(rear,d);
    const dark=paint(0x060f23,0x263953,0x2a1c3e);
    const shade=paint(0x102e49,0x445c79,0x432946);
    const mid=paint(0x235773,0x7087a0,0x7f4860);
    const light=paint(0x558fa7,0xbac7cd,0xe68c72);
    const rim=paint(0x80e0e7,0xffe6bc,0xffcf85);
    const frost=f.snow>.4?"#e8ffff":rim;
    const lamp=f.lights===false?light:paint(0xffc971,0xffebab,0xffd48e);
    const aqua=paint(0x6ef6ee,0x77c8e8,0xff9480);
    const glowLevel=f.lights===false?0:(1-.87*f.day);
    const water=paint(0x09213e,0x226a88,0x493060);
    const gleam=paint(0x5bc3ec,0x8be4f3,0xfe977d);
    // The far shore sits behind the visitors, unlike the bridge and water.
    // Bleed the walls underneath the dock and soften only the haze wash at
    // the sides and above the deck, where a camera shake can reveal it.
    const far=surface(88*d,18*d);
    far.translate(44*d,40*d);
    const {box:wall}=brushes(far,d);
    const fog=paint(0x182b4f,0x93afca,0xa35d79);
    const mist=far.createLinearGradient(0,-39*d,0,-35*d);
    mist.addColorStop(0,fog+"00");mist.addColorStop(1,fog);
    wall(-176,-156,352,68,mist);
    const fade=far.createLinearGradient(-44*d,0,44*d,0);
    fade.addColorStop(0,"#0000");fade.addColorStop(.05,"#000");
    fade.addColorStop(.95,"#000");fade.addColorStop(1,"#0000");
    far.globalCompositeOperation="destination-in";
    wall(-176,-160,352,72,fade);
    far.globalCompositeOperation="source-over";
    for(let i=-165;i<158;){
      const width=5+rng(8),y=-120-rng(18);
      wall(i,y,width,-88-y,mid);
      wall(i,y,width,1,light);
      if(rng(3)===0)wall(i+3,y-3,1,3,shade);
      for(let j=y+2;j<-116;j+=3)wall(i+2+rng(3),j,2,1,rng(6)?shade:lamp);
      i+=width+rng(4);
    }
    // Distant waterfront shops just under the bridge.
    for(let i=-157;i<151;){
      const width=6+rng(13),h=7+rng(19);
      wall(i,-103-h,width,h+15,rng(2)?mid:shade);
      wall(i,-104-h,width,1,light);
      wall(i+width-2,-103-h,2,h+15,dark);
      for(let j=0;j<h-3;j+=4)for(let k=1;k<width-3;k+=4)
        wall(i+k,-103-h+j+1,2,2,rng(6)===0?lamp:dark);
      i+=width+1;
    }
    fill(-160,-103,321,7,dark);fill(-160,-103,321,1,light);
    fill(-160,-99,321,1,mid);
    const sparks=[];
    for(let j=0;j<74;j++){
      const w=160+round(j*.85);
      fill(-w,-96+j,2*w+1,1,water);
      rear.globalAlpha=.37*(1-j/74)**2;
      fill(-w,-96+j,2*w+1,1,gleam);
      for(let k=0;k<8;k++){
        rear.globalAlpha=(7+rng(16))*.01;
        fill(rng(w*2-17)-w,-96+j,2+rng(16),1,rng(2)?gleam:dark);
      }
      rear.globalAlpha=1;
      if(rng(3))sparks.push([rng(244)-122,j-96,2+rng(9),rng(101),gleam]);
    }
    for(let i=-144;i<=144;i+=24){
      const ink=i%48?aqua:lamp;
      fill(i-1,-102,3,2,ink);
      if(abs(i)===120)continue;
      const length=19+rng(49);
      for(let j=0;j<length;j+=2+rng(2))
        sparks.push([i+rng(6)-3,-96+j,2+rng(5),rng(17),ink]);
    }
    // Rolling suspension curves, double stays and repeating deck trusses.
    const deck=i=>-156+round(max(0,abs(i)-164)*.32);
    const cable=i=>-4*(i<=128?46+15*(i/128)**2:61-26*((i-128)/84)**1.4);
    for(let sign of [-1,1]){
      c.save();c.scale(sign,1);
      rear.save();rear.scale(sign,1);
      for(let i=0;i<212;i+=2){
        const h=cable(i),next=cable(i+2);
        wire(i,h-5,i+2,next-5,light);wire(i,h-3,i+2,next-3,frost);
        wire(i,h,i+2,next,dark);
        if(i%8===0){
          const end=deck(i);
          wire(i,h,i,end,dark);wire(i+1,h,i+1,end-1,light);
          fill(i-1,h-3,4,3,mid);fill(i,h-4,2,2,lamp);
          if(i%32===0)glow(rear,round(i*d/4),round((h-4)*d/4),2*d,lamp,glowLevel*.5);
        }
      }
      for(let i=0;i<248;i+=8){
        const h=deck(i),end=deck(i+8);
        for(let j=0;j<8;j++){
          const y=deck(i+j);
          b(i+j,y,1,16,dark);b(i+j,y,1,2,frost);
          b(i+j,y+3,1,2,mid);b(i+j,y+13,1,1,light);
        }
        l(i,h+5,i+7,end+12,mid);l(i+7,end+5,i,h+12,light);
        l(i,h+1,i,h+13,shade);
        if(i%16===0)b(i-1,h+3,3,2,lamp);
        if(i%24===0){
          b(i,h-9,1,9,shade);b(i-2,h-10,4,2,dark);
          b(i-1,h-9,2,1,lamp);
          glow(c,round(i*d/4),round((h-9)*d/4),2*d,lamp,glowLevel*.62);
        }
      }
      // Recessed road behind the curb. The far lane is five pixels higher.
      for(let i=0;i<244;i++){
        const h=deck(i);
        fill(i,h-7,1,7,dark);fill(i,h-7,1,1,mid);
        fill(i,h-6,1,2,shade);
        if(i%13<5)fill(i,h-3,1,1,mid);
      }
      // Both approaches duck into a short gallery underneath the shops.
      const portal=deck(236);
      fill(235,portal-26,15,28,dark);
      rear.restore();
      b(233,portal-30,18,4,mid);b(233,portal-31,18,1,frost);
      b(235,portal-26,15,2,shade);b(236,portal-25,7,1,lamp);
      b(242,portal-24,9,31,dark);b(245,portal-24,5,29,shade);
      b(245,portal-24,1,29,light);
      for(let j=0;j<5;j++)b(247,portal-15+j*4,2,2,mid);
      // The bridge foot joins the embankment. The ferry travels through
      // the open centre arch, screened by the two solid brick landings.
      // These solids also cover its offstage turns at every detail level.
      b(126,-108,38,49,dark);
      b(141,-107,23,36,shade);
      b(141,-109,24,4,dark);b(141,-109,24,1,frost);
      b(141,-108,24,1,mid);
      b(144,-104,15,13,mid);b(145,-103,13,12,dark);
      b(146,-102,11,4,lamp);b(151,-102,1,5,dark);
      b(146,-96,11,3,shade);b(144,-91,16,1,light);
      for(let j=0;j<5;j++){
        const x=146+4*j;
        b(x,-89,1,7,dark);b(x,-90,2,1,light);
      }
      b(145,-88,20,1,mid);
      for(let j=0;j<10;j++){
        const x=145+4*j;
        b(x,-83+j*2,5,24-j*2,dark);
        b(x,-82+j*2,4,19-j*2,j%2?shade:mid);
        b(x,-83+j*2,4,1,light);
      }
      b(110,-70,71,8,dark);b(111,-70,70,2,light);
      b(111,-68,70,3,mid);
      for(let j=112;j<179;j+=6)b(j,-68,1,3,shade);
      b(109,-63,74,4,dark);b(110,-63,71,1,shade);
      for(const x of [119,144,167]){
        b(x,-75,4,17,dark);b(x,-75,4,2,light);
        b(x+1,-72,1,11,shade);b(x,-69,4,1,lamp);
      }
      // Dark ripples soften the join with the water at the quay wall.
      for(let j=0;j<3;j++){
        c.globalAlpha=.48-j*.12;
        for(let x=112;x<179;x+=10)b(x+((x+j)%3),-58+2*j,8,1,dark);
      }
      c.globalAlpha=1;
      // A stepped footing, inset pylon wall and flanged girders.
      b(115,-145,28,73,dark);b(117,-140,23,57,shade);
      for(let k=0;k<4;k++){
        const x=117+k*6;
        b(x,-141,4,58,mid);b(x,-141,1,58,light);
        for(let j=-139;j<-90;j+=6)b(x+1,j,2,1,dark);
      }
      for(const [w,y,h] of [[17,-143,4],[17,-89,8],[21,-82,8],[24,-75,6]]){
        b(129-w,y,w*2,h,dark);b(130-w,y,w*2-3,h-2,mid);
        b(129-w,y,w*2,1,light);
        for(let j=1;j<w*2-4;j+=6)b(130-w+j,y+1,1,h-2,shade);
      }
      b(114,-249,30,94,dark);b(117,-246,24,88,shade);b(121,-243,16,83,dark);
      for(let j=0;j<4;j++){
        const y=-240+j*20;
        l(121,y,136,y+17,light);l(122,y,137,y+17,mid);
        l(136,y,121,y+17,mid);l(137,y,122,y+17,light);
        b(117,y+17,24,3,mid);b(118,y+17,22,1,light);
        b(126,y+7,5,4,mid);b(128,y+8,2,2,lamp);
        for(const x of [115,138]){
          b(x,y,5,20,mid);b(x,y,1,20,rim);b(x+4,y,1,20,dark);
          for(let k=0;k<4;k++)b(x+2,y+k*5,1,1,light);
        }
      }
      for(const y of [-249,-156]){
        b(112,y,34,8,dark);b(114,y,30,5,mid);b(111,y,36,2,frost);
        for(let k=116;k<144;k+=4)b(k,y+3,2,2,lamp);
      }
      b(119,-254,20,5,shade);b(122,-258,14,4,dark);
      b(121,-254,16,1,light);b(126,-261,6,6,mid);
      // Terraces and stairwells leading down from each bridge approach.
      for(let j=0;j<17;j++){
        const x=160+4*j,y=-95+round(j*4.25);
        b(x,y-16,5,19,dark);b(x,y-14,4,13,mid);b(x,y-16,5,2,light);
        b(x,y-23,1,7,shade);l(x,y-23,x+4,y-19,light);
        b(x,y-9,4,1,shade);b(x,y-5,2,2,shade);
        if(j%4===0){
          b(x-1,y-26,3,4,dark);b(x,y-26,2,3,lamp);
          glow(c,x*d/4,(y-25)*d/4,2*d,lamp,glowLevel*.6);
        }
      }
      const leaf=paint(0x134253,0x1d6859,0x503b59),tip=paint(0x316370,0x83a957,0xe28b48);
      for(let k=0;k<70;k++){
        const x=190+rng(54),y=-89+round((x-190)*.62)+rng(12);
        b(x,y,3+rng(6),2+rng(5),leaf);b(x,y,1+rng(3),1,tip);
      }
      c.restore();
    }
    return {shore:far.canvas,rear:rear.canvas,bridge:c.canvas,gleam,dark,glowLevel,lamp,sparks,lanes:trafficPlan(f,d)};
  }

  // Side elevations, in quarter pixels. The sprite is drawn only once per
  // lighting change. Wheels and hubs use the final pixel grid in every mode.
  function vehicle(f,d,kind,color,far){
    const bus=kind==="bus",van=kind==="van",taxi=kind==="taxi";
    const coupe=kind==="coupe",wagon=kind==="wagon",hatch=kind==="hatch";
    const w=bus?46:van?34:hatch?25:wagon?32:30;
    const s=d/4,H=22,ctx=surface(ceil((w+4)*s),ceil((H+2)*s));
    const {box:b,line:l}=brushes(ctx,d),paint=palette(f);
    ctx.translate(round(2*s),round(H*s));
    const ink="#10162d",steel=paint(0x637898,0x8292ae,0x9b6679);
    const panel=tint(color,0x233d68,(1-f.day)*.23+(far ? .13 : 0));
    const body=rgb(panel),shade=rgb(tint(panel,0x10182e,.45));
    const pearl=rgb(tint(panel,0xffefce,.59));
    const glass=paint(0x194765,0x355d7d,0x4d385f);
    const sky=paint(0x609ab6,0x9de7ef,0xfcad86);
    const warm=f.lights===false?sky:paint(0xffc676,0x84b9ce,0xffb77c);
    function pane(x,y,width,height,lit){
      b(x,y,width,height,ink);b(x+1,y+1,width-1,height-1,glass);
      b(x+1,y+1,width-1,1,lit?warm:sky);
      if(width>4)l(x+2,y+height-1,x+width-2,y+1,lit?warm:steel);
    }
    if(bus){
      b(3,-17,38,2,ink);b(5,-16,12,1,steel);
      b(0,-14,w,12,ink);b(1,-15,w-3,12,body);
      b(2,-15,w-5,1,pearl);b(1,-13,w-2,8,ink);
      for(let i=0;i<6;i++)pane(1+5*i,-13,5,6,i!==2);
      pane(32,-13,5,9,false);pane(37,-13,7,6,false);
      b(w-2,-12,1,6,sky);b(1,-6,30,1,pearl);b(1,-4,30,1,shade);
      b(2,-10,2,3,warm);b(39,-15,4,1,warm);
    }else if(van){
      b(0,-15,20,13,ink);b(1,-16,18,11,pearl);
      b(1,-14,18,10,body);b(1,-6,18,2,shade);
      b(6,-12,7,4,pearl);b(8,-13,4,6,pearl);b(8,-11,3,2,body);
      b(20,-12,8,10,ink);b(20,-13,7,1,pearl);
      b(21,-12,6,8,body);b(21,-8,12,6,ink);b(21,-7,11,4,body);
      pane(21,-12,6,5,false);l(27,-12,30,-8,ink);l(26,-12,29,-8,sky);
    }else{
      // Separate rooflines, sloping windscreens, door seams and mirrors.
      const a=wagon||hatch?3:coupe?11:8,z=hatch?15:coupe?18:19;
      const y=coupe?-11:wagon||hatch?-14:-13;
      b(0,-7,w,5,ink);b(1,-8,w-3,5,ink);
      for(let j=y;j<-7;j++){
        const lo=round(a-(a-1)*(j-y)/(-7-y)),hi=z+j-y;
        b(lo,j,hi-lo+1,1,ink);b(lo+1,j,hi-lo-1,1,glass);
        b(lo+1,j,1,1,shade);b(hi-1,j,1,1,sky);
      }
      b(a,y,z-a+1,1,pearl);
      b(a+2,y+1,z-a-2,1,sky);
      b(z-5,y+1,2,-8-y,ink);
      if(wagon)b(7,y+1,1,-8-y,ink);
      if(wagon||hatch)b(1,-11,2,4,body);
      b(1,-7,w-2,4,body);b(2,-4,w-4,2,shade);
      b(2,-8,w-5,1,pearl);b(z-5,-7,1,4,shade);
      b(z-4,-7,2,1,pearl);b(z+1,-9,2,2,ink);
      if(taxi){
        b(11,-15,6,2,ink);b(12,-15,4,1,"#ffef9f");
        for(let j=0;j<6;j++)b(j*2+9,-6+(j&1),2,1,ink);
      }
      if(coupe){b(0,-10,5,1,ink);b(2,-10,1,3,shade);b(8,-4,11,1,pearl)}
    }
    b(0,-6,3,2,"#f63a47");b(0,-6,2,1,"#ffada0");
    b(w-3,-6,3,2,"#ffe392");b(w-2,-6,2,1,"#ffffed");
    b(w-3,-3,3,1,steel);b(0,-3,3,1,steel);
    const axle=bus?8:6;
    for(const x of [axle,w-axle]){
      const r=d===2?1:2,u=round(x*s);
      ctx.fillStyle="#090d21";
      ctx.fillRect(u-r,-2*r,2*r+1,2*r-1);ctx.fillRect(u-r+1,-2*r-1,2*r-1,2*r+1);
      ctx.fillStyle=steel;ctx.fillRect(u-r+1,-2*r,2*r-1,2*r-1);
      ctx.fillStyle="#e1edec";ctx.fillRect(u,-r-1,1,1);
    }
    return {sprite:ctx.canvas,w,axle,dx:-round(2*s)-round(w*s/2),dy:-round(H*s)};
  }

  function trafficPlan(f,d){
    const paints=[0x4dd7c1,0xf74956,0xff873f,0x62a9ef,0xd7e3eb,0xb088eb,0x94d96a];
    const models=["coupe","taxi","wagon","bus","hatch","van","sedan","hatch","wagon","coupe","sedan","van"];
    return [-1,1].map(dir=>{
      const rng=random(f.seed*409+dir*27),fleet=[];
      let offset=0;
      for(let i=0;i<models.length;i++){
        const kind=models[(i+(dir===1?1:4)+f.seed)%models.length];
        const color=kind==="taxi"?0xffbe28:paints[(i*3+rng(2)+f.seed)%paints.length];
        const car=vehicle(f,d,kind,color,dir<0);
        // A platoon leaving a traffic signal, followed by a quiet stretch.
        fleet.push({...car,offset});
        offset+=(i===2||i===3||i===8?62:136+rng(132));
      }
      return {dir,fleet,period:offset,speed:dir<0?35:41};
    });
  }

  function traffic(c,f,d,p){
    const s=d/4;
    c.save();c.beginPath();
    // Clip only inside the tunnel walls. Draw the actual curbs, lamps
    // and pylons in front so wheels follow the ramps without cutting in.
    c.rect(-61*d,-48*d,122*d,20*d);
    c.clip();
    for(const {dir,fleet,period,speed} of p.lanes){
      const far=dir<0,phase=f.t*.31+dir*1.6;
      const travel=f.t*speed+sin(phase)*53+(far?97:-97);
      const road=x=>-39*d+max(0,abs(x)-41*d)*.32-(far?5*s:0);
      c.save();c.scale(dir,1);
      for(const car of fleet){
        const pos=mod(travel+car.offset+period/2,period)-period/2;
        if(abs(pos)>254+car.w/2)continue; // Allow headlights to finish fading into the portal.
        const x=round(pos*s),a=(car.w/2-car.axle)*s;
        const rear=road(x-a),front=road(x+a),slope=(front-rear)/(2*a);
        const norm=1/sqrt(1+slope*slope);
        c.save();c.translate(x,round((rear+front)/2));
        c.transform(norm,slope*norm,-slope*norm,norm,0,0);
        const nose=round(car.w*s/2);
        c.fillStyle="#060b1eaf";c.fillRect(-nose+1,-2,nose*2-2,2);
        c.drawImage(car.sprite,car.dx,car.dy);
        glow(c,nose,-5*s,d*2,"#ffe198",p.glowLevel*.57);
        glow(c,-nose,-5*s,d*1.55,"#ff293f",p.glowLevel*(.45-.29*cos(phase)));
        c.restore();
      }
      c.restore();
    }
    c.restore();
  }

  function ferry(c,f,d,p){
    const period=34, now=f.t+12+mod(f.seed,9)*.35;
    const t=mod(now,period),dir=floor(now/period)%2?-1:1;
    const x=-201+16*t;
    if(x < -153 || x > 192)return; // Bow and trailing foam both out of sight.
    const {box:b,line:l}=brushes(c,d),s=d/4;
    c.save();
    // Put the turnaround behind the centre of each pylon. The wave train
    // and reflection have a narrower passage below the stepped plinth.
    c.beginPath();c.rect(-32*d,-33*d,64*d,16*d);
    c.rect(-28*d,-18*d,56*d,3*d);c.clip();
    c.scale(dir,1);
    const y=-78+sin(t*3)*.95;
    c.translate(round(x*s),round(y*s));
    for(let j=0;j<24;j++){
      const u=mod(j*.063+t*.6,1),v=sin(3*t+j);
      c.globalAlpha=(1-u)*.74;
      b(-22-46*u,1+v*1.6+u*5,3+(j%8),1,"#e3faff");
    }
    for(let j=1;j<17;j++){
      c.globalAlpha=.48-.024*j;
      b(-25+sin(j+t*2)*4,j,44,1,p.dark);
      b(-4+cos(j-t*4)*4,j,6,1,p.lamp);
    }
    c.globalAlpha=1;
    b(-25,-8,51,6,p.dark);
    for(let j=0;j<6;j++)b(-24+j,-6+j,51-2*j,1,j<2?"#ed6245":"#1c3554");
    b(-26,-9,54,2,"#f1dbc0");l(23,-7,29,-11,p.dark);
    for(let j=-20;j<=21;j+=8)b(j,-6,2,1,p.lamp);
    b(-18,-16,34,7,"#507695");b(-19,-18,36,3,"#f3d9aa");
    b(-6,-24,15,7,"#d1dce0");b(-8,-25,19,2,"#193454");
    for(let j=-16;j<=11;j+=6)b(j,-15,4,3,p.lamp);
    for(let j=-5;j<=6;j+=4)b(j,-23,3,4,"#28506c");
    b(-15,-24,5,6,"#d84a40");b(-16,-25,7,2,p.dark);
    b(1,-34,1,10,p.dark);b(1,-34,2,2,"#ff4a42");
    b(-5,-32+sin(t*5),6,3,"#e6483d");
    b(18,-12,1,4,p.dark);b(18,-13,2,2,"#5bffbf");
    glow(c,6*s,-12*s,4*d,p.lamp,p.glowLevel*.49);
    c.restore();
  }

  function bridgeFor(f,city,d){
    if(memory.city!==city||memory.detail!==d){
      memory.works=buildBridge(f,d);memory.city=city;memory.detail=d;
    }
    return memory.works;
  }
  function river(f,city){
    const c=f.ctx,d=f.detail||1;
    if(d===1)return;
    const p=bridgeFor(f,city,d);
    c.save();c.translate(city.bridgeX,f.foot);c.scale(1/d,1/d);
    c.imageSmoothingEnabled=false;
    c.drawImage(p.rear,-72*d,-72*d);
    for(const [x,y,w,k,col] of p.sparks){
      const phase=f.t*(2.5+.01*abs(f.wind))+k;
      c.fillStyle=col;c.globalAlpha=(.37+.24*sin(phase))*(.63+.37*p.glowLevel);
      c.fillRect(round((x+3*sin(phase*.44))*d/4),round(y*d/4),round(w*d/4),1);
    }
    c.globalAlpha=1;
    ferry(c,f,d,p);
    traffic(c,f,d,p);
    c.drawImage(p.bridge,-72*d,-72*d);
    for(const sign of [-1,1]){
      const x=sign*32*d,y=-65*d;
      const pulse=sin(f.t*2.7+sign)**8;
      glow(c,x,y,4*d,"#ff3035",pulse*.84*p.glowLevel);
      c.fillStyle=pulse>.5?"#fff1c0":"#f64443";
      c.fillRect(x,y-1,2,2);
    }
    c.restore();
  }
  // Follow the existing cloud silhouettes so highlights move in the same
  // coordinate system as the wind, storm cells and their lightning strikes.
  const decorated=new WeakMap();
  function contours(f,bank,d,veil,id){
    const old=decorated.get(bank.sprite);
    if(old&&old.detail===d)return old;
    const paint=palette(f),rng=random(f.seed+id*1979);
    const w=bank.sprite.width*d,h=bank.sprite.height*d;
    const c=surface(w,h);
    const color=(n,day,dusk,over)=>rgb(tint(parseInt(paint(n,day,dusk).slice(1),16),over,veil*.58));
    const cream=color(0x74a7dc,0xffffef,0xffde9d,0x939eb7);
    const pearl=color(0x4a6196,0xfffffe,0xffbaa1,0x8292ae);
    const body=color(0x263c6a,0xc3e6f4,0xe68c97,0x586783);
    const low=color(0x112445,0x84b5d8,0x8e557e,0x394765);
    const dot=(x,y,n,col)=>{c.fillStyle=col;c.fillRect(x,y,n,1)};
    const wisps=[];
    // Narrow strips at different heights, some free to slide a little in
    // the wind. The long streaks are separate from the puffy cloud banks.
    for(let i=0;i<8;i++){
      const start=rng(floor(w*.64)), length=round(w*(.12+rng(26)*.01));
      const y=round((.59+rng(34)*.01)*h);
      if(i%3===0)wisps.push([start,y,length,rng(20)]);
      else {
        dot(start,y,length,body);
        dot(start+round(length*.22),y-1,round(length*.48),i%2?cream:pearl);
        if(i%2===0)dot(start+round(length*.48),y+2,round(length*.68),low);
      }
    }
    if(bank.layer>0){
      const cols=bank.sprite.width,rows=bank.sprite.height;
      const alpha=bank.sprite.getContext("2d").getImageData(0,0,cols,rows).data;
      const base=round(.79*h),top=[];
      for(let x=0;x<cols;x++){
        let y=0;
        while(y<rows && !alpha[(x+y*cols)*4+3])y++;
        top.push(y*d);
      }
      // Build three overlapping, irregular scalloped edges. The source
      // sprites remain visible underneath the shaded folds and broken rims.
      for(let layer=0;layer<3;layer++){
        const height=[0,.44,.74][layer];
        const contour=new Int16Array(w).fill(base+1);
        for(let x=5*d;x<w-3*d;){
          const cap=top[min(cols-1,floor(x/d))];
          const maxR=(base-cap)*.4;
          if(maxR<1){x+=d;continue}
          const r=min(maxR+4,d*(1.9+rng(6)));
          const rY=r*(.37+rng(38)*.01);
          const y=round(cap+(base-cap)*height+rY*.78+rng(d+1));
          const left=max(-floor(r),-x),right=min(floor(r),w-1-x);
          for(let j=left;j<=right;j++){
            const edge=round(y-rY*sqrt(1-j*j/(r*r)));
            contour[x+j]=min(contour[x+j],edge);
          }
          x+=max(1,floor(r*(.55+rng(51)*.01)));
        }
        for(let x=0;x<w;x++){
          const y=contour[x];
          if(y>=base)continue;
          const slope=contour[max(0,x-3)]-y;
          const depth=min(base-y,max(2,round((base-y)*.77)));
          const hi=[cream,pearl,body][layer];
          const mid=[pearl,body,low][layer];
          c.fillStyle=mid;c.fillRect(x,y,1,depth);
          if(slope>=-1 || layer!==0){
            const n=max(1,min(depth,d+floor(slope*.5)+round(sin(x*.07+layer)*d)));
            c.fillStyle=hi;c.fillRect(x,y,1,n);
          }
          if(slope>0&&layer===0)dot(x,y,1,cream);
          if(layer>0&&rng(27)===0)dot(x,y+3,rng(6*d),hi);
        }
      }
      for(let i=0;i<24;i++){
        const x=rng(floor(w*.79));
        dot(x,base+rng(d*4)-d,1+rng(floor(w*.18)),[low,body,pearl][i%3]);
      }
    }
    const entry={detail:d,image:c.canvas,wisps,cream};
    decorated.set(bank.sprite,entry);
    return entry;
  }

  function sky(f,scene,offset,veil){
    const c=f.ctx,d=f.detail||1;
    if(d===1)return;
    const {w,t,day,dusk,cover,wind}=f;
    const sx=f.sunX,sy=f.sunY;
    const sun=f.celestial!==false && Number.isFinite(sx)&&Number.isFinite(sy)&&sy<f.foot
      ? (1-veil*.95)*(1-f.storm)*(.32+.68*dusk) : 0;
    const opacity=[.46*ease(cover*7)*(1-veil),.69*ease((cover-.1)*2.1),
      .7*ease((cover-.29)*1.58),.56*veil];
    c.save();c.scale(1/d,1/d);
    c.imageSmoothingEnabled=false;
    for(let i=0;i<scene.banks.length;i++){
      const bank=scene.banks[i],base=opacity[bank.layer];
      if(base<.006)continue;
      const x=mod(bank.x+offset*bank.rate+202,bank.period)-202;
      if(x>w||x+bank.sprite.width<0)continue;
      const cloud=contours(f,bank,d,veil,i);
      const {width,height}=cloud.image;
      const u=round(x*d),v=round(bank.v*d);
      const alpha=base*(.71+.25*bank.phase)*(1-veil*.36);
      c.globalAlpha=alpha;
      c.drawImage(cloud.image,u,v);
      c.fillStyle=cloud.cream;
      for(const [x0,y0,len,k] of cloud.wisps){
        const phase=t*(.19+abs(wind)*.005)+k;
        c.globalAlpha=alpha*(.53+.22*sin(phase));
        const dx=round(sin(phase*.62)*d*4+cos(phase)*d);
        c.fillRect(u+x0+dx,v+y0,max(1,len+round(5*d*cos(phase*.41))),1);
      }
      if(!sun)continue;
      // A silver lining follows each bank past the sun. Fade near both
      // ends so that a newly wrapped cloud never flashes into view.
      const px=round(sx*d)-u,py=round(sy*d)-v;
      const proximity=(1-ease(abs(py-height*.61)/(31*d)))*
        ease((px+6*d)/(19*d))*ease((width-px+6*d)/(19*d));
      if(proximity<.01)continue;
      const spot=min(width-2*d,max(2*d,px));
      glow(c,u+spot,v+height*.68,16*d,"#ffcc7c",alpha*proximity*sun*.67);
      c.fillStyle="#ffedb9";
      for(let j=0;j<4;j++){
        const line=round(spot+d*4*sin(t*.4+j*3));
        const span=round(d*(5+3*cos(t*.27+j*7.3)));
        c.globalAlpha=alpha*proximity*sun*.68;
        c.fillRect(u+line-span,v+round(height*.79)+j*2,span*2,1);
      }
    }
    if(sun){
      const sunX=round(sx*d),sunY=round(sy*d);
      glow(c,sunX,sunY,33*d,"#fff3bc",sun*(.16+.04*sin(t*.68)));
      c.fillStyle="#ffe89c";
      for(let j=-4;j<=4;j++){
        const radius=round(d*(22+14*sin(.31*t+j*31)));
        c.globalAlpha=sun*(.07+.13*cos(t*.5+j)**2);
        c.fillRect(sunX-radius,sunY+j*d*2,radius*2,1);
      }
      // Fine shafts of light run through the haze close to the horizon.
      if(dusk>.08){
        const {line}=brushes(c,d);
        for(let i=0;i<10;i++){
          const angle=sin(t*.19+i*3.89)*.032+(.13+i*.285);
          const dx=cos(angle),dy=sin(angle);
          for(let k=0;k<4;k++){
            const n=86+12*sin(i*10+k+t*.3);
            c.globalAlpha=sun*dusk*.077;
            line(sx*4+52*dx+k,sy*4+52*dy,sx*4+n*dx+k,sy*4+n*dy,"#ffdb8d");
          }
        }
      }
    }
    c.restore();
  }
  // The distant structures are between the hills and the first row of
  // houses. Their bases can vanish behind a rooftop but never cover a shop.
  function skylineWorks(f,d){
    const paint=palette(f);
    const dark=paint(0x0b1026,0x263957,0x301c3c);
    const steel=paint(0x182b48,0x4c6987,0x583251);
    const mid=paint(0x36557b,0x7897ad,0x974f5e);
    const silver=paint(0x5886b6,0xdae4ed,0xe68c78);
    const rim=paint(0x8dd6ec,0xffe6bb,0xffb779);
    const copper=paint(0x765060,0xc3572b,0xa54435);
    const gold=paint(0xc77755,0xfcac46,0xfe8541);
    const red=paint(0xb0374b,0xe0443d,0xc03345);
    const lit=f.lights===false?0:1-f.day*.86;
    const lamp=lit?paint(0xffde81,0xd4eaf3,0xffdb79):mid;
    const glass=lit?paint(0x78edeb,0x92d6ef,0xffac79):mid;
    const crane=surface(70*d,62*d),tower=surface(28*d,70*d);
    crane.translate(18*d,15*d);tower.translate(14*d,23*d);
    // The crane's mast has a rear face visible between the two side rails.
    {
      const {box:b,line:l}=brushes(crane,d);
      for(let j=0;j<8;j++){
        const y=5+20*j;
        l(-5,y,9,y+20,steel);l(9,y,-5,y+20,mid);
        l(-9,y,5,y+20,dark);l(5,y,-9,y+20,dark);
        l(-8,y,6,y+20,copper);l(6,y,-8,y+20,copper);
        b(-10,y,21,2,dark);b(-9,y,18,1,gold);
        for(const x of [-10,5,9]){
          b(x,y,3,20,dark);b(x,y,1,20,x===9?mid:gold);
          b(x-1,y,4,3,copper);b(x,y,2,1,rim);
        }
        for(let i=3;i<20;i+=4)b(-5,y+i,5,1,mid);
      }
      l(-5,7,-5,157,dark);l(0,7,0,157,dark);
      for(const x of [-55,-42,79,141,175]){
        l(-2,-47,x,-12,dark);
        l(-1,-45,x,-10,steel);
      }
      for(let j=0;j<4;j++){
        const y=-48+10*j,r=2+j*2;
        l(-r,y,r+2,y+10,steel);l(r,y,-r-2,y+10,copper);
        l(-r,y,-r-2,y+10,dark);l(r,y,r+2,y+10,dark);
        l(-r+1,y,-r-1,y+10,gold);b(-r,y,2*r+1,1,dark);
      }
      b(-4,-49,9,4,dark);b(-3,-49,6,1,rim);
      for(let x=-60;x<180;x+=12){
        l(x,-10,x+6,-2,dark);l(x+6,-2,x+12,-10,dark);
        l(x+1,-10,x+7,-2,gold);l(x+7,-2,x+13,-10,gold);
        b(x,-10,1,9,mid);b(x+1,-11,2,2,rim);
        if(x%24===0){
          b(x,-16,1,5,steel);b(x,-16,23,1,mid);
          b(x,-14,23,1,steel);
        }
      }
      b(-62,-12,248,2,dark);b(-62,-13,248,1,rim);
      b(-62,-2,248,4,dark);b(-62,-2,248,1,gold);
      b(-62,2,249,1,mid);
      for(let i=0;i<5;i++){
        const x=-60+i*7;
        b(x,2,7,15,dark);b(x+1,5,6,10,steel);
        b(x+1,4,5,2,silver);b(x+1,13,4,1,mid);
      }
      b(-14,2,29,6,dark);b(-13,4,26,2,mid);
      b(-17,8,36,3,copper);b(-16,9,34,1,rim);
      // Operator's cabin, a little ladder, and a pair of roof lamps.
      b(11,2,24,21,dark);b(12,4,22,17,copper);
      b(14,5,18,11,steel);b(15,6,16,9,lamp);
      b(18,6,3,9,glass);b(29,6,2,7,glass);
      b(20,10,4,3,steel);b(19,13,6,3,steel);b(22,9,1,1,dark);
      b(23,5,1,11,dark);b(14,17,18,2,gold);
      b(9,1,28,2,mid);b(7,22,30,2,dark);
      b(34,20,3,2,lamp);b(11,23,2,1,lamp);
      for(let k=0;k<4;k++)b(14+k*5,20,2,1,dark);
      glow(crane,23*d/4,10*d/4,4*d,"#ffb041",.32*lit);
    }

    // A fluted concrete shaft, two cantilevered observation decks and a
    // striped radio mast. Continuous strips of glass wrap around the rim.
    {
      const {box:b,line:l}=brushes(tower,d);
      for(let i=0;i<172;i++){
        const r=6+round(i*i/1700);
        b(-r,i,2*r+1,1,dark);b(-r+1,i,r*1.6,1,steel);
        b(-r+2,i,r*.65,1,mid);b(-r+1,i,1,1,silver);
        b(-r+3,i,1,1,i%17===0?dark:silver);b(1,i,1,1,dark);
      }
      b(-1,-86,3,60,dark);b(-1,-83,1,54,silver);
      for(let j=0;j<7;j++){
        const y=-73+j*6,r=1+floor(j/2);
        b(-r,y,2*r+1,6,dark);b(1-r,y,2*r-1,6,j%2?red:silver);
        b(1-r,y,1,5,j%2?gold:rim);
        if(j%2){
          b(-r-3,y-1,2*r+7,2,dark);
          b(-r-3,y,2*r+7,1,mid);
        }
      }
      for(const side of [-1,1]){
        l(side*3,-51,side*17,-25,steel);
        b(side*8,-35,1,13,dark);
        b(side*8,-36,2,2,lamp);
      }
      b(-11,-32,23,11,dark);b(-10,-31,21,6,steel);
      for(let i=-9;i<10;i+=4)b(i,-30,2,4,glass);
      for(let j=0;j<8;j++){
        const r=12+4*j;
        b(-r,-27+j,2*r+1,1,j===0?rim:j%2?mid:steel);
      }
      b(-43,-20,87,3,dark);b(-42,-20,85,1,rim);
      b(-38,-17,77,11,dark);b(-37,-16,75,9,steel);
      for(let i=-6;i<=6;i++){
        const x=i*6;
        b(x-2,-15,5,6,i%3?glass:lamp);
        b(x-2,-15,5,1,rim);b(x-2,-13,1,4,mid);
        if(i%4===0)b(x,-11,2,2,steel);
      }
      b(-40,-8,81,3,dark);b(-39,-7,79,1,red);
      for(let j=0;j<14;j++){
        const r=36-2*j;
        b(-r,-5+j,r*2+1,1,j===0?rim:j%4?steel:dark);
        b(-r,-5+j,r*.5,1,mid);
      }
      b(-17,10,35,3,dark);b(-15,12,31,1,mid);
      for(let j=-13;j<=13;j+=4)b(j,13,2,1,lamp);
      for(const side of [-1,1]){
        l(side*6,20,side*15,13,steel);
        l(side*6,-1,side*33,-5,mid);
      }
      glow(tower,0,-12*d/4,7*d,"#6afaff",.17*lit);
    }
    return {crane:crane.canvas,tower:tower.canvas,dark,steel,mid,silver,rim,copper,gold,red,glass,lamp,lit};
  }
  // Keep the frame and rim geometry with the skyline palette. The rotating
  // lattice is a small reusable bitmap, updated at full scene cadence.
  function wheelParts(d,p){
    const {dark,steel,mid,silver}=p;
    const legs=surface(28*d,27*d),{line:l}=brushes(legs,d);
    legs.translate(14*d,0);
    for(const dir of [-1,1]){
      for(let k=0;k<6;k++)l(-3+k,0,dir*41-3+k,105,[dark,mid,silver,steel,mid,dark][k]);
      l(0,0,dir*54,106,steel);
      for(let j=0;j<8;j++){
        const x=dir*(j+1)*4.7,y=(j+1)*12;
        l(x,y,dir*(j+1)*6.1,y,steel);
      }
    }
    const radius=18*d,size=2*radius+1,disc=surface(size,size);
    const image=disc.createImageData(size,size),pixels=new Uint32Array(image.data.buffer);
    const neon=[p.glass,"#ff789b",p.lamp,"#69e7cd"];
    // Use native RGBA packing on both little- and big-endian hosts.
    const swatch=new Uint8ClampedArray(4),packed=new Uint32Array(swatch.buffer);
    const rgba=[dark,steel,mid,silver,...neon].map(hex=>{
      const color=parseInt(hex.slice(1),16);
      swatch.set([color>>16,color>>8&255,color&255,255]);
      return packed[0];
    });
    // Match brushes() rounding even where two rim segments share a pixel.
    const px=x=>round(x*d/4);
    function strand(x,y,u,v,color){
      const count=max(1,px(max(abs(u-x),abs(v-y))));
      for(let j=0;j<=count;j++)
        pixels[(radius+px(y+(v-y)*j/count))*size+radius+px(x+(u-x)*j/count)]=color;
    }
    for(let i=0;i<128;i++){
      const q=i*Math.PI/64,r=(i+1)*Math.PI/64;
      strand(72*cos(q),72*sin(q),72*cos(r),72*sin(r),1);
      strand(70*cos(q),70*sin(q),70*cos(r),70*sin(r),2);
      strand(68*cos(q),68*sin(q),68*cos(r),68*sin(r),p.lit?4+i%32:3);
    }
    const indices=[],inks=[];
    for(let i=0;i<pixels.length;i++)if(pixels[i]){
      indices.push(i);inks.push(pixels[i]-1);
    }
    return {legs:legs.canvas,disc,image,pixels,strand,radius,neon,rgba,
      indices:Uint16Array.from(indices),inks:Uint8Array.from(inks),
      palette:Uint32Array.from([...rgba.slice(0,3),...Array(32).fill(0)]),
      cabins:new Int16Array(32)};
  }
  function ferris(c,f,d,p){
    const {box:b,line:l}=brushes(c,d),{dark,steel,mid,silver,rim,lamp,lit}=p;
    const step=Math.PI/8,phase=f.t*.082;
    const {legs,disc,image,pixels,strand,radius,neon,rgba,indices,inks,palette,cabins}=p.wheel;
    const colors=["#258a96","#c83663","#e67b27","#146f76"];
    pixels.fill(0);
    for(let i=0;i<16;i++){
      const q=phase+step*i,u=cos(q),v=sin(q);
      const x=round(72*u),y=round(72*v);
      const tx=round(62*cos(q+step/2)),ty=round(62*sin(q+step/2));
      strand(0,0,x,y,rgba[1]);strand(0,0,tx,ty,rgba[2]);
      strand(x,y,tx,ty,rgba[0]);strand(tx,ty,72*cos(q+step),72*sin(q+step),rgba[0]);
      strand(61*u,61*v,61*cos(q+step),61*sin(q+step),rgba[3]);
      cabins[i*2]=x;cabins[i*2+1]=y;
    }
    if(lit)for(let i=0;i<32;i++)palette[3+i]=rgba[4+floor(mod(i*.125-f.t*.71,4))];
    for(let i=0;i<indices.length;i++)pixels[indices[i]]=palette[inks[i]];
    disc.putImageData(image,0,0);
    c.drawImage(disc.canvas,-radius,-radius);
    for(let i=0;i<48;i++){
      const q=phase+i*step/3;
      b(71*cos(q),71*sin(q),2,2,lit?lamp:rim);
    }
    c.drawImage(legs,-14*d,0);
    for(let i=0;i<16;i++){
      const x=cabins[i*2],y=cabins[i*2+1],tint=colors[i%4],shine=lit?neon[i%4]:silver;
      l(x,y-1,x-4,y+4,steel);l(x,y-1,x+4,y+4,steel);
      b(x-1,y-1,3,2,dark);b(x-6,y+3,13,8,dark);b(x-5,y+4,11,8,tint);
      b(x-6,y+3,13,1,shine);b(x-4,y+5,9,4,dark);
      b(x-4,y+5,4,3,shine);b(x+1,y+5,3,3,shine);
      b(x-4,y+10,9,1,mid);b(x-3,y+12,7,1,dark);
      glow(c,round(x*d/4),round((y+6)*d/4),d*3,shine,.28*lit);
    }
    for(let i=-10;i<=10;i++){
      const r=round(sqrt(100-i*i));
      b(-r,i,r*2+1,1,abs(i)>8?dark:steel);
    }
    for(let i=0;i<8;i++){
      const q=phase+step*2*i;
      b(7*cos(q)-1,7*sin(q)-1,2,2,lit?neon[i%4]:silver);
    }
    b(-3,-3,7,7,dark);b(-2,-2,5,5,lamp);b(-1,-1,3,3,rim);
    glow(c,0,0,d*6,lamp,.34*lit);
  }
  function landmarks(f,city){
    const c=f.ctx,d=f.detail;
    // A visitor can be seen through the cables AND beneath the same span.
    c.drawImage(bridgeFor(f,city,d).shore,city.bridgeX-44,f.foot-40,88,18);
    if(memory.horizon!==city){
      memory.horizon=city;memory.structures=skylineWorks(f,d);
    }
    const p=memory.structures,{dark,steel,mid,silver,rim,gold,lit}=p;
    const {box:b,line:l}=brushes(c,d);
    const ox=round(f.w/2);
    const start=(x,y)=>{c.save();c.translate(x,y);c.scale(1/d,1/d)};
    const beacon=(x,y,delay)=>{
      if(!lit)return;
      const shine=max(0,cos(f.t*2.85+delay))**16;
      glow(c,round(x*d/4),round(y*d/4),4*d,"#ff4a42",(.22+.76*shine)*lit);
      b(x-1,y-1,3,3,shine>.65?"#fffbb0":"#ff4c53");
    };
    if(ox+119<f.w+14){
      start(ox+119,f.foot-59);
      c.drawImage(p.tower,-14*d,-23*d);
      if(lit){
        for(let i=0;i<21;i++){
          const x=-40+4*i;
          b(x,-18,2,1,mod(i-floor(f.t*5),7)<2?p.lamp:mid);
        }
        const x=round(38*sin(f.t*.37));
        glow(c,round(x*d/4),-3*d,3*d,rim,.59*lit);
      }
      beacon(0,-86,.8);c.restore();
    }
    if(ox-224+52>0){
      start(ox-224,f.foot-56);
      c.drawImage(p.crane,-18*d,-15*d);
      // Lift, traverse, lower, and travel back with an empty hook.
      const t=mod(f.t+6,44);
      const travel=ease((t-5)/10)-ease((t-27)/10);
      const lift=ease(t/5)-ease((t-15)/5)+ease((t-22)/5)-ease((t-37)/5);
      const x=round(48+76*travel);
      // The load is released below even the lowest visible roof line.
      const y=round(164-138*lift);
      const end=x+round(2.4*sin(t*1.77)*lift+unit(abs(f.wind)/35)*Math.sign(f.wind)*3);
      l(x-2,3,end-2,y,steel);l(x+3,3,end+3,y,dark);
      b(x-7,1,15,7,dark);b(x-6,3,13,3,gold);b(x-4,2,2,3,steel);b(x+3,2,2,3,steel);
      b(end-4,y-2,9,6,dark);b(end-3,y-2,7,4,gold);
      b(end,y+3,2,5,dark);b(end,y+7,4,1,dark);b(end+3,y+5,1,2,dark);
      if(t<21){
        l(end,y+6,end-10,y+15,dark);l(end,y+6,end+10,y+15,dark);
        b(end-13,y+15,27,10,dark);b(end-12,y+16,25,7,p.copper);
        b(end-12,y+16,25,2,rim);b(end-12,y+20,25,1,gold);
        for(const k of [-9,7])b(end+k,y+15,2,10,steel);
      }
      beacon(0,-50,0);beacon(184,-13,2.4);
      c.restore();
    }
    if(ox-119+23>0){
      if(!p.wheel)p.wheel=wheelParts(d,p);
      start(ox-119,f.foot-39);
      ferris(c,f,d,p);c.restore();
    }
  }
  window.WCHarbor={sky,river,landmarks};
})();
