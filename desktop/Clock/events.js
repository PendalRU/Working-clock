// City sprites and timed poses. Scheduling and real flight data live outside this renderer.
(() => {
  "use strict";
  const {min,max,sin,cos,abs,round,floor,PI,imul} = Math;
  const tau = PI * 2;
  const unit = a => max(0,min(1,a));
  const ease = a => { a=unit(a); return a*a*(3-2*a); };
  function hash(x) {
    x=imul(x^(x>>>16),0x7feb352d);
    x=imul(x^(x>>>15),0x846ca68b);
    return (x^(x>>>16))>>>0;
  }
  const random = n => hash(n) / 4294967296;
  const tiles = window.WCEventTiles;
  const sheets = Object.create(null);
  const rgb = atob(tiles.rgb);

  // Only decode a sheet when an actor first visits. Colour index zero is
  // transparent throughout, including the spaces between bicycle spokes.
  function sheet(name) {
    if(sheets[name]) return sheets[name];
    const [w,h,n,raw]=tiles[name], encoded=atob(raw);
    const img=document.createElement("canvas");
    // Pad the jet on each side so horizontal interpolation blends over the
    // actual sky. The other sprites use exact integer pixel placements.
    const pad=name==="plane"?1:0;
    img.width=w+2*pad; img.height=h*n;
    const ctx=img.getContext("2d"), pixels=ctx.createImageData(w,h*n);
    const frame=new Uint8Array(w*h), out=pixels.data;
    let i=0;
    for(let b=0;b<encoded.length;b+=2) {
      const count=encoded.charCodeAt(b), value=encoded.charCodeAt(b+1);
      for(let j=0;j<count;j++,i++) {
        const k=(frame[i%frame.length]^=value)*3;
        if(!k) continue;
        out[4*i]=rgb.charCodeAt(k);
        out[4*i+1]=rgb.charCodeAt(k+1);
        out[4*i+2]=rgb.charCodeAt(k+2);
        out[4*i+3]=255;
      }
    }
    ctx.putImageData(pixels,pad,0);
    return (sheets[name]=img);
  }
  function stamp(c,name,frame,left,top,reverse=false) {
    const [w,h]=tiles[name];
    c.save();
    c.translate(round(left)+(reverse?w:0),round(top));
    if(reverse) c.scale(-1,1);
    c.drawImage(sheet(name),0,h*frame,w,h,0,0,w,h);
    c.restore();
  }
  const glyphs=atob(tiles.glyphs), trail=atob(tiles.trail);
  const alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ- ";
  const white=["#ffffff","#f9fcff","#f3f9ff","#edf6ff","#e6f4ff","#e0f1ff","#daeeff"];
  function cityWidth(text) {
    if(typeof text!=="string" || !/^[a-z][a-z -]{0,22}[a-z]$/i.test(text))return 0;
    let width=-1;
    for(const ch of text.toUpperCase())width+=1+glyphs.charCodeAt(8*alphabet.indexOf(ch));
    return width;
  }
  function cityName(c,text,x,y,alpha=1) {
    if(!cityWidth(text))return;
    const letters=Array.from(text.toUpperCase(),ch=>alphabet.indexOf(ch)*8);
    c.save();
    c.globalAlpha*=unit(alpha);
    for(let shadow=1;shadow>=0;shadow--)for(let row=0;row<7;row++) {
      let left=round(x)+shadow;
      c.fillStyle=shadow?"#06112898":white[row];
      for(const index of letters) {
        const w=glyphs.charCodeAt(index), bits=glyphs.charCodeAt(index+1+row);
        for(let i=0;i<w;i++)if(bits>>(w-i-1)&1)c.fillRect(left+i,round(y)+row+shadow,1,1);
        left+=w+1;
      }
    }
    c.restore();
  }
  function aircraft(f) {
    const {age,city,heading,paint}=f.flight||{};
    const width=cityWidth(city);
    if(!width || !(age>=0&&age<14&&heading>=0&&heading<360))return;
    const c=f.ctx,y=round(f.top)+32,right=heading<180;
    // Both endpoints clear the complete sprite, including the 18-pixel wake.
    const left=-44+(f.w+64)*age/14;
    const center=right?left+11.5:f.w-1-left-11.5;
    const frame=2*(paint&15)+Number(age%1.1<.17);
    c.save();
    if(!right){c.translate(f.w,0);c.scale(-1,1)}
    if(f.detail>1)window.WCAviation.plane(f,left,y,paint,age);
    else {
    for(let j=0;j<2;j++) {
      c.fillStyle=j?"#71afe2":"#a4cdfc";
      for(let i=0;i<18;i++) {
        c.globalAlpha=trail.charCodeAt(18*j+i)*.9/255;
        c.fillRect(round(left)+i-18,y+j,1,1);
      }
    }
    c.globalAlpha=.9;
    c.imageSmoothingEnabled=true;
    c.drawImage(sheet("plane"),0,frame*13,26,13,left-1,y-6,26,13);
    }
    c.restore();
    cityName(c,city,center-(width-1)/2,y-18,ease(age/.52)*ease((14-age)/.52));
  }
  function halo(c,x,y,r,color) {
    const g=c.createRadialGradient(x,y,0,x,y,r);
    g.addColorStop(0,color);g.addColorStop(1,"transparent");
    c.fillStyle=g;c.fillRect(x-r,y-r,2*r,2*r);
  }
  function space(f,sign,seed,pad=30) {
    // Seek a clear pavement on the side opposite the dial. Avoid doors.
    const margin=min(pad,f.w*.25);
    let winner=margin, best=-Infinity;
    for(let x=margin;x<=f.w-margin;x+=5) {
      const clearance=min(abs(x-f.cx)-65,...f.gates.map(g=>abs(x-g)-22));
      const score=min(clearance,55)+random(x+seed)*9+sign*(x/f.w-.5)*8;
      if(score>best) { best=score;winner=x; }
    }
    return winner;
  }
  function vehicle(f,type,u,direction) {
    if(f.detail>1)return window.WCTraffic.draw(f,type,u,direction);
    const c=f.ctx,[w,h,frames]=tiles[type],bike=type==="bike";
    const travel=round((f.w+w+34)*u);
    const x=direction>0?travel-w-17:f.w+17-travel;
    const frame=floor(travel*frames/(bike?50:19))%frames;
    if(!bike) {
      const head=direction>0?x+w-1:x,y=f.foot-6;
      halo(c,head,y,9,"#ffe8886e");
      c.fillStyle="#fff7ab";
      for(let i=1;i<=16;i++) {
        c.globalAlpha=(1-i/17)*(.41-.25*f.day);
        c.fillRect(head+i*direction,y-floor(i/8),1,1+floor(i*.46));
      }
      c.globalAlpha=1;
    }
    stamp(c,type,frame,x,f.foot-h+1,direction<0);
  }
  function flock(f,u,direction,age) {
    const count=f.w>450?9:5;
    const travel=(f.w+24+11*count)*u;
    for(let i=0;i<count;i++) {
      const dx=travel-12-i*11;
      const x=direction>0?dx:f.w-dx;
      const y=f.foot*.32+sin(age*1.35+i)*2+sin(age*.47)*6
              + (i%2?-1:1)*Math.ceil(i*.5)*5;
      const flap=(age+i*.19)%2<1.36 ? round(3*sin(age*9+1.42*i)) : 1;
      if(f.detail>1)window.WCBirds.draw(f,3,flap+3,x,y,direction<0);
      else stamp(f.ctx,"swift",flap+3,x-4,y-4,direction<0);
    }
  }
  function bird(f,ticket,age) {
    const {dir,key,name}=ticket, species=+name.slice(-1);
    const spot=space(f,dir,key);
    const lamps=window.WCCity?.lamps;
    const post=Array.isArray(lamps) && name.startsWith("lamp") ?
      lamps.filter(l=>l.x>8 && l.x<f.w-8 && f.gates.every(x=>abs(l.x-x)>29))
           .sort((a,b)=>abs(a.x-spot)-abs(b.x-spot))[0]:null;
    const x0=post?post.x:spot-10*dir, feet=post?post.y-1:f.foot;
    const start=dir>0?-12:f.w+12, end=f.w-start;
    const x1=post?x0:x0+20*dir;
    const air=ticket.duration-8.2;
    const descent=air*(abs(x0-start)+105)/(abs(x0-start)+abs(end-x1)+210);
    const peckTime=age-descent;
    let x,y,frame;
    if(peckTime<0 || peckTime>=8.2) {
      const exiting=peckTime>=8.2;
      const phase=unit(exiting?(peckTime-8.2)/(air-descent):-peckTime/descent);
      const anchor=exiting?x1:x0;
      x=anchor+((exiting?end:start)-anchor)*phase*(.42+.58*phase);
      y=feet+(f.foot*.23-feet)*ease(phase*1.27)-sin(phase*PI)*12+sin(phase*17)*2;
      frame=floor(age*(26-3.8*species))%8;
    } else {
      const hop=peckTime%2.05, step=floor(peckTime/2.05);
      const jump=unit((hop-1.64)/.41);
      x=post?x0:x0+dir*5*(step+jump);
      y=post?feet:feet-sin(jump*PI)*3;
      frame=hop<.2?9:hop>1.3?11:hop>.8?8:10;
      if(!post&&hop<1.55) {
        const beak=hop%.78;
        if(beak<.26) frame=beak<.1?13:12;
        if(hop<.89) {
          f.ctx.fillStyle="#ffcc66";
          if(f.detail>1){
            const d=f.detail;
            f.ctx.fillRect(round((x+.5+5*dir)*d)/d,feet+.5,.5,.5);
            f.ctx.fillRect(round((x+.5+4*dir)*d)/d,feet+.5,1/d,1/d);
          }else f.ctx.fillRect(x+5*dir,feet,1,1);
        }
      }
    }
    if(f.detail>1)window.WCBirds.draw(f,species,frame,x,y,dir<0);
    else stamp(f.ctx,"birds",14*species+frame,x-5,y-8,dir<0);
  }
  // Keep the selected segment through rollovers. The bird leaves on the
  // first missing frame of that particular bar, even if it is replaced.
  const barBits=[1,64,8], centers=[-49,-20,19,48];
  let guest;
  function perch(f,ticket,age) {
    const {key,name}=ticket,species=+name.slice(-1);
    const masks=window.WCCrew?.masks?.(f);
    if(!masks)return;
    if(!guest || guest.name!==name || guest.key!==key || age<guest.age) {
      const slots=[];
      // The top of the leftmost digit is reserved for the temperature.
      for(let i=1;i<12;i++)if(masks[floor(i/3)]&barBits[i%3])slots.push(i);
      guest={name,key,slot:slots[hash(key)%slots.length],leave:ticket.duration-2};
    }
    guest.age=age;
    if(guest.slot===undefined)return;
    const digit=floor(guest.slot/3), part=guest.slot%3;
    const x0=f.cx+centers[digit], feet=f.top+24*part-4, right=digit<2;
    if(!(masks[digit]&barBits[part])) {
      // If the perch disappears in mid-approach, turn back in flight.
      if(age<1.8 && guest.turn===undefined)guest.turn=age;
      guest.leave=min(age,guest.leave);
    }
    const elapsed=age-guest.leave;
    if(elapsed>=2)return;
    const departing=elapsed>=0, turning=guest.turn!==undefined;
    let x=x0,y=feet,frame;
    if(departing || age<1.8) {
      const u=turning?(1-guest.turn/1.8)+guest.turn/1.8*elapsed/2:
        departing?elapsed/2:1-age/1.8;
      const edge=right===(departing&&!turning)?f.w+13:-13;
      // For very wide desktops, enter through the upper edge to avoid
      // crossing hundreds of pixels in less than two seconds.
      const dist=edge-x0, high=abs(dist)>205;
      x+=max(-205,min(205,dist))*u*(.34+.66*u);
      y+=((high?-8:27)-feet)*ease(u*1.35)-7*sin(PI*u)+1.2*sin(12*u);
      frame=floor(age*(26-3.8*species))%8;
    }else{
      const idle=age%(4.91+species*.28);
      frame=idle<.18?9:idle>2.67&&idle<2.97?10:idle>3.4&&idle<3.52?11:8;
    }
    if(f.detail>1)window.WCBirds.draw(f,species,frame,x,y,right===turning);
    else stamp(f.ctx,"birds",14*species+frame,x-5,y-8,right===turning);
  }
  function balloon(f,u,dir,age) {
    const x=(dir>0?u:1-u)*(f.w+42)-21;
    const y=f.foot*.29-7*sin(.54*age)-10*u;
    const fire=age%3.6<1.42;
    if(fire) halo(f.ctx,x,y+34,8,"#ffab5125");
    if(f.detail>1)window.WCAviation.balloon(f,x,y,age,fire);
    else stamp(f.ctx,"balloon",+fire,x-16,y);
  }
  function meteor(f,key,age,dir,count) {
    const c=f.ctx;
    for(let n=0;n<count;n++) {
      const dt=age-n*.54;
      if(dt<=0 || dt>=1.6) continue;
      const alpha=unit(dt/.16)*unit((1.6-dt)/.53);
      const x=round(8+random(key+n)*(f.w-108));
      const start=round(5+random(key+131+n)*f.foot*.19);
      const tint=["#87dbff","#ffbd88","#bea6ff"][n%3];
      for(let j=0;j<25;j++) {
        const step=round(dt*56)-j;
        if(step<0) break;
        const sx=x+round(step*(.63+.11*(n%4)));
        c.globalAlpha=alpha*(1-j/25)**2;
        c.fillStyle=j<3?"#fffee9":tint;
        c.fillRect(dir>0?sx:f.w-1-sx,start+step,j?1:2,1);
      }
    }
    c.globalAlpha=1;
  }
  function saucer(f,ticket,u,age) {
    const c=f.ctx,{dir,key}=ticket;
    const target=space(f,dir,key), start=dir>0?-30:f.w+30, exit=f.w-start;
    const enter=ease(u/.32), leave=ease((u-.68)/.32);
    const x=round(start+(target-start)*enter+(exit-target)*leave);
    const y=round(.18*f.foot+(f.foot*.82-57)*(enter-leave)+1.6*sin(age*3));
    const beam=ease((u-.32)/.055)*ease((.68-u)/.055);
    if(beam>0) {
      const drift=sin(age*1.72)*.18;
      c.globalAlpha=beam;
      for(let j=10;y+j<=f.foot;j++) {
        const radius=round(1+(j-7)*.32), cx=x+round(drift*j);
        c.fillStyle="#4df6da4c";
        c.fillRect(cx-radius,y+j,2*radius+1,1);
        c.fillStyle="#85fee990";
        c.fillRect(cx-radius,y+j,1,1);c.fillRect(cx+radius,y+j,1,1);
        if((j+floor(age*13))%9===0) {
          c.fillStyle="#c7ffff";c.fillRect(cx+round(radius*sin(age*5+j)),y+j,1,1);
        }
      }
      c.globalAlpha=1;
    }
    halo(c,x,y+3,23,"#64ddfc66");
    if(f.detail>1)window.WCAviation.ufo(f,x,y,age);
    else stamp(c,"ufo",floor(age*5)%4,x-19,y-7);
  }
  function dinosaur(f,ticket,t) {
    const c=f.ctx,{dir,key}=ticket, city=window.WCCity;
    const preferred=space(f,dir,key,73);
    // Leave room for eight strides and the tail before the quay begins.
    const anchor=f.bridgeX>f.w/2+1&&Math.abs(preferred-f.bridgeX)<142?
      Math.round(f.bridgeX-142):preferred;
    // Measure the skyline across the entire route once per layout. Using the
    // nearest roof every frame would make the visitor jump between buildings.
    let rim=f.foot-39;
    if(city?.roof) {
      const roofs=[];
      for(let dx=-54;dx<=54;dx+=3) {
        const ry=city.roof(anchor+dx);
        if(Number.isFinite(ry)) roofs.push(ry);
      }
      if(roofs.length) rim=roofs.sort((a,b)=>a-b)[floor(roofs.length*.38)];
    }
    const stride=max(0,min(8,(t-1.01)/.64)), step=floor(stride);
    const shift=ease(stride-step), lift=4*shift*(1-shift);
    const x=round(anchor+dir*8*(step+shift-4));
    const up=ease((t-.1)/1.51)*ease((7.88-t)/1.59);
    const ground=round(f.foot+5+(rim-23-f.foot-5)*up);
    const y=ground-round(2*lift);
    if(up===0){
      if(f.hideFront)city?.foreground?.(c);
      return;
    }
    // The dinosaur passes behind the actual skyline, so every tower and
    // antenna occludes exactly the same part in all its poses.
    c.save();
    if(!city?.foreground) {
      c.beginPath(); c.rect(0,0,f.w,rim); c.clip();
    }
    const pose=t<2?0:t<2.21?1:t<2.55?2:t<2.92?3:t<3.18?4:
               t<3.34?6:t<3.51?5:t<3.95?6:t<4.29?7:t<5.1?8:t<5.34?9:0;
    if(f.detail>1)window.WCDino.draw(f,x,y,ground,dir,pose,step,shift,lift);
    else classicDino(c,x,y,ground,dir,pose,step,shift,lift);
    c.restore();
    if(city?.foreground) city.foreground(c);
  }
  function classicDino(c,x,y,ground,dir,pose,step,shift,lift) {
    for(let i=1;i>=0;i--) {
      const swing=i!==(step&1);
      const hip=i?-4:-14, ankle=hip+(swing?1:-1)*(round(shift*8)-4);
      const foot=ground+29-(swing?round(5*lift):0);
      for(let v=y+16;v<=foot;v++) {
        const a=(v-y-16)/(foot-y-16);
        const cx=x+dir*round(hip+(ankle-hip)*a+10*a*(1-a));
        const radius=a<.45?3:2;
        c.fillStyle=i?"#1e7546":"#46b961";
        c.fillRect(cx-radius,v,2*radius+1,1);
        if(v===foot) {
          c.fillStyle="#ffdc83";
          c.fillRect(cx+(dir>0?3:-5),v,3,1);
        }
      }
    }
    stamp(c,"dino",pose,x-(dir>0?37:30),y-4,dir<0);
  }
  function fireworks(f,key,age) {
    const c=f.ctx;
    const colors=["#ffab5d","#5af7e7","#ff788d","#a5afff","#ffe583"];
    const n=min(8,floor(age/.87));
    for(let k=max(0,n-3);k<=n;k++) {
      const t=age-.87*k;
      if(t>=3) continue;
      const h=hash(key+k), col=colors[h%colors.length];
      const x=round(37+random(h)*(f.w-74)), y=round(27+random(1+h)*f.foot*.28);
      if(t<.82) {
        const rise=f.foot-32+(y-f.foot+32)*unit(t/.82);
        for(let i=0;i<10;i++) {
          c.fillStyle=i?col:"#fffde0";
          c.globalAlpha=unit(10*t)*(1-i*.1);
          c.fillRect(x+round(i*.5),round(rise+i),1,1);
        }
        continue;
      }
      const a=t-.82,r=(28+h%17)*(1-Math.exp(-1.6*a));
      c.globalAlpha=unit(1-2*a);
      halo(c,x,y,23,col);
      c.globalAlpha=unit(1-4*a);
      c.fillStyle="#fffae8";
      c.fillRect(x-2,y-2,5,5);
      for(let i=0;i<32;i++) {
        const angle=i*tau/32+h%29;
        const length=r*(i%2?.63:1);
        const light=unit(1.7-a*.9)*(.78+.22*sin(i+a*19));
        for(let z=0;z<3;z++) {
          const d=length-z*min(1.7,length*.12);
          c.fillStyle=(z===0 && a<.53)?"#fffedb":col;
          c.globalAlpha=light*(1-.35*z);
          c.fillRect(round(x+d*cos(angle)+f.wind*.03*a),round(y+d*sin(angle)+a*a*8),1,1);
        }
      }
    }
    c.globalAlpha=1;
  }

  function duration(name,w) {
    switch(name) {
      case "taxi": return (w+69)/59;
      case "bus": return (w+83)/43;
      case "bike": return (w+66)/33;
      case "balloon": return (w+42)/21;
      case "flock": return (w+123)/50;
      case "bird0": case "bird1": case "bird2":
      case "lamp0": case "lamp1": case "lamp2": return (w+214)/79+8.2;
      case "perch0": case "perch1": case "perch2": return 68.8;
      case "ufo": return 7+w/145;
      case "dinosaur": return 8;
      case "star": return 1.6;
      case "meteors": return 6;
      case "fireworks": return 10;
      case "flight": return 14;
      case "intro": return max(duration("bus",w),duration("flock",w));
      default: return 0;
    }
  }
  let balloonRoute;
  function drawTicket(f,name,age,key=0) {
    if(name==="flight"){aircraft(f);return}
    const span=f.preview && name.startsWith("perch")?8:duration(name,f.w);
    if(!(age>=0 && age<span))return;
    const u=unit(age/span);
    const dir=key&64?1:-1;
    const ticket={name,key,dir,duration:span};
    const c=f.ctx;
    c.save();
    c.imageSmoothingEnabled=false;
    switch(name) {
      case "intro": {
        const bus=duration("bus",f.w), birds=duration("flock",f.w);
        if(age<bus)vehicle(f,"bus",age/bus,1);
        if(age<birds)flock(f,age/birds,-1,age);
        break;
      }
      case "taxi": case "bus": case "bike": vehicle(f,name,u,dir); break;
      case "bird0": case "bird1": case "bird2":
      case "lamp0": case "lamp1": case "lamp2": bird(f,ticket,age); break;
      case "perch0": case "perch1": case "perch2": perch(f,ticket,age); break;
      case "flock": flock(f,u,dir,age); break;
      case "balloon":
        // Select the direction at lift-off. Wind changes cannot reverse the route.
        if(!balloonRoute || key!==balloonRoute.key || age<balloonRoute.age)
          balloonRoute={key,dir:abs(f.wind)>2?Math.sign(f.wind):dir};
        balloonRoute.age=age;
        balloon(f,u,balloonRoute.dir,age);
        break;
      case "star": case "meteors": meteor(f,key,age,dir,name==="star"?1:9); break;
      case "ufo": saucer(f,ticket,u,age); break;
      case "dinosaur": dinosaur(f,ticket,age); break;
      case "fireworks": fireworks(f,key,age); break;
    }
    c.restore();
  }
  window.WCEvents={drawTicket,duration,cityName,cityWidth};
})();
