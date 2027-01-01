// River District crew. One art pixel is a quarter of a clock cell.
// A joint is expressed relative to the centre of the helmet and to the soles.
// The grip point always stays in world space, including during a hand-off.
(() => {
  'use strict';
  const {min,max,round,floor,abs,sqrt,sin,cos,PI}=Math;
  const dark='#211d35',edge='#332338',steel='#6986a2',ochre='#d4843b',cream='#fff0bb';
  const hardhats=[
    ['#812e27','#c85a1a','#f89219','#ffca33','#ffed74','#fff7cd'],
    ['#13325a','#10677c','#0da999','#20debc','#72f7d3','#e6fff0'],
    ['#482256','#723589','#a654ce','#c37cfe','#eca8ff','#fff1ff'],
    ['#732342','#ac2435','#ed393d','#ff6056','#ff9b72','#ffe8cb'],
    ['#37344c','#777c98','#b4c7cf','#e0e5e3','#fff8ea','#ffffff']
  ];
  const skins=[
    ['#8e483d','#c46b50','#f69e68','#ffce91','#ffe6bd'],
    ['#753845','#a65343','#db845b','#ffb883','#ffdda4'],
    ['#9d4343','#de7454','#ff9b70','#ffce98','#ffe9c9'],
    ['#652e36','#9f4943','#c96744','#eb975f','#ffbe82'],
    ['#8c4244','#bd674c','#efa06a','#ffca85','#ffe6aa']
  ];
  const hair=[['#512d37','#754034'],['#332538','#583246'],['#792e36','#bc4336'],
              ['#30202d','#473045'],['#727186','#b6bac1']];
  const cache=new Map();
  // Rounded pads joined by integer strokes. No antialiasing at diagonal edges.
  function pen(c){
    function r(x,y,w,h,ink){
      c.fillStyle=ink;c.fillRect(round(x),round(y),w,h)
    }
    function oval(x,y,w,h,ink){
      for(let j=-h;j<=h;j++){
        const side=floor((w+.32)*sqrt(1-j*j/((h+.26)**2)));
        r(x-side,y+j,2*side+1,1,ink)
      }
    }
    function line(x,y,x1,y1,a,ink){
      const n=max(1,abs(x-x1),abs(y-y1));
      c.fillStyle=ink;
      for(let j=0;j<=n;j++){
        const p=round(x+(x1-x)*j/n),q=round(y+(y1-y)*j/n);
        if(!a)c.fillRect(p,q,1,1);
        else{
          c.fillRect(p-a+1,q-a,2*a-1,2*a+1);
          c.fillRect(p-a,q-a+1,2*a+1,2*a-1)
        }
      }
    }
    return {r,oval,line}
  }
  //  Side-view hard hat with an embossed ridge, adjustable rear band and rivets.
  function helmet(b,k,back){
    const {r,line}=b,h=hardhats[k];
    const sides=[[-4,4],[-7,6],[-8,8],[-9,9],[-10,9],[-11,10],[-11,10],[-11,11],[-12,11],[-12,12]];
    for(let i=0;i<10;i++){
      const [a,z]=sides[i];
      r(a,i,z-a+1,1,dark);
      if(!i)continue;
      r(a+1,i,z-a-1,1,h[i<3?4:i<7?3:2]);
      r(a+1,i,i<3?2:4,1,h[i<4?2:1]);
      r(z-1,i,1,1,h[1]);
      if(i>=3&&i<=6)r(z-4,i,3,1,h[4])
    }
    line(-5,3,-7,6,0,h[3]);r(-5,2,4,1,h[5]);r(-6,3,3,1,h[4]);
    r(-2,1,4,1,h[5]);r(1,2,2,5,h[2]);r(0,2,1,4,h[4]);
    r(-10,6,6,2,h[0]);r(-9,6,4,1,h[4]);r(-8,8,2,1,h[2]);
    r(-12,9,25,3,dark);r(-11,9,23,1,h[3]);r(-10,10,20,1,h[1]);
    if(back){
      r(-5,9,10,3,h[0]);r(-4,9,8,2,h[2]);r(-3,9,4,1,h[5]);
      r(-9,8,4,2,h[4]);r(5,8,4,2,h[4]);r(-7,12,13,1,dark)
    }else{
      r(1,9,14,2,dark);r(0,8,13,1,h[1]);r(1,9,13,1,h[4]);r(7,9,5,1,h[5]);
      r(4,4,5,4,h[1]);r(5,3,3,1,h[2]);r(5,4,3,3,h[5]);r(6,5,1,1,h[0]);
      r(-9,10,3,1,h[3])
    }
  }
  function head(b,k,blink,back){
    const {r,oval,line}=b,[s0,s1,s2,s3,s4]=skins[k],[h0,h1]=hair[k];
    r(-4,17,9,7,dark);r(-3,17,6,6,s1);r(-2,20,5,2,s2);
    r(-9,9,18,8,dark);r(-8,16,16,3,dark);r(-6,18,13,2,dark);
    r(-8,10,14,7,h0);r(-7,16,14,2,h0);r(-8,13,5,2,h1);
    if(k===2){
      oval(-10,16,3,4,dark);oval(-11,19,3,3,dark);oval(-13,21,2,1,dark);
      oval(-10,17,2,3,h1);r(-13,20,4,2,h0);r(-11,14,3,2,'#fcc441')
    }
    if(back){
      r(-9,14,2,3,s1);r(7,14,2,3,s2);r(1,13,5,3,h1);
      r(-5,18,11,2,h0);r(-2,19,6,2,dark);r(-6,13,2,3,h1);
      r(-7,12,14,2,dark);r(-4,12,8,1,steel);r(-2,12,4,2,'#d7e5d8')
    }else{
      r(-3,10,12,10,dark);r(0,19,8,2,dark);
      r(-3,11,11,7,s2);r(-2,17,10,2,s2);r(0,19,7,1,s1);
      r(-1,13,9,4,s3);r(3,17,5,2,s3);
      r(7,14,4,3,dark);r(7,14,3,2,s3);r(8,15,2,1,s4);r(7,16,2,1,s1);
      r(-5,11,4,3,h0);r(-5,13,2,4,dark);
      r(-6,14,3,3,s1);r(-6,14,3,1,s3);r(-5,15,1,1,s0);
      r(-2,12,1,3,h0);r(3,12,4,1,h0);
      if(!blink){
        r(3,13,4,3,s4);r(5,13,2,3,dark);r(4,13,1,1,dark);r(5,13,1,1,'#fffae5')
      }else r(3,15,4,1,dark);
      r(0,15,2,1,'#f77d59');r(1,16,3,1,s2);
      r(6,18,2,1,s0);r(5,17,1,1,s0);r(2,19,3,1,s3);
      if(k===0){r(-2,17,2,2,h0);r(-1,19,3,1,h1);r(1,20,5,1,h0)}
      if(k===1||k===4){
        r(2,12,7,1,dark);r(1,13,1,3,dark);r(2,16,6,1,dark);r(8,13,1,3,dark);
        r(-3,13,5,1,dark);r(2,13,2,1,'#edffff');r(7,15,1,1,'#97dce3')
      }
      if(k===3||k===4){
        r(-2,15,2,4,h0);r(0,17,2,3,h0);r(1,19,7,2,h0);r(3,20,3,1,h1);
        r(4,17,5,1,h0);r(5,18,2,1,s4)
      }
    }
    helmet(b,k,back)
  }
  // Foot is at the sole. The foot planted on the pavement goes backwards
  // exactly as far in local coordinates as the walker advances in world space.
  function leg(b,hip,ankle,knee,far,climb,roll){
    const {r,line}=b,[x,y]=ankle,[kx,ky]=knee;
    const low=far?'#1f3252':'#234276',mid=far?'#275283':'#306bac',hi=far?'#3473a0':'#549bd0';
    const thigh=(width,col)=>line(hip[0],hip[1],kx,ky,width,col);
    const calf=(width,col)=>line(kx,ky,x,y-4,width,col);
    thigh(4,dark);calf(3,dark);thigh(3,low);calf(2,low);
    line(hip[0]+1,hip[1]-1,kx+1,ky-1,2,mid);
    line(kx+1,ky,x+1,y-4,1,mid);r(kx,ky-3,3,1,hi);
    r(kx-2,ky-1,6,3,low);r(kx-1,ky-1,4,2,mid);r(kx,ky,2,1,hi);
    r(x-3,y-6,7,2,dark);r(x-2,y-6,5,1,hi);
    const boot=far?'#55313a':'#834633',toe=far?'#8f5342':'#cb7841';
    if(climb){
      r(x-4,y-5,8,5,dark);r(x-3,y-5,6,3,boot);r(x-2,y-4,4,1,toe);
      r(x-3,y-2,6,1,steel);r(x-2,y-2,3,1,'#a5bac1')
    }else{
      const k=roll?2:0;
      r(x-3,y-5-k,7,5,dark);r(x-2,y-5-k,5,4,boot);
      r(x-2,y-4-k,4,1,toe);r(x+1,y-4-k,2,1,cream);
      r(x+1,y-4,5,4,dark);r(x+5,y-3,2,3,dark);r(x+2,y-3,4,2,toe);r(x+3,y-3,2,1,'#edb265');
      r(x-2,y-2-k,5,1,steel);r(x+2,y-2,4,1,steel);
      if(roll)r(x,y-3,3,1,dark)
    }
  }
  function palm(b,x,y,sgn,far){
    const {r}=b;
    r(x-2,y-3,5,7,dark);r(x-3,y-2,7,5,dark);
    r(x-2,y-2,5,5,far?'#bd9375':'#e3ac73');
    r(x-2,y-2,5,3,far?'#efcb8f':'#ffedb4');
    r(x-1,y-2,3,1,'#fffcdd');
    r(x+2*sgn,y,1,2,'#99523b');r(x-1,y+1,2,1,'#edc586')
  }
  function arm(b,shoulder,elbow,hand,far){
    const {line,r}=b,[x,y]=shoulder,[p,q]=elbow,[a,z]=hand;
    line(x,y,p,q,3,dark);line(p,q,a,z,3,dark);
    line(x,y,p,q,2,far?'#993635':'#d64825');
    line(x+1,y-1,p+1,q-1,1,far?'#cd4d23':'#ff8b31');
    line(p,q,a,z,2,far?'#294068':'#2f5681');
    const u=round(x*.5+p*.5),v=round(y*.5+q*.5);
    line(u-1,v,u+1,v,1,far?'#ea9929':'#ffbd23');r(u-1,v,3,1,'#fff389');
    line(p+1,q,a+1,z,0,'#7096ae');
    palm(b,a,z,a>=p?1:-1,far)
  }
  function vest(b,hx,y,tx,k,back){
    const {r,line}=b;
    for(let i=0;i<15;i++){
      const x=round(tx+(hx-tx)*(14-i)/14),w=i<2?5:i<11?7:8;
      r(x-w,y+i,2*w+1,1,dark);
      if(!i)continue;
      r(x-w+1,y+i,2*w-1,1,'#b83823');
      r(x-w+3,y+i,2*w-4,1,i<11?'#fa631e':'#d74a1c');
      r(x+4,y+i,2,1,'#ffb537');
      for(const s of [-1,1]){
        const strap=x+(back?s*round(abs(i-6)*.8):s*4);
        r(strap-1,y+i,3,1,s<0?'#f69219':'#fac934');r(strap,y+i,1,1,cream)
      }
      if(!back){r(x+1,y+i,1,1,'#7d2c2a');r(x+2,y+i,1,1,'#ffd265')}
      if(i===9||i===10)r(x-w+1,y+i,2*w-1,1,i===9?cream:'#eda029')
    }
    r(hx-5,y+1,11,2,dark);r(hx-4,y+2,9,1,steel);
    r(tx-7,y+14,16,3,dark);r(tx-6,y+14,14,1,'#754035');r(tx+1,y+14,3,2,'#fec16c');
    // Belt, leather pouch and wrench handle.
    r(tx-9,y+13,7,7,dark);r(tx-8,y+13,5,6,'#934b31');r(tx-8,y+13,5,2,'#d57f3d');
    r(tx-6,y+15,1,1,cream);r(tx-4,y+17,1,2,ochre);
    r(tx-11,y+12,3,9,dark);r(tx-10,y+13,1,7,steel);
    r(tx-12,y+11,5,3,dark);r(tx-11,y+11,4,2,'#b2c7d0');r(tx-10,y+11,1,1,dark)
  }
  function build(dir,k,phase,tilt,grip){
    const el=document.createElement('canvas');
    el.width=128;el.height=68;
    const c=el.getContext('2d'),b=pen(c);
    c.translate(64,8);
    const climb=phase>=12&&phase<24,walk=phase<12,short=k===1||k===3;
    const sit=phase===28||phase===29,squat=phase===30?1:phase>30?(phase-30)/4:0;
    const n=phase%12,step=short?8:10,blink=phase===25||phase===29;
    const bob=walk?[0,1,1,0,0,0][n%6]:0;
    const base=56, fall=sit?7:squat?round(13*squat):bob;
    const tx=climb?round(1.3*sin(n*PI/6)):sit?-3:-round(4*squat);
    const hx=tx+tilt*dir*4+(walk&&short?2:round(4*squat));
    const near=grip?floor((grip-1)/10)-12:0;
    const hold=grip?[near*dir*4,base-2-4*(1+(grip-1)%10)]:null;
    function trouser(i){
      const f=(n+i*6)%12,sign=i?1:-1;
      const hip=[tx+sign*(climb?4:2),fall+35];
      let ankle=[sign*5,base],knee=[sign*4,45+fall],roll=false;
      if(walk){
        const x=round([10,7,3,0,-3,-7,-10,-10,-6,0,6,9][f]*step/10);
        ankle=[x,base-[0,0,0,0,0,0,0,2,5,6,4,2][f]];
        knee=[round((x+hip[0])/2)+[0,1,2,1,0,0,0,1,4,5,4,2][f],44+fall-(f>6?round((base-ankle[1])*.7):0)];
        roll=f>=6&&f<=8
      }else if(climb){
        const height=round(4.5-4.5*cos(f*PI/6));
        ankle=[sign*6,base-height];
        knee=[sign*(6+round(height*.45)),45-height]
      }else if(sit){
        ankle=[i?6:11,base];knee=[i?7:10,fall+35]
      }else if(squat){
        ankle=[i?-6:6,base];knee=i?[-4+round(3*squat),45+round(6*squat)]:[6,44];roll=i&&squat>=.75
      }
      leg(b,hip,ankle,knee,!i,climb,roll)
    }
    function sleeve(i){
      const sign=i?-1:1,far=!i,f=(n+6*i)%12;
      const shoulder=[hx+sign*(climb?6:4),fall+24];
      let elbow=[hx+sign*7,fall+30],hand=[tx+sign*7,fall+36];
      if(walk){
        const swing=-round(8*cos(f*PI/6));
        elbow=[hx+sign*3+round(swing*.69),fall+30];
        hand=[tx+swing+2,fall+35-round(abs(swing)/3)]
      }else if(climb){
        const a=-round(5*cos(f*PI/6));
        hand=[sign*12,18+a];elbow=[sign*12,25+round(a*.45)]
      }else if(sit||squat){
        hand=[i?5:12,squat?36+fall:41];elbow=[hx+sign*5,fall+31]
      }else if(i&&(phase===26||phase===27)){
        hand=[hx-(phase===26?10:17),13];elbow=[hx-12,21]
      }
      if(hold&&(climb?(hold[0]>=hx?far:!far):!far)){
        hand=hold;
        const span=abs(hand[0]-shoulder[0]);
        elbow=[round((shoulder[0]+hand[0])/2)+(span<10?-3:0),
               round((shoulder[1]+hand[1])/2)+max(0,5-round(span*.31))]
      }else if(!climb&&hold&&far){
        hand=[hx+7,fall+31];elbow=[hx+8,fall+28]
      }
      arm(b,shoulder,elbow,hand,far)
    }
    if(!climb)sleeve(0);
    trouser(0);trouser(1);
    vest(b,hx,fall+20,tx,k,climb);
    c.save();c.translate(hx,fall);head(b,k,blink,climb);c.restore();
    if(climb)sleeve(0);
    sleeve(1);
    return el
  }
  function draw(c,x,y,dir,hat,phase,lean=0,grip=0,d=4){
    dir=dir<0?-1:1;
    const k=hat===4?hat:hat&3,p=max(0,min(34,round(phase)));
    const key=[dir,k,p,lean,grip].join('/');
    let img=cache.get(key);
    if(!img){
      img=build(dir,k,p,lean,grip);
      if(cache.size>=320)cache.delete(cache.keys().next().value);
      cache.set(key,img)
    }
    c.save();
    c.translate(round((x+.5)*d)/d,round((y+1)*d)/d);
    c.scale(dir*.25,.25);c.imageSmoothingEnabled=false;
    c.drawImage(img,-64,-64);c.restore()
  }
  const capCache=[];
  function canopy(c,x,y,hat,d=4){
    const k=hat&3;
    if(!capCache[k]){
      const img=document.createElement('canvas');img.width=80;img.height=38;
      const q=img.getContext('2d'),{r,line,oval}=pen(q),h=hardhats[[3,1,2,0][k]];
      r(38,1,4,37,dark);r(39,1,2,37,steel);r(40,26,1,12,'#bce3eb');
      for(let j=0;j<20;j++){
        const w=round(38*sqrt(1-((19-j)/19.5)**2));
        r(40-w,j+4,w*2+1,1,dark);
        if(!j)continue;
        r(41-w,j+4,w*2-1,1,h[1]);
        const z=round(.58*w),v=round(.45*w);
        r(40-z,j+4,z+v,1,h[4]);r(40-v,j+4,v+z,1,h[2]);
        r(40-v,j+4,max(1,v-1),1,h[3]);
        if(w>12)r(43-w,4+j,3,1,h[3]);
        r(40+z,j+4,1,1,h[0])
      }
      for(let i=0;i<4;i++){
        const p=2+19*i;
        line(p,24,p+8,21,1,dark);line(p+8,21,p+19,24,1,dark);
        line(p,23,p+8,20,0,h[4]);line(p+8,20,p+19,23,0,h[4]);
        oval(p+1,25,1,1,cream)
      }
      oval(78,25,1,1,cream);capCache[k]=img
    }
    c.save();c.imageSmoothingEnabled=false;
    c.drawImage(capCache[k],round((x-9.5)*d)/d,round((y-22)*d)/d,20,9.5);c.restore()
  }
  window.WCTeam={draw,canopy};
})();
