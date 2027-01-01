// Native street scenes. Keep the 20 Hz choreography at a fixed pixel scale.
(() => {
  "use strict";
  const {min,max,round,floor,sin}=Math;
  const duration={robot:7,wrench:9,coffee:9,nap:9,umbrella:8,snowman:16,supervisor:24,van:12,truck:14};
  const data=window.WCExtraTiles;
  const unpack=s=>Uint8Array.from(atob(s),x=>x.charCodeAt(0));
  const rgb=unpack(data.rgb), pixels=unpack(data.pixels);
  const actors=unpack(data.objects),refs=unpack(data.refs),index=unpack(data.offsets);
  const word=(arr,n)=>arr[n*2]|arr[n*2+1]<<8;
  const ease=x=>(x=max(0,min(1,x)), x*x*(3-2*x));
  const cache=new Map();
  // Packed scanlines are shared between poses. Expand only visited frames.
  function sprite(id){
    if(cache.has(id))return cache.get(id);
    const h=word(refs,id),img=document.createElement("canvas");
    let w=1;
    for(let j=0;j<h;j++){
      const start=2*word(refs,id+j+1);
      w=max(w,pixels[start]+pixels[start+1]);
    }
    img.width=w;img.height=h;
    const ctx=img.getContext("2d"),buf=ctx.createImageData(w,h);
    for(let j=0;j<h;j++){
      const start=2*word(refs,id+j+1);
      for(let i=0;i<pixels[start+1];i++){
        const col=pixels[start+2+i]*3;
        if(!col)continue;
        const k=(j*w+pixels[start]+i)*4;
        buf.data[k]=rgb[col];buf.data[k+1]=rgb[col+1];
        buf.data[k+2]=rgb[col+2];buf.data[k+3]=255;
      }
    }
    ctx.putImageData(buf,0,0);
    cache.set(id,img);
    return img;
  }
  function pose(ctx,frame,part){
    for(let i=word(index,frame);i<word(index,frame+1);i++){
      const x=actors[4*i+2],y=actors[4*i+3];
      if(part && (part<0?x>=80:x<80))continue;
      ctx.drawImage(sprite(word(actors,2*i)),x,y);
    }
  }
  function rect(c,x,y,w,h,ink){
    if(w<=0||h<=0)return;
    c.fillStyle=ink;c.fillRect(x,y,w,h);
  }
  function glow(c,x,y,r,color,strength){
    const g=c.createRadialGradient(x+.5,y+.5,0,x+.5,y+.5,r);
    g.addColorStop(0,color);g.addColorStop(1,color+"00");
    c.globalAlpha=strength;
    rect(c,x-r,y-r,2*r+1,2*r+1,g);
    c.globalAlpha=1;
  }
  function beam(c,x,y,dir,range=10){
    glow(c,x,y,6,"#ffd450",.35);
    for(let i=1;i<=range;i++){
      const half=floor(.15*i);
      c.globalAlpha=.33*(1-i/range);
      rect(c,x+dir*i,y-half,1,1+half+floor(i*.25),"#ffeb86");
    }
    c.globalAlpha=1;
  }
  function load(c,x,percent){
    rect(c,x+18,110,floor((percent+2)/4),2,"#77ffb6");
    for(let i=0;10*i<percent;i++){
      const left=x+36-i%5*8,base=107-floor(i/5)*8;
      const size=round(.8*min(10,percent-10*i)),top=base-size+1;
      rect(c,left,top,7,size,"#bf5a20");
      rect(c,left+1,top,5,size-1,"#ffae43");
      rect(c,left+5,top,2,size-1,"#e5832a");
      if(size>2)rect(c,left+3,top,1,3,"#ffe8a6");
      if(size>4)rect(c,left+1,base-1,2,1,"#ab4322");
      if(size===8){
        rect(c,left,base-7,7,1,"#ffcf6a");
        rect(c,left+3,base-7,1,2,"#fff6ca");
      }
    }
  }
  // Local ambient demonstrations. No system status or download history is read.
  function vehicle(c,name,t){
    const truck=name==="truck", sign=truck?1:-1;
    const travel=round(120*ease(min(t,duration[name]-t)/2.6));
    const x=truck?-65+travel:163-travel;
    beam(c,x+(truck?60:0),106,sign);
    c.drawImage(sprite(data[name][travel%19]),x,84);
    if(truck){
      load(c,x,round(100*max(0,min(1,(t-2.7)/7.6))));
    }else{
      for(const side of [-1,1]){
        const u=x+29+10*side,color=side>0?"#fe233c":"#2772fc";
        const value=.5+.5*side*sin(t*2*Math.PI/1.1);
        glow(c,u,90,10,color,value*.76);
        rect(c,u-1,90,3,2,color);
        c.globalAlpha=value;
        rect(c,u,90,1,1,"#ebffff");
        c.globalAlpha=1;
      }
    }
  }
  // Detailed scenes use the same feet, hard hats and grips as the ladder crew.
  // Local coordinates face the nearest open street, with the pavement at y=0.
  const ramp=(t,a,b)=>max(0,min(1,(t-a)/(b-a)));
  const glide=(t,a,b)=>ease(ramp(t,a,b));
  const idle=(t,hat)=>((t+hat*.8)%3.2<.12?25:24);
  const wave=t=>26+(floor(6*t)&1);
  function step(x,dir,hat){
    const period=hat%2?8:10;
    return floor(((dir*x+3*hat)%period+period)%period*12/period);
  }
  function kit(f){
    const c=f.ctx,d=f.detail,p=v=>round(v*d)/d;
    function box(x,y,w,h,ink){
      rect(c,p(x),p(y),max(1/d,p(x+w)-p(x)),max(1/d,p(y+h)-p(y)),ink);
    }
    function line(x,y,u,v,ink,size=.35){
      const n=max(1,Math.ceil(d*max(Math.abs(u-x),Math.abs(v-y))));
      for(let i=0;i<=n;i++)box(x+(u-x)*i/n-size/2,y+(v-y)*i/n-size/2,size,size,ink);
    }
    function person(x,dir,hat,phase,reach=0,height=6,lean=0,y=0){
      const grip=reach?(12+round(reach))*10+min(10,max(1,round(height))):0;
      window.WCTeam.draw(c,p(x),p(y),dir,hat,phase,lean,grip,d);
    }
    return {c,d,p,box,line,person};
  }

  function rest(k,t,total,nap,mirror){
    const {box,line,person,c}=k;
    const q=min(t,total-t),dir=t<total/2?1:-1;
    // Leave enough time for both walks even on a nine-second break.
    for(let i=0;i<2;i++){
      const home=i?53:26,hat=nap?3-i:i;
      const x=home-25*max(0,2.62-q);
      if(x<-10)continue;
      if(q<2.62){
        person(x,dir,hat,step(x,dir,hat));
        continue;
      }
      const u=(t-2.62)%5.2;
      if(!i){
        const gesture=q>3.1&&u>1.3&&u<2.7;
        person(x,1,hat,nap&&gesture?wave(t):idle(t,hat),
          !nap&&gesture?3:0,9.5+sin(t*16));
        continue;
      }
      // A low folding stool and two staggered highlights on its front legs.
      const seat=glide(q,2.62,2.93);
      const h=3.9*seat;
      for(const dx of [-3,2]){
        box(x+dx,-h+.9,.85,h,"#34476a");
        box(x+dx,-h+.9,.35,h*.65,"#9fbed5");
      }
      box(x-3.6,-h+.35,7,min(h,.95),"#73432a");
      box(x-3.6,-h+.35,7,min(h,.35),"#ffc57d");
      const sip=nap?0:glide(u,.7,1.35)*(1-glide(u,2.36,3.05))*glide(q,3,3.45);
      const hold=5+round(2*sip);
      const phase=q<2.83?24:nap&&q>3.15?29:28;
      person(x,-1,hat,phase,nap?0:-4+round(2*sip),hold);
      if(nap){
        if(q<3.12)continue;
        for(let j=0;j<2;j++){
          const a=((t-3.12)*.48+j*.5)%1;
          const z=x+3+3*a+sin(5*a),y=-14-11*a,r=1.6+a*1.6;
          c.globalAlpha=glide(q,3.12,3.37)*sin(Math.PI*a);
          line(z,y,z+r,y,"#c0f6ff",.6);
          line(mirror?z:z+r,y,mirror?z+r:z,y+r,"#c0f6ff",.6);
          line(z,y+r,z+r,y+r,"#c0f6ff",.6);
        }
        c.globalAlpha=1;
      }else{
        const a=x-7+2.5*sip,b=-5.85-2.1*sip;
        c.globalAlpha=glide(q,2.8,3.04);
        box(a+2.7,b+.25,1.4,1.9,"#b6cbdb");
        box(a+2.7,b+.7,.9,1,"#485479");
        box(a,b,3,2.45,"#84a4bd");
        box(a,b,2.3,2.2,"#f1ffff");
        box(a+.2,b,2.6,.4,"#9d5328");
        box(a+.1,b+1,2.45,.52,"#e85f34");
        for(let j=0;j<7;j++){
          const v=(t*4+j*.7)%5;
          c.globalAlpha=.78*(1-v/5)*glide(q,2.8,3.04);
          box(a+1.25+.68*sin(t*4+v),b-v-.6,.42,.7,"#fffeee");
        }
        c.globalAlpha=1;
      }
    }
  }

  function wrench(k,t){
    const {line,box,person,c}=k;
    const a=-9+98*ramp(t,0,3.2)-98*ramp(t,6.1,8.82);
    const b=-9+79*ramp(t,1.3,3.82)-79*ramp(t,5.88,8.17);
    const drop=ramp(t,3.18,3.60),bounce=ramp(t,3.60,3.89);
    const lift=glide(t,4.38,5.12),turn=glide(t,5.47,5.93);
    // Keep the handle in one glove and the jaw in the other during the handoff.
    const x=a-4-2*(drop-lift),y=-5+4*drop*drop-7*bounce*(1-bounce)-5*lift+turn;
    const angle=.58*(1-drop+turn),dx=Math.cos(angle),dy=sin(angle);
    const ah=t<3.18||t>5.02,bd=t>5.88?-1:1,ad=t<3.18?1:-1;
    person(a,ad,0,t<3.2||t>=6.1?step(a,ad,0):idle(t,0),
      ah?x-a:t>3.62&&t<4.64?-4:0,ah?-y:10);
    const helping=t>3.86&&t<5.43;
    const pickup=glide(t,3.86,4.23);
    const phase=t<3.82||t>5.88?step(b,bd,1):t>4.06&&t<4.84?30:
      t>5.5?wave(t):idle(t,1);
    person(b,bd,1,phase,helping?x-8*dx-b:0,5-(5+y)*pickup,helping?1:0);
    const steel=(u,v,U,V,col,w)=>line(x-u*dx+v*dy,y-u*dy-v*dx,x-U*dx+V*dy,y-U*dy-V*dx,col,w);
    steel(0,0,7.2,0,"#354e6f",1.3);
    steel(0,.15,7.2,.15,"#c2e8fa",.75);
    steel(0,0,3,0,"#b1262d",1.25);
    steel(.2,.2,2.75,.2,"#ff6a41",.6);
    steel(6.6,-.85,6.6,.85,"#86add5",1);
    for(const s of [-1,1])steel(6.75,s*.99,8.6,s*.99,"#ebfcff",.66);
    if(t>3.4&&t<4.7){
      const v=-23+2*(1-glide(t,3.4,3.57));
      c.globalAlpha=1-glide(t,4.51,4.7);
      box(a-1,v,2,3.1,"#ffac29");box(a-.75,v+2,1.5,2.6,"#ffdc42");
      box(a-.5,v+.3,.5,2,"#fff9b2");box(a-.75,v+5.6,1.5,1.5,"#fff4a8");
      c.globalAlpha=1;
    }
  }

  function showers(k,t){
    const {c,person,box,d,p}=k;
    const q=min(t,8-t),dir=t<4?1:-1;
    for(let j=0;j<3;j++){
      const x=-12-26*j+30*q;
      if(x<-27)continue;
      const lean=dir*round(1.4+.68*sin(3*q+j*.8)),cx=p(x+lean);
      const lamp=cx+dir*7;
      glow(c,lamp,-6,5,"#ffdf78",.32);
      for(let i=0;i<23;i++){
        c.globalAlpha=.42*(1-i/23);
        box(lamp+dir*i,-6.8+i*.055,1,1.8+i*.26,"#ffe993");
      }
      c.globalAlpha=1;
      person(x,dir,j,step(x,dir,j),lean+dir*4,6,lean);
      box(cx+(dir<0?-7:4),-6.7,3,1.48,"#506380");
      box(cx+(dir<0?-7:4),-6.7,3,.4,"#a4cedd");
      box(lamp-.45,-7,.9,2.05,"#fff5b4");
      window.WCTeam.canopy(c,cx,0,j,d);
    }
  }

  function snowman(k,t){
    const {c,box,line,person,d}=k;
    function ball(x,y,r){
      if(r<.1)return;
      for(let row=-floor(r*d);row<=floor(r*d);row++){
        const dy=row/d,span=Math.sqrt(r*r-dy*dy);
        box(x-span,y+dy,2*span,1/d,"#609cc5");
        box(x-span,y+dy,span*(1.72-.23*dy/r),1/d,"#9ed3ec");
        if(dy<r*.8)box(x-span,y+dy,span*(1.32-.63*dy/r),1/d,"#d1eff9");
        if(dy<r*.43)box(x-span*.94,y+dy,span*(.87-.73*dy/r),1/d,"#f7ffff");
      }
    }
    const roll=ramp(t,0,3),x=-8+92*roll,r=4+3*roll;
    const melt=glide(t,12,14.7),water=14*(glide(t,12,13.7)-glide(t,14.45,15.77));
    if(water>.3){
      box(84-water,-.62,water*2,1.42,"#447da1");
      box(84-water*.84,-1,water*1.68,.7,"#79c1ee");
      box(83.8+.77*water*sin(7*t),-.92,.82,.39,"#f1fcff");
    }
    const head=glide(t,4.23,4.99),lift=glide(t,3.8,4.75);
    const hx=72+12*head,hy=-4-13.25*lift;
    if(melt<1){
      c.save();
      c.beginPath();c.rect(-18,-31,125,32);c.clip();c.translate(0,k.p(31*melt));
      ball(x,.5-r,r);
      if(t<3.12)box(x+.55*r*Math.cos(x/r),-r+.55*r*sin(x/r),1,.86,"#84c1ec");
      ball(hx,hy,4*glide(t,3.5,3.89));
      if(t>5.16){
        for(const ex of [82,85]){
          box(ex,-19.5,1.2,1.7,"#162844");
          box(ex+.2,-19.31,.45,.5,"#fcfdfe");
        }
        for(const dx of [-2,-1,0,1,2])box(83.5+dx,-16.3-.18*dx*dx,.66,.64,"#354776");
        for(const y of [-8,-5,-2]){
          box(83.6,y-.5,1.5,1.35,"#213552");box(83.6,y-.6,.84,.6,"#53678f");
        }
      }
      if(t>5.62){
        const droop=2*(glide(t,5.83,6.08)-glide(t,6.19,6.45));
        for(let i=0;i<10;i++){
          const v=-18+.1*i*droop;
          box(83.7-i*.5,v-.64+.066*i,.6,1.8-.14*i,"#ed5929");
          box(83.7-i*.5,v-.6+.066*i,.6,.54-.02*i,"#ffb03a");
        }
      }
      if(t>6.68){
        const len=10*glide(t,6.68,7.05);
        box(79,-14.5,len,2.4,"#bf173d");box(79,-14.6,len,1.56,"#f63645");
        for(let i=1;i<len-.4;i+=2.74)box(79+i,-14.6,.69,2.15,"#ffb235");
        if(t>7.05){
          const tip=87+3*glide(t,7.05,7.3);
          line(87,-13,tip,-7.2,"#fd4055",2.3);
          line(tip-1.6,-8,tip+.5,-8.9,"#ffc54f",.59);
        }
      }
      if(t>7.38){
        const u=78+6*glide(t,7.38,7.98),v=-17-5*glide(t,7.38,7.84);
        box(u-3.5,v-5,7,5.8,"#233e6a");box(u-3.5,v-5,5,4,"#345781");
        box(u-2.6,v-4.7,.74,2.75,"#6688a1");box(u-3.5,v-5,5,.53,"#d0ebff");
        box(u-3.5,v-2,7,1.65,"#65defa");box(u-2,v-2,1.5,1.5,"#ffb336");
        box(u-5.3,v,10.6,1.1,"#203950");box(u-5.3,v,6.9,.38,"#7193ac");
      }
      for(const s of [-1,1]){
        if(t<(s<0?8.92:8.07))continue;
        const tip=s>0?1.7*sin(t*8):0;
        line(84+s*6,-8,84+s*9,-10,"#b86429",.9);
        line(84+s*9,-10,84+s*11,-14+tip,"#ffb567",.8);
        line(84+s*9,-10,84+s*12,-12+tip,"#e29154",.6);
      }
      c.restore();
    }
    if(t<3.12){
      const worker=x-r-4;
      person(worker,1,1,t<3?step(worker,1,1):24,4,r,1);
    }else if(t<11.06){
      const worker=73-9*ramp(t,3.12,3.52)+11*ramp(t,4.23,4.92)-84*ramp(t,8.34,11.06);
      const dir=t<3.52||t>=8.34?-1:1;
      const moving=dir<0||(t>4.23&&t<4.92);
      const grip=t>3.64&&t<4.97?[hx-3-worker,-hy-2]:
        t>5.56&&t<6.45?[4,16]:t>6.62&&t<7.12?[5,13]:t>7.3&&t<7.77?[4,16]:[0,6];
      person(worker,dir,1,moving?step(worker,dir,1):t>3.58&&t<4.13?30:idle(t,1),
        grip[0],grip[1],t>=4.7&&t<8.34?1:0);
      // The shared hand target supports up to ten rows. Extend its raised
      // forearm to the snowball when it is lifted above helmet height.
      if(grip[1]>10){
        const hand=worker+grip[0],elbow=worker+round(grip[0])+.5;
        line(elbow,-9.6,hand,-grip[1],"#35263b",1.56);
        line(elbow,-9.6,hand,-grip[1],"#e47a33",1);
        box(hand-.8,-grip[1]-.45,1.6,1.2,"#fdb966");
        box(hand-.6,-grip[1]-.5,1.27,.49,"#fff4c4");
      }
    }
  }

  function inspection(k,t,mirror){
    const {c,box,line,person}=k;
    const left=-39+round(101*ease(t/2.2))-round(101*ease((t-21.9)/2.1));
    const dir=t>2.2&&t<19&&floor(t/3)%2?-1:1;
    const hello=t>2.3&&t<3||t>21&&t<21.7;
    const point=t>7.3&&t<8.5||t>14.5&&t<15.9;
    beam(c,left+36,-6,1);
    person(left+14,dir,4,hello?wave(t):idle(t,4),point?dir*5:0,10,0,-5);
    // Sample the original parked car before the clipboard arrives. Keep the
    // windshield, but hide the original driver's head and moving arms.
    c.save();
    c.beginPath();
    c.rect(left,-9,37,10);
    c.rect(left,-17,8,8);
    c.rect(left+21,-17,16,8);
    c.clip();c.translate(left-62,-115);c.imageSmoothingEnabled=false;
    pose(c,data.clips.supervisor[0]+100,0);
    c.restore();
    for(const hub of [7,29])for(const side of [-1,1]){
      box(left+hub+side*1.72*Math.cos(left/3),-3+side*1.72*sin(left/3),.73,.73,"#c4e6f4");
    }
    if(t<18.7)return;
    // The assistant clears the lane before the driver reverses.
    const x=-20+66*ramp(t,18.7,20.54)-66*ramp(t,21.72,23.23);
    const turn=t>21.72?-1:1,walk=t<20.54||t>21.72;
    const y=-11+(walk ? .32*sin(x*.6) : 0);
    person(x,turn,1,walk?step(x,turn,1):idle(t,1),5,6);
    c.save();c.translate(k.p(x+9.6),k.p(y));if(mirror)c.scale(-1,1);
    box(-4.6,0,9.2,11,"#875132");box(-4,.65,8,9.6,"#ffe4b2");
    box(-3.63,.65,7.5,8.92,"#fff3cf");box(-2,-.55,4,1.8,"#7da0b5");
    box(-1.6,-.36,3.2,.6,"#e1fcff");box(-2.8,2,5.2,.5,"#bd9774");
    box(-2.8,3,3.7,.38,"#bd9774");
    const u=ramp(t,20.7,21.5);
    if(u>0){
      const a=min(1,u*3);
      line(-2.8,6,-2.8+1.9*a,6+1.9*a,"#008a51",1.24);
      if(u>1/3)line(-.9,7.9,-.9+3.7*(u*1.5-.5),7.9-4.1*(u*1.5-.5),"#008a51",1.24);
    }
    c.restore();
  }

  // The visiting robot keeps its seven-second route. Feet and piston arms
  // follow the chassis, while the antenna and the floating heart move freely.
  function robot(k,t){
    const {c,box,line,p}=k;
    const x=-14+92*(glide(t,0,2.6)-glide(t,4.4,7));
    const salute=glide(t,2.45,2.67)-glide(t,4.24,4.52);
    const cycle=Math.PI*x/7,swing=sin(cycle)*(1-salute);
    const y=-4-1.2*Math.abs(swing)-salute;
    const rim="#202040",shade="#4b478f",light="#d3dbff",white="#f8ffff";
    function shell(x,y,w,h,r,ink){
      box(x+r,y,w-2*r,h,ink);
      box(x,y+r,w,h-2*r,ink);
      box(x+.4*r,y+.4*r,w-.8*r,h-.8*r,ink);
    }
    function joint(x,y){
      shell(x-1.32,y-1.32,2.64,2.64,.81,rim);
      shell(x-.92,y-.92,1.84,1.84,.49,"#9686ea");
      box(x-.53,y-.64,.93,.87,light);
    }
    function piston(x,y,u,v){
      line(x,y,u,v,rim,1.95);
      line(x,y,u,v,"#827bc9",1.14);
      line(x,y-.27,u,v-.27,light,.36);
    }
    c.save();c.translate(p(x+.5),0);
    for(const s of [-1,1]){
      // Keep the shoes distinct even when both pistons retract.
      const hip=3*s,toe=hip+(swing>0?2.45:.66)*s*swing;
      const sole=.92-2*max(0,s*Math.cos(cycle))*(1-salute);
      piston(hip,y-.35,toe,sole-1.2);
      shell(toe-2.42,sole-1.84,4.84,1.84,.58,rim);
      box(toe-1.92,sole-1.58,3.8,.99,light);
      box(toe-1.5,sole-1.59,1.35,.42,white);
      box(toe+.38,sole-1.56,1.22,.96,"#8473c6");
      const elbow=8*s,hand=(10+salute)*s+salute*sin(4*Math.PI*t);
      const tip=y-2-(s>0?7*salute:0);
      piston(4*s,y-5,elbow,y-4);
      piston(elbow,y-4,hand,tip);
      joint(elbow,y-4);
      shell(hand-1.52,tip-1.56,3.04,3.12,.8,rim);
      shell(hand-1.11,tip-1.15,2.22,2.3,.57,"#6db6e0");
      box(hand-.8,tip-.77,1.48,1.26,"#b8fcfe");
      box(hand-.5,tip-.99,.73,.68,white);
    }
    c.translate(0,p(y));
    shell(-5.45,-8.2,10.9,8.85,1.7,rim);
    shell(-5,-7.65,10,7.8,1.28,shade);
    shell(-4.79,-7.49,9.24,6.8,1.2,"#8966df");
    box(-4,-6.8,7.3,.51,"#c0aaff");
    for(const s of [-1,1]){
      box(3.82*s-.4,-5.51,.7,.66,light);
      for(let j=0;j<3;j++)box(3.77*s-.47,-3.8+j*.8,.92,.4,shade);
    }
    shell(-2.87,-5.8,5.74,4.59,.78,rim);
    box(-2.2,-4.99,4.4,.46,"#464e8e");
    for(let i=0;i<4;i++){
      const h=i===(floor(6*t)%4)?2.23:1.28;
      box(-2.08+i*1.1,-2.05-h,.81,h,"#50ffbe");
    }
    const lamp=t%1<.5?"#ff4271":"#ffd64b";
    line(0,-18,0,-21.2,rim,1.36);
    line(0,-18,0,-21.2,light,.62);
    glow(c,-.5,-21.5,3.6,lamp,.34);
    shell(-1.5,-22.44,3,3,.8,rim);
    shell(-1.13,-22.07,2.26,2.26,.66,lamp);
    box(-.75,-21.81,.86,.75,white);
    shell(-8.52,-18.54,17.04,11.3,2.1,rim);
    shell(-8.08,-18.08,16.16,10.4,1.8,"#7887ce");
    shell(-8.08,-18.08,15.56,9.64,1.8,"#b5caff");
    box(-6.19,-18.08,11.9,.56,white);
    box(-7.49,-17.05,1.85,.54,"#e8ffff");
    shell(-6.91,-16.68,13.82,8.2,1.41,shade);
    shell(-6.61,-16.36,13.22,7.56,1.25,"#0e1e3e");
    box(-5.56,-15.99,11.21,.51,"#25446b");
    const blink=t%2<.2;
    for(const s of [-1,1]){
      const ex=s*3+.4*(1-2*glide(t,4.15,4.64));
      glow(c,ex-.5,-13.6,2.7,"#25fff9",blink ? .13 : .32);
      shell(ex-1,blink?-12.8:-14.8,2,blink ? .92 : 3,.42,"#55effd");
      if(!blink)box(ex-.6,-14.53,.81,.82,white);
    }
    box(-1.23,-10.65,2.46,.6,"#74eddc");
    if(salute>.6)for(const s of [-1,1]){
      box(1.34*s-.31,-11.2,.62,.7,"#74eddc");
      box(4.62*s-.72,-11.27,1.45,.49,"#ff80ad");
    }
    c.restore();
    if(t<=2.6||t>=4.4)return;
    const u=x+15,v=-22-10*glide(t,2.7,4.4);
    c.globalAlpha=glide(t,2.6,2.73)*(1-glide(t,4.22,4.4));
    const heart=["0110110","1111111","1111111","0111110","0011100","0001000"];
    for(let j=0;j<6;j++)for(let i=0;i<7;i++){
      if(heart[j][i]==="0")continue;
      box(u+i,v+j,1,1,j===5||i>4?"#c92061":"#ff4079");
    }
    box(u+1,v+.68,1.42,.64,"#ffe5ee");box(u+.4,v+1.4,.62,.79,"#ff9bb9");
    c.globalAlpha=1;
  }

  function detailed(f,name,age,length,right){
    const k=kit(f);
    if(name==="robot")robot(k,age);
    else if(name==="wrench")wrench(k,age);
    else if(name==="umbrella")showers(k,age);
    else if(name==="snowman")snowman(k,age);
    else if(name==="supervisor")inspection(k,age,right);
    else rest(k,age,length,name==="nap",right);
  }

  function draw(f,name,age,key){
    const half=name==="coffee"?-1:name==="nap"?1:0;
    const length=half?min(26,max(9,f.restDuration||9)):duration[name];
    if(!(age>=0&&age<length))return;
    if(f.detail>1&&(name==='truck'||name==='van'))return window.WCTraffic.service(f,name,age,key);
    const c=f.ctx;
    const fromRight=name==="nap"||name==="umbrella"||name==="van";
    // Choose the clearer sidewalk. Keep that edge for the entire visit,
    // including the return walk when the inspection crosses an hour boundary.
    const right=f.cx<f.w*.4 || (f.cx<=f.w*.6 && !!(key&1));
    c.save();
    c.translate(right?f.w:0,f.foot-115);
    if(right)c.scale(-1,1);
    if(f.detail>=2&&window.WCTeam&&name!=="truck"&&name!=="van"){
      c.translate(0,115);
      // Stop any light spill at the curb, above the seconds strip.
      c.beginPath();c.rect(0,-34,f.w,35);c.clip();
      detailed(f,name,age,length,right);
      c.restore();return;
    }
    if(fromRight){c.translate(160,0);c.scale(-1,1)}
    if(name==="truck"||name==="van"){
      vehicle(c,name,age);
    }else{
      const [start,count]=data.clips[half?"break":name];
      // Only loop seated poses. Both walks always play at their original speed.
      if(half && age>2.7){
        const hold=length-5.4;
        if(age>=length-2.7)age-=length-9;
        else{
          const cycles=2*floor(hold/7.2)+1;
          const phase=(age-2.7)*cycles/hold%2;
          age=2.7+3.6*(phase<=1?phase:2-phase);
        }
      }
      const i=min(count-1,floor(age*20)),t=i*.05;
      if(name==="supervisor"){
        const left=-39+round(101*ease(t/2.2))-round(101*ease((t-21.9)/2.1));
        beam(c,left+36,109,1);
      }
      if(name==="umbrella"){
        for(let j=0;j<3;j++){
          const q=min(t,8-t),dir=t<4?-1:1;
          const x=round(171+26*j-30*q);
          const tilt=round(1.4+.68*sin(3*q+j*.8));
          beam(c,x+dir*(6+tilt),109,dir,23);
        }
      }
      pose(c,start+i,half);
    }
    c.restore();
  }
  window.WCExtras={draw,duration};
})();
