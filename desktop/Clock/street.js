// Foreground. The doors follow actual paths, including a delayed return after a drop.
(() => {
  'use strict';
  const {min,max,round,floor,sin,abs}=Math;
  const unit=x=>min(1,max(0,x));
  const rect=(c,x,y,w,h,ink)=>{c.fillStyle=ink;c.fillRect(x,y,w,h)};
  const asphalt='#0b1528';
  function curb(f){
    const c=f.ctx,y=f.foot+1;
    const second=f.date.getSeconds(),ms=f.date.getMilliseconds();
    rect(c,0,y,f.w,f.h-y,asphalt);
    rect(c,0,y+3,f.w,1,'#243752');
    for(let i=0;i<60;i++){
      const left=floor(i*f.w/60),size=floor((i+1)*f.w/60)-left;
      const marker=i%5===0,elapsed=f.seconds&&i<second,tip=f.seconds&&i===second;
      const top=tip?'#fff5b4':elapsed?(marker?'#88faff':'#1ecbde'):marker?'#6887aa':'#365370';
      rect(c,left,y,size,1,top);rect(c,left,y+1,size-1,1,tip?'#ff9637':elapsed?'#186d86':'#172a43');
      if(marker)rect(c,left,y+2,1,1,top);
      if(tip){c.globalAlpha=.4+.2*sin(ms*.00628);rect(c,left,y-1,size-1,1,'#ffb958');c.globalAlpha=1}
    }
    for(let x=6;x<f.w;x+=24)rect(c,x,y+7,9,1,'#2b3d58');
    if(f.rain>.01){
      for(let x=3;x<f.w;x+=7){
        const a=sin(x*1.51+f.t*2.7);
        c.globalAlpha=f.rain*(.09+.05*a);
        rect(c,x,y+4,3+round(a*2),3,x%3?'#7fcbd9':'#ffb068');
      }
      c.globalAlpha=1
    }
  }
  function depot(f,x,open){
    const c=f.ctx,west=x<f.cx,night=f.day<.32;
    const roof=west?'#468994':'#bb654c',trim=west?'#7ee3db':'#ffb068';
    const steel=night?'#263351':'#4c5870',dark='#10172e';
    c.save();c.translate(x,f.foot);
    const box=(a,b,w,h,k)=>rect(c,a,b,w,h,k);
    box(-20,-20,41,21,dark);box(-19,-20,39,20,steel);
    for(let i=-19;i<=19;i+=3)box(i,-19,1,18,'#1d273b');
    box(-17,-24,8,5,dark);box(-16,-25,6,1,'#8293ac');
    for(let j=0;j<7;j++){
      const w=21-j*2;
      box(-w,-20-j,2*w+1,1,j===0?dark:roof);
      box(-w,-21-j,2,1,trim);box(w-1,-21-j,2,1,trim)
    }
    box(-7,-27,15,1,trim);box(-9,-25,19,5,dark);
    for(let i=-8;i<8;i+=4){box(i,-24,3,3,trim);box(i,-22,3,1,roof)}
    box(-14,-18,29,19,'#101528');box(-13,-16,27,17,'#171c31');
    for(let j=0;j<3;j++){
      box(-11,-15+j*6,23,1,'#494159');
      for(let k=0;k<4;k++){
        box(-10+6*k,-18+j*6,4,3,'#765344');box(-9+6*k,-18+j*6,1,2,'#b67e50')
      }
    }
    for(let j=0;j<2;j++){
      const sx=j?15:-17;
      box(sx,-18,3,19,dark);
      for(let d=-17;d<-2;d+=5)for(let k=0;k<3;k++)box(sx+k,d+2-k,1,2,'#efaa43')
    }
    const n=round(18*(1-open));
    if(n){
      box(-13,-17,27,n,night?'#38476a':'#5c6e86');
      for(let i=0;i<n;i+=3){
        box(-13,-17+i,27,1,'#1b2c47');
        if(i+1<n)box(-13,-16+i,27,1,steel)
      }
      box(-13,-18+n,27,1,trim);
      if(n>11){box(-4,-13,9,6,dark);box(-2,-11,5,2,trim);box(-1,-12,3,4,trim)}
    }
    box(-14,-20,29,2,dark);box(-10,-19,21,1,'#ffe7a7');
    box(-21,-1,6,2,dark);box(16,-1,6,2,dark);
    for(const pole of [-16,16])box(pole,-19,2,2,open>.1?'#83ffbd':'#f64444');
    c.globalAlpha=.13+.33*open;
    box(-9,-18,19,1,'#ffd18d');
    if(open>.01)box(-13,0,27,1,'#ffcb71');
    c.restore()
  }
  // Workshops are authored on a 4x grid. The opening is exactly the same
  // 27 by 18 world pixels as the original, down to the shared curb line.
  const plates=new Map();
  function dice(seed){
    let v=seed|0;
    return n=>{v=(Math.imul(v,1664525)+1013904223)|0;return ((v>>>10)%n)}
  }
  function layer(w,h){
    const c=document.createElement('canvas');
    c.width=w;c.height=h;
    return c.getContext('2d')
  }
  function mix(a,b,t){
    let n=0;
    for(const k of [16,8,0])n|=round((a>>k&255)*(1-t)+(b>>k&255)*t)<<k;
    return '#'+n.toString(16).padStart(6,'0')
  }
  const glyphs={
    C:[14,17,16,16,16,17,14],L:[16,16,16,16,16,16,31],O:[14,17,17,17,17,17,14],
    K:[17,18,20,24,20,18,17],W:[17,17,17,21,21,21,10],R:[30,17,17,30,20,18,17],
    S:[15,16,16,14,1,1,30],0:[14,17,19,21,25,17,14],1:[4,12,4,4,4,4,14],
    2:[14,17,1,2,4,8,31]
  };
  function lettering(c,word,x,y,col){
    for(const ch of word){
      glyphs[ch].forEach((bits,j)=>{
        for(let i=0;i<5;i++)if(bits&(16>>i))rect(c,x+2*i,y+2*j,2,2,col)
      });
      x+=12
    }
  }
  function glow(c,x,y,r,color){
    const g=c.createRadialGradient(x,y,0,x,y,r);
    g.addColorStop(0,color);g.addColorStop(1,color.slice(0,7)+'00');
    rect(c,x-r,y-r,2*r,2*r,g)
  }
  function workshop(west,day,dusk,seed){
    const rand=dice(seed+(west?71:944)),base=layer(172,136),gate=layer(108,72);
    const box=(x,y,w,h,k)=>rect(base,x,y,w,h,k);
    const ink='#101327',mid='#273149',gold='#ec9951',cream='#ffe2a1';
    const pal=(a,b)=>mix(a,b,day);
    const roof=west?pal(0x175165,0x33797d):pal(0x763847,0xa44c43);
    const edge=west?pal(0x33868c,0x7fbaa1):pal(0xb05951,0xef8753);
    const neon=west?'#59f2e6':'#ff9648',tube=west?'#d0fff2':'#ffefb0';
    const rust=pal(0x6d3440,0xa34e3c),mortar=pal(0x271c36,0x63373c);
    const steel=pal(0x3a465e,0x656175);
    // Stagger the bonds and leave an occasional chipped edge.
    box(4,44,164,92,ink);box(6,47,160,87,mortar);
    const bricks=[rust,pal(0x743541,0xab553e),pal(0x492b41,0x954535),pal(0x50293b,0x874238)];
    for(let j=0;j<14;j++)for(let i=0;i<15;i++){
      const left=6+i*12-(j%2)*6, x=max(6,left), y=49+j*6, w=min(166,left+11)-x;
      if(w<=0)continue;
      box(x,y,w,5,bricks[rand(4)]);box(x,y,w,1,'#ffb37c44');
      if(w>3&&rand(2))box(x+rand(w-2),y+rand(4),2,1,'#24133344')
    }
    for(const x of [6,142]){
      box(x,50,24,48,'#190f3044');box(x,126,24,10,ink);
      box(x,126,24,2,steel);box(x,132,22,2,mid)
    }
    // Stove chimney, ventilator and rain cap.
    const vent=west?19:135;
    box(vent+3,4,12,30,ink);box(vent+5,5,7,28,steel);
    box(vent+5,6,2,25,'#d7ad8a');box(vent+10,8,4,19,mid);
    for(let j=6;j<28;j+=7)box(vent+2,j,14,2,mid);
    box(vent,3,18,3,ink);box(vent+1,2,16,2,steel);
    box(vent+4,0,10,2,ink);box(vent+7,0,6,1,edge);
    // Curved tiled eaves. Long ridgelines sit on top of individual ribs.
    for(let j=0;j<7;j++){
      const a=24-j*4,y=16+j*4;
      for(let x=a;x<172-a;x++){
        const d=abs(x-85.5),bend=floor(max(0,d-55)**2*(j+1)/880);
        const row=y-bend;
        box(x,row,1,7,ink);box(x,row,1,4,roof);
        box(x,row,1,1,edge);
        if((x+3*j)%8<2)box(x,row+1,1,3,'#1513266a');
        if((x+3*j)%8===2)box(x,row+1,1,3,'#f9d49645');
        if(j===6){
          box(x,row+3,1,1,edge);
          if(x%6<3)box(x,row+5,1,1,roof)
        }
      }
    }
    box(21,13,130,4,ink);box(22,12,128,2,edge);
    for(let i=25;i<151;i+=6)box(i,14,3,2,roof);
    // Framed, hand-lettered double neon tubes.
    box(45,17,82,33,ink);box(47,18,78,28,roof);box(49,20,74,24,ink);
    box(51,21,70,21,'#19223b');
    box(49,21,74,1,neon);box(49,42,74,1,neon);
    const word=west?'CLOCK':'WORKS';
    for(let x=57;x<118;x+=12)glow(base,x+5,32,14,neon+'42');
    lettering(base,word,58,26,roof);lettering(base,word,57,25,neon);
    for(const x of [47,123])for(const y of [19,44])box(x,y,2,2,cream);
    box(4,47,164,4,ink);box(9,49,154,2,rust);
    for(let x=14;x<=163;x+=16){box(x,48,4,5,ink);box(x,48,2,3,edge)}
    // Workshop recess and shaded floor.
    box(26,56,120,80,ink);box(32,64,108,72,'#151429');
    box(35,67,102,61,'#302436');box(37,71,98,36,'#483042');
    box(35,126,102,10,'#6d4543');
    for(let i=37;i<136;i+=7)box(i,72,1,54,'#221a2b');
    for(let j=0;j<38;j++)box(39+rand(85),127+rand(9),rand(7)+1,1,'#251a3055');
    // Pegboard with a two-ended spanner, hammer, pliers and supply bins.
    box(63,77,46,26,'#211d31');
    for(let y=79;y<101;y+=4)for(let x=65;x<107;x+=4)box(x,y,1,1,'#70505a');
    for(const x of [68,83,98]){
      box(x,82,2,16,x===83?gold:'#9ba1a7');
      if(x===83){box(78,81,12,5,'#c7c5ad');box(89,80,2,7,steel)}
      else{
        box(x-2,82,6,2,'#b9bfba');box(x-2,79,2,3,'#b9bfba');box(x+2,79,2,3,'#b9bfba');
        box(x-2,96,6,2,gold);box(x-2,98,2,2,gold);box(x+2,98,2,2,gold)
      }
    }
    box(58,103,54,4,ink);box(59,103,52,2,'#e69857');
    for(let j=0;j<3;j++){
      box(61,107+6*j,49,6,'#562635');box(62,107+6*j,47,4,'#ac4341');
      box(80,108+6*j,10,2,cream);
      for(const x of [38,111]){
        const y=86+j*13;
        box(x-1,y,23,3,ink);box(x,y,21,1,'#97816c');
        for(let k=0;k<2;k++){
          const sx=x+11*k,h=6+rand(5);
          box(sx,y-h,10,h,rand(3)?'#9c5e3b':'#66506a');
          box(sx,y-h,10,1,'#eca85f');box(sx+4,y-h,2,h,'#f9cc8166')
        }
      }
    }
    // Ceiling rails and pulley.
    box(37,68,98,4,mid);box(40,70,90,1,steel);
    box(72,73,28,3,cream);glow(base,85,76,37,'#ffb24765');
    box(32,129,108,7,'#1615305e');box(32,135,108,1,'#ffbf6c');
    // Shutter pins, side guards and the two red lanterns under the eaves.
    for(const x of [22,141]){
      box(x,56,9,80,ink);box(x+1,60,6,64,mid);box(x+1,61,1,61,steel);
      for(let y=65;y<120;y+=8)box(x+3,y,2,2,'#95a0ad');
      for(let y=100;y<=122;y++)for(let k=0;k<6;k++)
        box(x+k+1,y,1,1,((y+k)%10<4)?'#f2a94c':ink);
      box(x-2,123,12,13,ink);box(x,124,9,2,steel)
    }
    for(const x of [12,159]){
      box(x,49,1,10,ink);box(x-3,55,7,2,ink);
      box(x-4,57,9,17,'#941e45');box(x-6,60,13,11,'#dd423e');
      box(x-4,59,9,13,'#ff8141');box(x-2,59,4,13,'#ffcc63');
      for(let y=58;y<72;y+=4)box(x-5,y,11,1,'#a022395e');
      box(x-3,74,7,2,ink);box(x,76,1,5,gold);
      glow(base,x,65,16,'#ff7b504b');
      box(x-4,91,9,14,ink);box(x-3,92,7,11,steel);box(x-2,93,5,5,mid)
    }
    box(28,52,116,11,ink);box(31,53,110,4,steel);
    box(46,57,80,4,'#7c5235');box(47,58,78,2,cream);
    for(const x of [48,82,118])box(x,58,4,2,mortar);
    // Scratched rolling metal shutter, finished once, clipped from below at runtime.
    const g=(a,b,w,h,k)=>rect(gate,a,b,w,h,k);
    g(0,0,108,72,ink);
    for(let y=0;y<72;y+=6){
      g(1,y+1,106,5,pal(0x344461,0x6a7281));g(1,y+1,106,1,pal(0x5b6d84,0x9ea5a4));
      g(1,y+5,106,1,pal(0x25314b,0x485266));
      for(let j=0;j<11;j++)g(rand(99),y+rand(4)+1,rand(8)+1,1,rand(2)?'#e0e9fa21':'#0c10243a')
    }
    for(let i=0;i<13;i++)for(const x of [i,107-i])
      g(x,0,1,72,'#0b1236'+(80-5*i).toString(16).padStart(2,'0'));
    g(32,21,44,25,ink);g(33,22,42,23,roof);g(35,24,38,19,mid);
    lettering(gate,west?'01':'02',43,26,tube);
    for(const x of [36,70])for(const y of [26,39])g(x,y,2,2,edge);
    g(0,68,108,4,ink);g(1,69,106,2,neon);
    g(46,63,16,4,ink);g(48,64,12,1,steel);
    for(let i=0;i<6;i++)g(0,i,108,1,'#040f2924');
    if(dusk>.05){g(0,0,108,72,'#f66b3614');box(31,48,108,89,'#ff93420d')}
    return {base:base.canvas,gate:gate.canvas,neon,vent};
  }
  function detailedDepot(f,x,open){
    const c=f.ctx,d=f.detail,west=x<f.cx,day=round(f.day*24),dusk=f.dusk>.05;
    const tag=[f.seed,day,dusk].join('/'),before=plates.get(west);
    if(before?.tag!==tag)plates.set(west,{tag,...workshop(west,day/24,dusk,f.seed)});
    const {base,gate,neon,vent}=plates.get(west);
    c.save();c.imageSmoothingEnabled=false;
    c.translate(x-21,f.foot-33);c.scale(1/d,1/d);
    const p=z=>round(z*d/4);
    const box=(a,b,w,h,k)=>rect(c,p(a),p(b),max(1,p(a+w)-p(a)),max(1,p(b+h)-p(b)),k);
    const t=f.t+(west?0:1.75);
    // Warm steam drifts downwind and dissipates above the brick chimney.
    for(let i=0;i<5;i++){
      const u=(t*.33+i*.2)%1,k=2+floor(4*u);
      const xx=vent+9+max(-24,min(24,f.wind*.58))*u+sin(i+5*u)*2;
      c.globalAlpha=(1-u)*.29;
      box(xx-k,-u*36,2*k,k+1,'#e1dce4');box(xx,-u*36-2,k+2,k,'#e1dce4')
    }
    c.globalAlpha=1;
    c.drawImage(base,0,0,p(172),p(136));
    // Exposed roller ends turn in lockstep with the moving shutter.
    for(const a of [36,135]){
      box(a-3,54,7,7,'#17192a');box(a-2,55,5,5,'#677389');
      const phase=3.141593*4*open*(west?-1:1);
      for(let i=-1;i<=1;i++)
        box(a+round(2*i*Math.cos(phase)),57+round(2*i*sin(phase)),2,2,'#222235')
    }
    if(open>.01){
      const offset=round(80*open);
      for(const x of [36,133]){
        for(let i=0;i<10;i++){
          const y=65+(8*i+offset)%64;
          box(x,y,2,4,'#af7954');box(x,y,1,1,'#f1c99b')
        }
      }
      glow(c,p(86),p(86),p(40),'#ffb44535')
    }
    const height=round(18*d*(1-open));
    if(height){
      c.save();c.beginPath();c.rect(8*d,16*d,27*d,height);c.clip();
      c.drawImage(gate,8*d,height-2*d,27*d,18*d);c.restore();
      box(32,64,108,3,'#16112c85')
    }
    for(const a of [12,159]){
      const lamp=open<.05?'#fb5153':open>.94?'#6cffa0':t%0.22<.11?'#ffbf34':'#ca6926';
      box(a-1,94,4,3,lamp);
      glow(c,p(a),p(96),p(7),lamp+'59');
      box(a-1,100,4,1,'#87d2dc');
      if(f.rain>.01){
        c.globalAlpha=f.rain*.7;
        const drop=((t*.93+a*.123)%1)**2;
        box(a===12?2:168,42+drop*89,1,3,'#88daf5');
        if(drop>.8)box(a-12,133,5,1,'#b4e8ff');
        c.globalAlpha=1
      }
    }
    if(f.snow>.01){
      c.globalAlpha=f.snow*.95;
      box(22,11,128,3,'#d7e5ef');
      for(const x of [25,31,104,121,139])box(x,9,7,3,'#fcf9f2');
      for(const x of [0,145]){
        box(x,134,27,2,'#b4d7ec');box(x+7,131,12,4,'#e1eff5')
      }
      c.globalAlpha=1
    }
    const lamp=(1-f.day*.76)*(.85+.12*sin(2*t));
    c.globalAlpha=lamp;glow(c,p(86),p(34),p(36),neon+'38');
    for(let i=0;i<5;i++)glow(c,p(54+i*16),p(58),p(19),'#ffae5355');
    c.restore()
  }

  let paving;
  function asphaltLayer(w,h,d,day,seed){
    const c=layer(w,h),rand=dice(seed^0xf1ad);
    const box=(a,b,x,y,k)=>rect(c,a,b,x,y,k);
    const dark=mix(0x0d152b,0x444153,day),line=mix(0x394d65,0x877677,day);
    box(0,0,w,h,dark);
    box(0,0,w,3*d,'#15223b');box(0,3*d,w,1,line);
    box(0,3*d+1,w,d,'#070e214f');
    // Stone joints, worn lane dividers and cast iron drainage grates.
    for(let i=0;i<60;i++){
      const x=floor(i*w/60),size=floor((i+1)*w/60)-x;
      box(x,d,size-1,2*d,line);box(x,d*2+1,size-1,d-1,'#0c112650');
      box(x+1,d+1,1,2*d-2,'#d5dae44b');box(x+size-2,d,1,2*d,'#11152f8a')
    }
    for(let x=6*d;x<w;x+=24*d){
      box(x,7*d,9*d,d,line);box(x,7*d,8*d,1,'#eee6cc60');
      for(let j=0;j<4;j++)box(x+rand(8*d),7*d+rand(d),rand(4)+1,1,dark)
    }
    for(let x=(seed%24)*d;x<w;x+=71*d){
      box(x,4*d,9*d,2*d,line);box(x+1,4*d+1,9*d-2,2*d-1,'#10182b');
      for(let j=2;j<9*d-1;j+=3)box(x+j,4*d+1,1,2*d-2,line)
    }
    for(let i=0;i<w*h/54;i++){
      const x=rand(w),y=rand(h);
      box(x,y,rand(d+1)+1,1,rand(2)?'#b8d0d41b':'#01081c28')
    }
    return c.canvas
  }
  function detailedCurb(f){
    const c=f.ctx,d=f.detail,w=f.w*d,y=(f.foot+1)*d,h=f.h*d-y;
    const second=f.date.getSeconds(),ms=f.date.getMilliseconds();
    const day=round(f.day*16),tag=[d,w,h,day,f.seed].join('/');
    if(paving?.tag!==tag)paving={tag,img:asphaltLayer(w,h,d,day/16,f.seed)};
    c.save();c.scale(1/d,1/d);c.translate(0,y);
    const box=(a,b,x,y,k)=>rect(c,round(a),round(b),round(x),round(y),k);
    c.drawImage(paving.img,0,0);
    for(let i=0;i<60;i++){
      const left=floor(i*w/60),width=floor((i+1)*w/60)-left;
      const marker=i%5===0,elapsed=f.seconds&&i<second,tip=f.seconds&&i===second;
      const tone=tip?'#fff5b4':elapsed?(marker?'#88faff':'#1ecbde'):marker?'#6887aa':'#365370';
      box(left,0,width-1,d,tone);
      box(left,0,width-1,1,(tip||elapsed)?'#dbfff9':'#bbdcf45c');
      if(marker)box(left+d,d,d,d*2,tone);
      if(elapsed||tip){
        box(left,d,width-2,d,tip?'#ff983e':'#116781');
        c.globalAlpha=tip?.48:.12;
        box(left,d*2,width-2,d,tone);
        if(tip)glow(c,left+width/2,d,width,'#ffb045af');
        c.globalAlpha=1
      }
      if(tip)box(left+ms*width/1000,-1,1,d+2,'#fffbdd')
    }
    // Ripples stretch the reflected lamp colours along the asphalt.
    const wet=unit(f.rain||0);
    function reflection(x,wid,col,alpha){
      for(let j=3*d+1;j<h;j+=2){
        const ripple=sin(x*1.7+j*2.41+f.t*2.7),v=(j-3*d)/(h-3*d);
        const mid=x+wet*d*ripple,half=max(1,wid*(.44+wet*.21*ripple)*(1-v*.4));
        c.globalAlpha=alpha*(1-v)*(.78+.18*ripple);
        box(mid-half,j,2*half,2,col);
        c.globalAlpha*=.61;
        box(mid-1.6*half,j,3.2*half,1,col)
      }
    }
    for(const post of window.WCCity?.lamps||[]){
      if(f.gates.some(g=>abs(post.x-g)<23))continue;
      reflection(post.x*d,5*d,'#ffaf55',(1-.63*f.day)*(.12+.57*wet))
    }
    for(const gate of f.gates){
      reflection(gate*d,15*d,gate<f.cx?'#55fded':'#ff9647',.09+.36*wet);
      if(wet>.01)for(const dir of [-1,1])
        reflection((gate+dir*18)*d,3*d,'#ff8434',wet*.37)
    }
    if(wet>.01){
      for(let x=0;x<w;x+=d*5){
        const t=(f.t*.98+x*.29)%1;
        const r=max(1,round(t*d*2));
        c.globalAlpha=wet*(1-t)*.36;
        const row=3*d+1+floor((h-3*d-1)*abs(sin(x*13.71)));
        box(x-r,row,2*r,1,'#99dafa');box(x+r,row-1,1,1,'#d8fbff')
      }
    }
    if(f.snow>.01){
      c.globalAlpha=f.snow*.76;
      for(let x=0;x<w;x+=3)box(x,3*d,3,1+floor(d*abs(sin(x*.07))),'#bedced');
      for(let x=0;x<w;x+=12*d)for(let k=0;k<2;k++)
        box(x+k*5*d,5*d+2*d*k,2*d,d,'#b5cbe35a')
    }
    c.restore()
  }
  // Music mode follows OS playback metadata only. Never uses audio or a microphone.
  let walkers=[],oldKey='',last=-1;
  function show(f,levels){
    const key=[...f.gates,f.cx,f.foot].join('/');
    if(key!==oldKey){
      oldKey=key;
      walkers=[-36,-12,12,36].map((offset,i)=>{
        const gate=f.gates.length===1||i<2?0:1;
        return {slot:f.cx+offset,i,gate,from:f.gates[gate],d:0}
      })
    }
    const dt=last<0?0:min(.15,max(0,f.t-last));last=f.t;
    let active=0;
    for(const a of walkers){
      const dist=abs(a.slot-a.from);
      const prev=a.d;
      a.d=min(dist,max(0,a.d+(f.music?1:-1)*dt*25));
      a.dir=(a.from>a.slot?-1:1)*(a.d<prev?-1:1);
      const inGate=unit(a.d/7);
      if(a.d>0){
        levels[a.gate]=max(levels[a.gate],min(1,(a.d+2)/6)*unit((25-a.d)/7));
        active=max(active,inGate)
      }
    }
    if(!active)return;
    const beat=f.t*1.666667;
    const c=f.ctx;c.save();
    for(let j=0;j<4;j++){
      const x=f.cx+[-70,-40,40,70][j],a=beat*1.1+j;
      const high=f.foot-74+round(10*sin(a)),tx=x+round(36*sin(a*.63));
      const hue=['#dd5cfc','#2cf6f5','#ffbd5b','#68f581'][j];
      const g=c.createLinearGradient(0,high,0,f.foot);g.addColorStop(0,hue+'00');g.addColorStop(1,hue);
      c.fillStyle=g;c.globalAlpha=active*(.23+.14*sin(beat*6.28+j));c.beginPath();
      c.moveTo(x,f.foot);c.lineTo(tx-14,high);c.lineTo(tx+14,high);c.fill();
    }
    c.restore()
  }
  function dance(f){
    const c=f.ctx;
    for(const a of walkers){
      if(a.d<=0)continue;
      c.save();c.globalAlpha=unit(a.d/5);
      const d=Math.sign(a.slot-a.from);
      if(a.d<abs(a.slot-a.from)){
        window.WCCrew.person(c,a.from+round(a.d)*d,f.foot,a.dir,a.i,round(a.d*.72)%12)
      }else{
        const phase=f.t*1.666667+a.i*.093,beat=sin(phase*Math.PI*2);
        const dir=a.i<=1?1:-1;
        const jump=round((floor(phase)%8===7?4:1)*max(0,beat));
        window.WCCrew.person(c,a.slot+round(beat),f.foot-jump,dir,a.i,24+(floor(phase*3)%4),round(beat),beat>0?172:106)
      }
      c.restore()
    }
  }
  window.WCStreet={draw(f){
    const detailed=f.detail>1;
    if(detailed)detailedCurb(f);else curb(f);
    const levels=window.WCCrew.doors(f);
    show(f,levels);
    f.gates.forEach((x,i)=>(detailed?detailedDepot:depot)(f,x,levels[i]));
    dance(f)
  }};
})();
