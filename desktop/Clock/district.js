// The riverside shopping street uses a 4x drawing grid. Rasterize the heavy
// masonry only when the light or layout changes. Animate the inhabitants at
// their own, independent rates in front of this cached layer.
(() => {
  'use strict';
  const {min,max,round,floor,abs,sin,cos,PI}=Math;
  const wrap=(v,m)=>v-m*floor(v/m);
  const mix=(a,b,t)=>round((a>>16)*(1-t)+(b>>16)*t)<<16|
    round((a>>8&255)*(1-t)+(b>>8&255)*t)<<8|round((a&255)*(1-t)+(b&255)*t);
  const tint=n=>'#'+((n|0x1000000).toString(16)).slice(1);
  const type={
    A:'25755',B:'65656',C:'34443',D:'65556',E:'74647',F:'74644',G:'34553',H:'55755',I:'72227',J:'11152',
    K:'55655',L:'44447',M:'57755',N:'57775',O:'25552',P:'65644',Q:'25573',R:'65655',S:'34216',T:'72222',
    U:'55557',V:'55552',W:'55775',X:'55255',Y:'55222',Z:'71247',' ':'00000','1':'26227','2':'71247','4':'55711'
  };
  const names=['RAMEN','VINYL','BAKERY','CHAI','MOTEL','SUSHI','ARCADE','BENTO','COFFEE','BIKES','MARKET','NEON','TEA','BOOKS','SOUP','FLORA'];
  const pictures=[
    ['0002000200','0020020000','0200002000','0000000000','3131313131','0111111110','0011111100','0002222000'],
    ['0001111000','0013311100','0131111110','1111221111','1111221111','1111111311','0111113310','0011111100','0001111000'],
    ['0000003000','0000300000','0000000000','0022222200','0121221210','1222122121','1111111111','0333333330'],
    ['0002000200','0020020000','0200002000','0000000000','1111111110','1222222101','0111111101','0011111110','3333333333']
  ];
  let cache=null;
  function paint(c){
    function box(x,y,w,h,t){
      if(w<=0||h<=0)return;
      c.fillStyle=typeof t==='string'?t:tint(t);c.fillRect(round(x),round(y),round(w),round(h))
    }
    function line(x,y,end,v,t){
      const n=max(1,abs(end-x),abs(v-y));
      for(let j=0;j<=n;j++)box(x+(end-x)*j/n,y+(v-y)*j/n,1,1,t)
    }
    function text(s,x,y,t,q=1){
      for(const ch of s){
        const glyph=type[ch]||type[' '];
        for(let i=0;i<5;i++)for(let j=0;j<3;j++)
          if(glyph[i]&(4>>j))box(x+j*q,y+i*q,q,q,t);
        x+=4*q
      }
    }
    return {box,line,text}
  }
  function build(f,key){
    const W=f.w*4,H=min(420,f.foot*4),water=f.bridgeX*4;
    // Paint the ends of the street past the viewport for camera shake.
    const canvas=document.createElement('canvas');canvas.width=W+24;canvas.height=H;
    const c=canvas.getContext('2d'),{box,line,text}=paint(c);
    c.translate(12,0);
    const day=f.day*(1-f.storm*.25),dusk=f.dusk;
    const light=(a,b,z)=>mix(mix(a,b,day),z,dusk);
    const ink=light(0x0d1226,0x293449,0x261835),edge=light(0x36557b,0xfacb93,0xff9666);
    const glow=light(0xffde81,0xffe6a1,0xffdc8c),aqua=light(0x71ffd9,0x87cfbf,0x5df4e7);
    const warm=f.lights?glow:edge;
    const palette=[[0x343b5e,0xb55e4d,0x784053],[0x243b51,0xe8b573,0x984d44],
      [0x17394a,0x438886,0x34415a],[0x2c264e,0x996271,0x5b3554],
      [0x253d53,0xab9b82,0x744251],[0x234c62,0x76a6a7,0x414865],
      [0x39314a,0xc17e5c,0x854651],[0x242943,0x717e80,0x4c3657]];
    const motors=[],vapor=[],lamps=[],windows=[],streamers=[],garlands=[],spinners=[];
    let seed=(f.seed*178321)>>>0;
    const rng=n=>floor(((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)*n);
    const walls=[];
    function makeBlock(x,w,h,kind){
      const roof=H-h,y=H-21,wall=light(...palette[rng(palette.length)]);
      const shadow=mix(wall,ink,.53),shade=mix(wall,ink,.27),sun=mix(wall,edge,.49);
      const trim=mix(ink,edge,.35),teal=light(0x135060,0x217777,0x1e4d5e);
      const coral=light(0xb53f5d,0xd95132,0xc0384f),cream=light(0xa78870,0xffdc97,0xffbb7f);
      const accent=[teal,coral,cream,shadow,teal,coral][kind%6];
      const bright=accent===teal?aqua:accent===coral?0xff9760:warm;
      const name=names[kind%names.length];
      // Footings, stucco with isolated brick courses, return wall and a rain pipe.
      box(x-1,roof-2,w+2,h-15,ink);
      box(x+1,roof,w-3,h-19,wall);box(x+1,roof,3,h-22,sun);
      const side=9+kind%8;
      box(x+w-side,roof,side-1,h-20,shadow);
      for(let j=roof+6;j<y;j+=5){
        for(let u=x+2+rng(10);u<x+w-side-7;u+=10)
          if(!rng(5))box(u,j,7,3,rng(3)?mix(wall,ink,.12):mix(wall,edge,.19));
        box(x+w-side+3,j,side-6,1,shade);
      }
      for(let k=0;k<2;k++){
        const xx=x+w-5-k*5;
        box(xx,roof+3,3,h-24,ink);box(xx,roof+3,1,h-24,trim);
        for(let j=roof+10;j<y;j+=27)box(xx-1,j,5,2,sun)
      }
      // Stepped tiles, rooftop utilities and catwalk.
      const ridge=kind%3===0?teal:shade;
      box(x-4,roof-4,w+6,10,ink);box(x-4,roof-6,w+5,5,ridge);
      box(x-4,roof-7,w+5,2,f.snow>.4?0xe4f2ee:edge);
      for(let u=x;u<x+w;u+=6){box(u,roof-4,2,5,shadow);box(u,roof-4,1,4,sun)}
      box(x+1,roof+6,w-3,3,shadow);
      const pipe=x+w-23;
      if(kind%3===1){
        box(pipe-5,roof-23,13,16,shadow);box(pipe-4,roof-24,6,16,sun);
        box(pipe-8,roof-25,18,4,ink);box(pipe-8,roof-26,18,1,trim);
        vapor.push([pipe,roof-27,kind])
      }else if(kind%3===2){
        for(let u=x+3;u<x+w-5;u+=10)box(u,roof-19,2,12,ink);
        for(let v=0;v<2;v++)box(x+2,roof-19+5*v,w-6,1,ink);
        box(x+13,roof-36,2,29,ink);
        for(let a=0;a<3;a++)line(x+6,roof-35+6*a,x+21,roof-38+6*a,ink);
        streamers.push([x+15,roof-32,bright,kind])
      }else{
        const t=x+round(w*.6);
        for(const z of [-10,9])box(t+z,roof-25,3,19,ink);
        box(t-15,roof-43,30,29,ink);box(t-14,roof-42,27,26,shadow);
        for(let j=-13;j<=12;j+=4)box(t+j,roof-40,2,24,shade);
        for(const off of [19,26,37])box(t-16,roof-off,32,2,ink);
        for(let j=0;j<7;j++)box(t-16+j*2,roof-44-j,32-j*4,2,ridge);
        box(t-14,roof-43,6,1,edge);box(t-1,roof-53,3,4,ink)
      }
      // Upstairs windows, occupied rooms, balcony planters, shades and shutters.
      const floors=max(0,floor((h-91)/39)),pitch=floors?floor((h-91)/floors):0;
      const count=max(2,floor((w-side-7)/29)),stride=floor((w-side-12)/count);
      for(let j=0;j<floors;j++){
        const bottom=roof+pitch*(j+1)+5,top=bottom-32;
        const balcony=(j+kind)%3===1;
        for(let z=0;z<count;z++){
          const xx=x+8+stride*z,bw=stride-5;
          const lit=f.lights&&rng(10)<6;
          const pane=lit?light(rng(3)?0xf5a754:0x50acb2,0xa9bbc0,0xffb05c):light(0x1e2b46,0x425969,0x382747);
          box(xx-2,top-2,bw+4,32,sun);box(xx-2,top-2,bw+4,30,ink);
          box(xx,top,bw,26,pane);box(xx,top,bw,6,mix(pane,ink,.33));
          box(xx+1,top+1,3,25,mix(pane,0xffd294,.38));
          for(let a=0;a<3;a++){
            const item=2+rng(8);box(xx+rng(max(1,bw-6)),top+26-item,4,item,mix(pane,ink,.56))
          }
          if(lit&&rng(3)===0)windows.push([xx,top,bw,pane,rng(80)]);
          box(xx+floor(bw/2),top,2,26,ink);box(xx,top+6,bw,2,ink);
          if(!rng(4))for(let v=0;v<6;v++)box(xx-1,top+v*3,bw+2,2,trim);
          box(xx-3,top+28,bw+6,2,sun);box(xx-2,top+30,bw+5,2,shadow)
        }
        if(balcony){
          for(let u=0;u<3;u++){
            const bx=x+9+rng(w-side-19);
            box(bx,bottom-12,9,10,coral);
            for(let a=0;a<13;a++)box(bx+rng(13)-3,bottom-21+rng(12),4,5,[0x134949,0x317456,0x638d53][a%3])
          }
          for(let u=x+3;u<x+w-side;u+=5)box(u,bottom-13,1,15,ink);
          box(x,bottom-14,w-side,2,ink);box(x,bottom,w-side+2,5,ink);box(x,bottom,w-side,1,edge)
        }
      }
      // Shop floor. Shelves, bottles, menu chalkboards, sliding glass and a lit counter.
      const sy=y-64;
      box(x+3,sy,w-side-4,66,ink);
      const screen=light(0x285063,0x678180,0x633f57);
      for(let xx=x+6;xx<x+w-side-11;xx+=13){
        box(xx,sy+19,11,43,screen);
        box(xx,sy+19,9,20,f.lights?mix(screen,bright,.46):shadow);
        for(let v=0;v<2;v++){
          const yy=y-20-10*v;
          for(let a=0;a<3;a++)box(xx+1+a*3,yy-3-rng(3),2,6,[cream,teal,coral][rng(3)]);
          box(xx,yy+1,11,2,ink)
        }
        box(xx,y-16,11,10,shadow)
      }
      const door=kind%2?x+9:x+w-side-32;
      box(door-2,y-46,27,46,ink);box(door,y-43,22,42,trim);box(door+2,y-41,18,30,shadow);
      box(door+4,y-39,14,24,screen);box(door+5,y-37,4,19,mix(screen,0x8feaff,.27));
      box(door+17,y-28,2,9,warm);box(door-3,y-2,28,2,edge);
      const sign=x+3,sw=w-side-3;
      box(sign-2,sy-7,sw+3,25,ink);box(sign,sy-5,sw,21,accent);box(sign+2,sy-3,sw-4,17,ink);
      box(sign+3,sy-2,sw-6,15,accent===cream?cream:shade);
      const scale=sw>109&&name.length<7?3:2;
      const start=sign+floor((sw-name.length*4*scale+scale)/2),ty=sy+(scale===3?-2:1);
      const letters=accent===cream?ink:f.lights?(kind%2?aqua:warm):cream;
      text(name,start+1,ty+1,shadow,scale);text(name,start,ty,letters,scale);
      if(f.lights)lamps.push([sign,sy-4,sw,bright,kind]);
      for(let j=0;j<2;j++)box(sign+4+j*(sw-10),sy+5,2,2,letters);
      // Folded canvas awning, scalloped valance and worn edges.
      for(let i=0;i<sw+3;i+=8){
        const bw=min(sw+3-i,8),stripe=(i/8)%2?accent:kind%3===0?cream:mix(accent,edge,.24);
        box(sign-2+i,sy+16,bw,10,ink);box(sign-2+i,sy+16,bw,6,stripe);
        box(sign-1+i,sy+22,bw-1,4,mix(stripe,ink,.3));
        box(sign-2+i,sy+17,bw,1,mix(stripe,edge,.54))
      }
      // A hanging blade sign or a small mural. Each business has a different motif.
      if(kind%2===0&&h>133){
        const sx=x+w-side-10,py=sy-61;
        box(sx-8,py-4,22,2,ink);box(sx+7,py-4,2,9,ink);
        box(sx-2,py-2,19,57,ink);box(sx,py,15,53,coral);box(sx+1,py+1,13,51,cream);
        const short=kind%4?['B','A','R']:['2','4','H'];
        for(let j=0;j<3;j++)text(short[j],sx+5,py+5+15*j,shadow,2);
        for(let j=0;j<2;j++)box(sx+2,py+17+15*j,11,1,coral)
      }
      if(kind%4===1||kind%4===0){
        const bx=x+9,by=sy-51;
        box(bx-3,by-3,46,45,ink);box(bx-1,by-1,42,41,cream);box(bx,by,40,39,kind%4?teal:coral);
        const shape=pictures[kind%4?1:(kind>>2)%4];
        shape.forEach((row,v)=>{for(let z=0;z<row.length;z++)if(+row[z])box(bx+5+z*3,by+5+v*3,3,3,[0,cream,ink,bright][+row[z]])});
        for(let v=0;v<4;v++)box(bx+3+rng(30),by+34+rng(3),5,1,sun)
      }
      if(h>154&&kind%3!==0){
        const a=x+w-side-32,b=roof+12;
        box(a-3,b-3,35,27,ink);box(a-1,b-1,31,23,trim);box(a,b,29,20,mix(cream,trim,.5));
        for(let i=0;i<6;i++)box(a+20,b+3+i*3,7,1,shadow);
        for(let i=-8;i<=8;i++){
          const dx=floor(Math.sqrt(72-i*i));box(a+10-dx,b+10+i,2*dx+1,1,ink)
        }
        motors.push([a+10,b+10,rng(15),trim])
      }
      // Two roof signs cut through the skyline on the wide panorama.
      if((kind===4||kind===12||kind===6)&&x>0){
        const bw=74,bx=x+(w-bw>>1),by=roof-48;
        box(bx+3,by+17,3,25,ink);box(bx+bw-6,by+17,3,25,ink);
        box(bx-2,by-2,bw+4,26,ink);box(bx,by,bw,22,coral);box(bx+2,by+2,bw-4,18,ink);
        text(name,bx+round((bw-name.length*8+2)/2),by+6,f.lights?aqua:cream,2);
        spinners.push([bx,by,bw,kind])
      }
      walls.push([x+6,roof-8,w])
    }
    function row(start,end){
      let u=start;
      for(let j=0;u<end-54;j++){
        const w=min(end-u,87+rng(70)),center=Math.floor((u+w/2)/4);
        const diff=abs(center-f.cx),land=abs(center-round(f.w/2));
        let height=130+rng(131);
        if(land>154&&land<190)height+=52;
        if(abs(land-119)<27||abs(land-220)<32)height=min(height,125+rng(30));
        if(diff<88)height=min(height,round((f.foot-f.top-50)*4)-46);
        // Keep a permanent view between the middle roofs, even with the
        // clock at an edge. Don't resize buildings as a visitor arrives.
        if(land<78)height=min(height,154+(j*13+f.seed)%22);
        if(abs(center-f.bridgeX)<93)height=min(146,height);
        makeBlock(u,w,max(104,min(height,H-56)),(j*7+f.seed+round(start/10))&15);
        u+=w+2+rng(12)
      }
    }
    row(-19,water-223);row(water+224,W+92);
    for(let i=1;i<walls.length;i++){
      const [x,y]=walls[i-1],[u,v]=walls[i];
      if(u-x>188||i%3===0)continue;
      for(let z=0;z<2;z++){
        let last=y;
        for(let j=x;j<=u;j++){
          const q=(j-x)/(u-x),py=round(y+(v-y)*q+(23+z*10)*4*q*(1-q));
          box(j,min(last,py),1,abs(last-py)+1,ink);
          if(z===1&&j%16===0&&i%3===2)garlands.push([j,py+1,rng(50)]);
          last=py
        }
      }
    }
    return {canvas,W,H,key,ink,glow,aqua,motors,lamps,windows,vapor,streamers,garlands,spinners}
  }
  function draw(f){
    const c=f.ctx,t=f.t;
    const key=[f.w,f.foot,f.cx,f.top,f.seed,f.lights,round(f.day*30),round(f.dusk*30),f.snow>.4,round(f.storm*6)].join('/');
    if(!cache||cache.key!==key)cache=build(f,key);
    const {canvas,H,W,ink,glow,aqua,motors,vapor,lamps,windows,streamers,garlands,spinners}=cache;
    c.save();c.translate(0,f.foot-H/4);c.scale(.25,.25);c.imageSmoothingEnabled=false;
    const {box,line}=paint(c);
    // The full street is quiet at a distance and full of details up close.
    c.drawImage(canvas,-12,0);
    for(const [x,y,start,color] of motors){
      const theta=(start+6+start%5)*t;
      for(let a=0;a<3;a++){
        const phase=theta+a*PI*2/3;
        for(let i=2;i<=6;i++)box(x+i*cos(phase+i*.1)-1,y+i*sin(phase+i*.1)-1,3,3,color)
      }
      box(x-1,y-1,3,3,glow)
    }
    for(const [x,y,k] of vapor){
      const drift=min(1,max(-1,f.wind/30));
      for(let i=0;i<8;i++){
        const q=wrap(i/8+t*(.23+.01*(k%5)),1);
        c.globalAlpha=.27*(1-q)*min(1,q*18);
        const n=2+round(q*8),sx=x+q*drift*43+4*sin(5*q+k+t*1.1),sy=y-49*q;
        box(sx-n,sy-n,2*n,n*2,0xf5ebdf);box(sx-n+2,sy-n-2,2*n-4,2,0xf5ebdf)
      }
    }
    c.globalAlpha=1;
    for(const [x,y,color,k] of streamers){
      const dir=f.wind<0?-1:1;
      for(let i=0;i<19;i++){
        const dy=sin(i*.28-t*3.1+k)*(1+i/12);
        box(x+dir*i,y+dy,1,9-i*.16,color);box(x+dir*i,y+dy+2,1,1,ink)
      }
    }
    for(const [x,y,w,pane,seed] of windows){
      const v=wrap(t+seed,15+seed%9);
      if(v<6){
        const px=x-6+floor((w+12)*v/6);
        for(let u=0;u<7;u++){
          if(px+u<x||px+u>=x+w||abs(px+u-x-floor(w/2)-.5)<1)continue;
          box(px+u,y+16,1,10,ink);
          if(u>=1&&u<=5)box(px+u,y+10,1,6,ink)
        }
      }else if(v>10){
        c.globalAlpha=.4*max(0,min(1,v-10,15+seed%9-v));box(x,y,w,26,ink);c.globalAlpha=1
      }
    }
    for(const [x,y,z] of garlands){
      const off=round(sin(t*1.85+z)*1.3);
      box(x+off,y,3,4,ink);box(x+off,y+2,3,2,f.lights?(z%2?aqua:glow):0x915c3a)
    }
    for(const [x,y,w,color,k] of lamps){
      c.globalAlpha=.40+.48*(.5+.5*sin(k+t*1.8));
      for(let i=0;i<w;i+=8)box(x+i,y,3,1,color);
      c.globalAlpha=1
    }
    if(f.lights)for(const [x,y,w,k] of spinners){
      for(let i=0;i<w;i+=5){
        const on=wrap(i+floor(t*8+k)*5,20)===0;
        box(x+i,y,2,2,on?glow:ink);box(x+w-2-i,y+20,2,2,on?glow:ink)
      }
    }
    c.restore()
  }
  window.WCDistrict={draw};
})();
