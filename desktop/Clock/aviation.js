// River District visitors. Four art pixels per logical cell. The live flight
// route, heading, labels, beam and sky effects stay in the shared event layer.
(() => {
  'use strict';
  const {abs,sin,cos,min,max,round,floor,ceil,sqrt,PI}=Math;
  const unit=t=>max(0,min(1,t));
  function tint(a,b,t){
    t=unit(t);
    return (round((a>>16)*(1-t)+(b>>16)*t)<<16)|
           (round((a>>8&255)*(1-t)+(b>>8&255)*t)<<8)|
           round((a&255)*(1-t)+(b&255)*t);
  }
  // Rasterise the artwork once. Integer spans and Bresenham lines keep the
  // silhouettes and the spaces between stays crisp on a transparent sky.
  const sprites=new Map();
  function tile(id,w,h,paint){
    if(sprites.has(id))return sprites.get(id);
    const el=document.createElement('canvas');
    el.width=w;el.height=h;
    const g=el.getContext('2d'),im=g.createImageData(w,h),p=im.data;
    function box(x,y,a,b,rgb,opacity=255){
      for(let j=max(0,y);j<min(y+b,h);j++)for(let i=max(0,x);i<min(x+a,w);i++){
        const k=(j*w+i)*4;
        p[k]=rgb>>16;p[k+1]=rgb>>8&255;p[k+2]=rgb&255;p[k+3]=opacity;
      }
    }
    function line(x,y,r,b,ink,size=1){
      const dx=abs(r-x),dy=-abs(b-y),sx=x<r?1:-1,sy=y<b?1:-1;
      let err=dx+dy;
      while(true){
        box(x,y,size,size,ink);
        if(x===r&&y===b)break;
        const e=2*err;
        if(e>=dy){err+=dy;x+=sx}
        if(e<=dx){err+=dx;y+=sy}
      }
    }
    function shape(ink,...v){
      const ys=v.filter((_,i)=>i&1);
      for(let y=min(...ys);y<max(...ys);y++){
        const pts=[];
        for(let i=0,j=v.length-2;i<v.length;j=i,i+=2){
          const a=v[i+1],b=v[j+1];
          if((a>y)!==(b>y))pts.push(round(v[i]+(v[j]-v[i])*(y+.5-a)/(b-a)));
        }
        pts.sort((a,b)=>a-b);
        for(let i=0;i<pts.length;i+=2)box(pts[i],y,pts[i+1]-pts[i],1,ink);
      }
    }
    paint(box,line,shape);
    g.putImageData(im,0,0);
    // At most 32 airliners, 5 burners and 12 light sequences, independent
    // of monitor resolution. Never create a key from unbounded elapsed time.
    sprites.set(id,el);
    return el;
  }
  function place(f,img,x,y){
    const d=f.detail||1,c=f.ctx;
    c.save();c.imageSmoothingEnabled=false;c.scale(1/d,1/d);
    c.drawImage(img,round(x*d),round(y*d),img.width*d/4,img.height*d/4);
    c.restore();
  }

  // Original sixteen tail and wingtip colour pairs, in flight-feed order.
  const liveries=[
    [0xff2042,0xffcb39],[0xff6131,0x31f7ef],[0xff9a10,0xff4521],[0xffdb21,0x428eff],
    [0xb5fb18,0x18c77b],[0x29eb52,0xffeb39],[0x10ef9c,0x31aaff],[0x08cbce,0xff8a63],
    [0x31efff,0xff418c],[0x219eff,0x6bf7e7],[0x4a61ff,0xffb221],[0x8445ff,0x63ebff],
    [0xc659ff,0xff79b5],[0xff24ce,0x4affbd],[0xff719c,0x7349ff],[0xffae73,0xf7386b]
  ];
  function plane(f,left,y,paint,age){
    const number=paint&15,flash=age%1.1<.17;
    const image=tile(2*number+Number(flash),168,52,(box,line,poly)=>{
      const [body,accent]=liveries[number],ink=0x20385d,pale=0xe5f8ff,sky=0x90bcdc;
      const shade=tint(ink,body,.56),lit=tint(body,0xffffff,.48);
      // Fading twin wakes. The trailing 18 cells share the plane's pixel
      // origin, so the two never shimmy apart at fractional display scales.
      for(let i=0;i<85;i++)for(let s of [-1,1]){
        const j=26+s*(3+round((85-i)*.024));
        const q=round(124*(i/85)**1.25);
        box(i,j-2,1,6,0xabdcff,q>>2);
        box(i,j,1,2,0xc0eaff,q);
        if(i>52)box(i,j,1,1,0xfffffc,q+32);
      }
      // The leading ends of the wing and the nacelle on the far side.
      poly(ink,101,0,111,0,138,20,121,22);
      poly(0x638dbf,103,1,111,1,134,19,122,19);
      poly(0xbde3f7,108,1,111,1,134,18,129,17);
      line(116,10,120,10,0x476797,2);
      poly(ink,121,10,127,8,133,8,135,10,135,15,133,16,126,16,121,14);
      box(123,10,11,4,shade);box(126,9,7,5,body);box(126,9,6,1,lit);
      box(131,9,1,6,pale);box(132,10,2,4,ink);box(132,10,2,1,sky);
      poly(accent,102,0,111,0,116,4,106,4);
      // Swept fin and the small elevator behind the fuselage.
      poly(ink,72,1,82,1,102,22,80,24);
      poly(body,74,2,81,2,99,21,81,21);
      poly(shade,75,5,88,18,81,20);
      poly(accent,75,6,83,4,86,7,77,11);
      poly(0xfffbe4,78,12,87,9,89,11,79,15);
      poly(ink,73,20,81,19,95,24,80,27);
      poly(sky,74,20,81,20,90,23,80,24);
      // One long, rounded nose and a shadow under the wing root.
      poly(ink,74,23,96,16,148,16,154,17,163,23,167,24,168,28,165,31,158,34,112,35,84,30,74,26);
      poly(0x759dc3,76,23,96,17,147,17,156,20,165,25,166,28,162,31,151,33,114,33,84,28,76,26);
      poly(pale,76,23,97,17,147,17,153,18,163,24,166,26,166,28,156,30,112,29,79,26);
      line(97,17,148,17,0xffffff,2);
      poly(body,79,25,103,26,157,26,164,25,164,27,156,29,105,29);
      poly(accent,82,27,106,29,154,29,149,30,107,30);
      line(91,26,83,31,sky,2);
      line(87,30,81,31,accent,2);
      for(const x of [95,144]){
        box(x,20,4,8,0x7094b0);box(x+1,21,2,6,pale);box(x+1,21,2,2,ink);
      }
      for(let x=101;x<143;x+=4){
        box(x,21,2,3,ink);box(x,21,2,1,0x3981af);
      }
      poly(ink,150,20,156,20,162,24,150,24);
      line(154,20,156,23,pale);line(156,21,159,23,0x468fbb);
      box(164,26,2,1,0xffffff);
      // Lower wing, flaps and intake. Its root remains behind the windows.
      poly(ink,120,27,140,27,111,51,96,51);
      poly(0x92beda,122,28,138,28,109,50,99,50);
      poly(0xdff5ff,129,28,138,28,110,49,105,49);
      line(112,38,124,38,0x668eb4);line(105,44,114,44,0x668eb4);
      line(103,46,124,28,0x658bb0);
      poly(body,99,47,114,47,109,51,96,51);
      box(97,49,13,2,accent);
      poly(ink,118,36,123,33,135,33,137,35,137,40,135,42,123,42,118,40);
      box(122,34,13,7,shade);box(122,34,12,5,body);box(122,34,12,2,lit);
      box(132,34,2,7,pale);box(134,35,2,5,ink);box(134,35,2,1,sky);
      box(119,37,3,3,0x567398);
      for(const [x,z] of [[74,2],[97,49],[120,15]]){
        if(flash){
          box(x-2,z,7,1,0xffffb1);box(x+1,z-2,1,5,0xfffbc3);
        }
        box(x,z,3,2,flash?0xffffff:0xff6147);
      }
    });
    place(f,image,left-18,y-6);
  }

  // The envelope is a turned profile with sewn vertical gores. The lengths
  // of the bands change with latitude, so the motif wraps around the volume.
  function balloon(f,x,y,age,fire){
    const flame=fire?1+floor(age*12)%4:0;
    const image=tile('balloon'+flame,132,176,(box,line,poly)=>{
      const outline=0x51223a,rope=0x5b3040,cord=0xf5bd74;
      const profile=[[0,12],[2,21],[6,32],[12,41],[20,49],[32,56],[45,60],
        [58,61],[68,60],[76,57],[86,51],[97,42],[110,30],[120,23],[128,20]];
      let k=1;
      for(let j=0;j<129;j++){
        if(j>profile[k][0])k++;
        const [ya,ra]=profile[k-1],[yb,rb]=profile[k],v=j/128;
        const r=ra+(rb-ra)*(j-ya)/(yb-ya);
        for(let i=0;i<132;i++){
          const a=(i-65.5)/r;
          if(abs(a)>1)continue;
          const z=sqrt(max(0,1-a*a)),turn=4.5+Math.asin(a)*4.5/PI*2;
          const panel=floor(turn),u=turn-panel,seam=min(u,1-u)*r*z*.35;
          const belly=abs(a)*r+.96*abs(cos(PI*u));
          if(belly>r-.96||!j){box(i,j,1,1,outline);continue}
          const level=j+z*(v-.5)*17;
          const band=abs(level-34)<4.4||abs(level-93)<4.4;
          const gold=panel%2===1;
          const low=gold?0x9c3142:0x781e45,hi=gold?0xffbd3c:0xff5030;
          const bounce=.14*sin(PI*u),sun=.52*z-.39*a+.28-.50*v*v+bounce;
          const q=floor(sun*12)/12;
          let rgb=tint(low,hi,q);
          if(sun>.87)rgb=tint(rgb,0xffeba1,floor((sun-.87)*15)*.10);
          if(band){
            const rim=min(abs(level-34),abs(level-93));
            rgb=tint(0xa05649,0xffefbb,q+.09);
            if(rim>3)rgb=tint(rgb,0x953430,.65);
            else if(rim>2.1)rgb=tint(rgb,0xffca59,.54);
          }else if(level>42&&level<84){
            const point=abs(level-63)/18+abs(u-.5)*2.1;
            if(point<1.04){
              if(point>.90||point<.22)rgb=tint(0xb16a47,0xffefae,q+.12);
              else if(point<.78)rgb=tint(low,gold?0xff6339:0xffbc2c,q);
            }
          }
          if(seam<.92)rgb=tint(rgb,outline,.5);
          else if(seam<1.92&&u<.5)rgb=tint(rgb,0xffedb5,.39);
          if(flame&&v>.72)rgb=tint(rgb,0xffdf68,(v-.72)*z**4*(1.9+flame*.27));
          box(i,j,1,1,rgb);
        }
      }
      // Independent stays, brass hoop and a tiny burner above the pilot.
      for(const s of [-1,1]){
        for(const [a,b] of [[19,13],[12,10]]){
          line(65+s*a,128,65+s*b,157,rope,2);
          line(65+s*a,128,65+s*b,157,cord);
        }
        line(65+s*15,126,65+s*5,140,rope);
      }
      box(44,127,44,4,outline);box(45,128,42,2,0xcf7040);
      for(let i=47;i<88;i+=6)box(i,128,2,2,0xffc762);
      if(flame){
        const lean=[0,-2,1,2,0][flame];
        poly(0xff7822,61,139,58,131,64+lean,120,72,132,71,139);
        poly(0xffc442,62,139,60,132,65+lean,124,70,133,69,139);
        poly(0xfffed0,63,139,65+lean,129,68,139);
        box(63,137,6,3,0x7affff);
      }
      box(60,139,12,4,rope);box(61,140,10,1,0xe68c47);
      line(60,142,54,151,rope);line(71,142,77,151,rope);
      // Passenger in a yellow hard hat, waving over the wicker rim.
      box(59,148,9,9,0x48273b);box(61,149,7,7,0xf29a68);
      box(60,147,7,4,0xffb925);box(59,149,11,2,0xffe26b);
      box(61,147,2,2,0xffffb1);box(66,151,2,2,0x472136);
      box(59,155,11,3,0xe56232);
      line(69,157,73,flame%2?151:153,0xfa7241,2);
      box(73,flame%2?150:152,3,3,0xffdda2);
      for(let j=157;j<176;j++){
        const w=15-floor((j-157)/6);
        box(66-w,j,2*w,1,rope);
        if(j<175)for(let i=67-w;i<65+w;i++){
          const stripe=((j-157)>>1)%2;
          const dark=(i+stripe*2)%5===0||(j%2)===0;
          box(i,j,1,1,tint(dark?0xc36935:0xffb75d,outline,(i-54)/43));
        }
      }
      for(const i of [55,64,74]){
        box(i,157,2,18,rope);box(i,158,1,15,0xce7f43);
      }
      box(50,156,32,5,outline);box(51,157,30,2,0xffcc79);
      box(52,159,27,1,0xce753d);
    });
    place(f,image,x-16,y);
  }

  function ufo(f,x,y,age){
    const frame=floor(age*6)%12;
    const image=tile('ufo'+frame,156,68,(box,line,poly)=>{
      const rim=0x29214d,violet=0x6f43b3,shine=0xffdbfd;
      // Deep bubble canopy with a cool rim, ocean reflection and cabin lights.
      for(let j=0;j<35;j++){
        const z=1-(j+.5)/34,r=round(43*sqrt(max(0,1-z*z)));
        box(78-r,j,2*r,1,rim);
        if(j>0)box(80-r,j,2*r-4,1,0x6ad3fa);
        if(j>2)box(82-r,j,2*r-8,1,tint(0x2370b4,0x1e255b,floor(j*.24)/8));
      }
      for(let i=46;i<=108;i+=6){
        const level=2+round(1.7*cos(i+frame*.52));
        box(i,29-level,4,level,0x79fce7);
      }
      // Curious traveller. Eyes blink once on each circuit of the lamps.
      poly(rim,64,30,64,19,68,13,75,10,83,10,91,14,93,19,93,30);
      poly(0x52bb6d,66,29,66,19,69,14,76,11,83,11,90,15,91,20,91,29);
      poly(0xb0f365,67,26,67,18,72,14,78,12,85,14,89,18,88,26);
      box(73,14,8,2,0xe8fe93);box(77,25,4,2,rim);
      for(const i of [70,82]){
        box(i,20,5,frame===9?1:5,rim);
        if(frame!==9)box(i,20,2,2,0xedfff3);
      }
      for(const [i,j,w] of [[44,19,4],[46,16,5],[49,13,5],[52,11,6],[56,9,7],[61,7,7],[66,6,6]]){
        box(i,j,w,3,0xe6fcff);
      }
      box(50,21,3,3,0xa4ecff);box(91,7,6,2,0x8be4ff);
      line(101,12,109,20,0x4fbeed,2);
      // A rotating belt of twelve portholes between two fluted metal rims.
      for(let j=0;j<39;j++){
        const s=(j-14)/(j<14?15:25),w=round(78*sqrt(1-s*s));
        const center=77.5;
        for(let i=78-w;i<78+w;i++){
          const id=(i-center)/w;
          const height=j-id*id*1.7;
          const light=unit(.53-.38*id+.18*cos(id*12.3));
          let rgb;
          if(j<1||abs(i-center)>w-2||j>=37)rgb=rim;
          else if(height<3)rgb=0x7142b0;
          else if(height<5)rgb=shine;
          else if(height<9)rgb=tint(0x7540a5,0xcdabff,light);
          else if(height<11)rgb=0x9a71d1;
          else if(height<22)rgb=tint(rim,violet,light*.55);
          else if(height<24)rgb=0xd4a5ff;
          else if(height<27)rgb=tint(0x6935a9,0xb065ec,light);
          else if(height<29)rgb=0x3d2c75;
          else {
            rgb=tint(0x29204e,0x7555bb,light*.83);
            if(abs((round((i-center)/(1-(j-29)*.035)))%13)<1)rgb=rim;
          }
          box(i,j+28,1,1,rgb);
        }
      }
      const lights=[0xf7fbff,0x88fcff,0x69e4fe,0x7787f9,0x785dc0,0x744eb4,
                     0xff924e,0xffda73,0xffeb97,0xeb7bc4,0x8878dd,0x999ffc];
      for(let i=0;i<12;i++){
        const a=(i-5.5)/6,ix=round(78+75*sin(a*1.17)),iy=43+round(a*a*2);
        const w=round(5.2-2*a*a),bulb=lights[(i+frame)%12];
        box(ix-w-1,iy-4,w*2+2,9,rim);box(ix-w,iy-5,w*2,11,0x533679);
        box(ix-w,iy-3,w*2,7,bulb);
        box(ix-w+1,iy-4,w*2-2,9,bulb);
        box(ix-w+1,iy-3,w,2,tint(bulb,0xffffff,.8));
        box(ix-w+1,iy+3,w*2-2,1,tint(bulb,rim,.5));
      }
      // Emitter lines join the existing beam at row 10 below the centre.
      box(44,58,68,5,rim);box(49,62,58,5,rim);
      box(47,59,62,2,0x68abe4);box(50,60,56,2,0x7cfbde);
      box(53,63,50,3,0x3fc4da);box(57,65,42,3,0xa3fdf2);
      box(61,65,34,2,0xedfffd);
      for(let i=0;i<5;i++){
        const a=53+(frame*2+i*11)%49;
        box(a,62,2,3,0xcafffc);
      }
    });
    place(f,image,x-19,y-7);
  }
  window.WCAviation={plane,balloon,ufo};
})();
