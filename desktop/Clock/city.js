/*
 * Working Clock • the river district.
 * Coordinates are logical pixels. The vanishing point stays in the middle as
 * the monitor gets wider, revealing more of the town instead of scaling it.
 */
(() => {
  "use strict";
  const {min, max, abs, round, floor, ceil, cos, sin, sqrt, PI} = Math;
  const tau = 2 * PI;
  const clamp = x => min(1, max(0, x));
  function fade(x) { x = clamp(x); return x*x*(3-2*x); }
  const wrap = (x,r) => x - floor(x/r)*r;
  function dice(n) {
    return limit => {
      n = Math.imul(n ^ 0x7f4a7c15, 1664525) + 1013904223 >>> 0;
      return floor(n / 4294967296 * limit);
    };
  }
  function mix(a,b,x) {
    x = clamp(x);
    return round((a>>16)*(1-x)+(b>>16)*x)<<16 |
           round((a>>8&255)*(1-x)+(b>>8&255)*x)<<8 |
           round((a&255)*(1-x)+(b&255)*x);
  }
  const hex = col => "#" + (0x1000000 | col).toString(16).slice(1);
  function paint(day,dusk) {
    return (a,b,z) => z == null ? mix(a,b,day) : mix(mix(a,b,day),z,dusk);
  }
  function sheet(w,h) {
    const canvas = document.createElement("canvas");
    canvas.width=w; canvas.height=h;
    return canvas.getContext("2d");
  }
  function box(c,x,y,w,h,col) {
    c.fillStyle=typeof col==="number"?hex(col):col;
    c.fillRect(round(x), round(y), round(w), round(h));
  }
  function dot(c,x,y,col) { box(c,x,y,1,1,col); }
  function line(c,x,y,x2,y2,col) {
    const n=max(1,abs(x2-x),abs(y2-y));
    c.fillStyle=hex(col);
    for(let i=0;i<=n;i++)c.fillRect(round(x+(x2-x)*i/n),round(y+(y2-y)*i/n),1,1);
  }
  function halo(c,x,y,r,col,a) {
    if(a<=0)return;
    const g=c.createRadialGradient(x+.5,y+.5,0,x+.5,y+.5,r);
    const color=hex(col);
    g.addColorStop(0,color);g.addColorStop(.42,color+"63");g.addColorStop(1,color+"00");
    const save=c.globalAlpha;
    c.globalAlpha=clamp(a)*save;
    box(c,x-r,y-r,2*r+1,2*r+1,g);
    c.globalAlpha=save;
  }

  // Distinct silhouettes on opposite riverbanks. Angular pixel lines also
  // keep the cables, roof masts and diagonal beams sharp on 8K displays.
  function landmarks(c,state,light) {
    const {w,foot:y,markers}=state;
    const ox=round(w/2), shade=light(0x161e41,0x405273,0x512e54);
    const mid=light(0x2a4268,0x7886a3,0x92566c),edge=light(0x5184a6,0xb6c1ca,0xfcac86);
    const glass=light(0x86edf2,0xdfedf4,0xffdb94);
    const dark=light(0x0d152c,0x35384c,0x382441);
    const signal=light(0xff785e,0xb95047,0xff5842);

    // Observation tower with an illuminated double deck.
    let x=ox+119;
    if(!(state.detail>1)&&x<w+12){
      const top=y-59;
      for(let j=0;j<39;j++){
        const s=1+floor(j*j/350);
        box(c,x-s,top+j,1+2*s,1,shade);dot(c,x-s,top+j,edge);
        if(s>1)dot(c,x-s+1,top+j,mid);
      }
      box(c,x,top-21,1,19,shade);
      for(let j=0;j<3;j++)box(c,x-1,top-15+j*3,3,2,signal);
      box(c,x-2,top-8,5,3,dark);
      for(let i=0;i<9;i++){
        const b=[4,8,10,9,8,7,5,4,3][i];
        box(c,x-b,top-6+i,b*2+1,1,[edge,mid,dark,glass,shade,dark,signal,mid,shade][i]);
        if(i===3)for(let k=-8;k<9;k+=3)dot(c,x+k,top-3,dark);
      }
      box(c,x-4,top+6,9,2,shade);box(c,x-3,top+7,7,1,edge);
      markers.push([x,top-21]);
    }

    // Construction crane. Hook, rear ballast and occupied cabin.
    x=ox-224;
    if(!(state.detail>1)&&x+53>0){
      const top=y-56;
      for(let j=0;j<6;j++){
        const yy=top+j*5;
        box(c,x-2,yy,1,5,shade);box(c,x+3,yy,1,5,shade);
        line(c,x-2,yy,x+3,yy+5,shade);
      }
      line(c,x-14,top,x,top-12,shade);line(c,x,top-12,x+35,top,shade);
      box(c,x,top-12,1,12,shade);
      for(let i=-15;i<43;i+=4)line(c,x+i,top-2,x+i+3,top,mid);
      box(c,x-15,top-3,62,1,edge);box(c,x-15,top,62,1,shade);
      box(c,x-15,top,8,4,mid);box(c,x+3,top,6,6,shade);box(c,x+4,top+1,4,3,glass);
      box(c,x+34,top,1,13,shade);box(c,x+32,top+12,5,3,mid);box(c,x+34,top+15,2,2,shade);
      markers.push([x,top-12],[x+46,top]);
    }
    // At small pixel scales two more districts come into view. Copper
    // roofs in the east, a pair of fluted towers in the west.
    x=ox+365;
    if(x-16<w){
      box(c,x,y-70,1,26,dark);
      for(let j=0;j<3;j++){
        const b=7+2*j, base=y-57+7*j;
        box(c,x-b+2,base,b*2-3,7,shade);
        for(let i=-b+3;i<b-1;i+=3)box(c,x+i,base+1,2,2,glass);
        for(let i=-b;i<=b;i++){
          const h=round(4*(1-abs(i)/b)**2)+(abs(i)===b);
          box(c,x+i,base-h-1,1,h+2,dark);dot(c,x+i,base-h-1,edge);
        }
      }
      markers.push([x,y-70]);
    }
    x=ox-365;
    if(x+35>0){
      for(const side of [-1,1]){
        const a=x+side*12,t=y-60+side*4;
        box(c,a-9,t,19,45,mid);box(c,a+5,t,5,45,shade);
        for(let i=-7;i<=7;i+=3)box(c,a+i,t+1,1,39,shade);
        for(let i=0;i<4;i++)box(c,a-9+i*2,t-i*2,19-i*4,2,i%2?edge:shade);
        box(c,a,t-12,1,6,mid);
        for(let i=-5;i<=5;i+=5)box(c,a+i,t+3,1,10,glass);
        markers.push([a,t-12]);
      }
      box(c,x-4,y-44,8,7,shade);box(c,x-4,y-43,8,2,glass);
    }
  }

  // Open a river valley through all three building layers. Keep the same
  // city on either bank, even when a window or an antenna used to be here.
  function river(back,c,front,state,light,seed,lights,snow){
    const {w,foot:y}=state;
    // Keep the 32:9 central stage clear even at the largest pixel scale.
    const x=round(w/2)+(w>=532?min(233,floor(w/2)-88):0);
    state.bridgeX=x;
    const rng=dice(seed+2271);
    const dark=light(0x080f28,0x243650,0x281b3a),steel=light(0x203967,0x526987,0x49365d);
    const face=light(0x3f6286,0x8c9fb4,0x885373),rim=light(0x7dc7d4,0xffdcb0,0xffb079);
    const lamp=lights?light(0xffcc79,0xffe6ba,0xffda86):face;
    const top=mix(rim,0xd7e9ff,snow*.74);
    const sky=light(0x233d69,0x9caec9,0xc86b81);
    const deck=i=>y-39+round(max(0,abs(i)-41)*.32);
    for(const layer of [back,c,front])layer.clearRect(x-69,y-76,139,76);
    state.markers=state.markers.filter(([u])=>abs(u-x)>69);
    state.panes=state.panes.filter(([u])=>u+1<x-69||u>x+69);
    // The hills and the far shore recede into an opening below the span.
    for(let i=-69;i<=69;i++){
      const h=round(33+abs(i)*.19+sin(i*.18)*2+rng(2));
      box(back,x+i,y-h,1,h,sky);
    }
    for(let i=-69;i<68;){
      const bw=min(70-i,3+rng(6)),h=26+rng(7)+floor(abs(i)*.13);
      const a=mix(sky,steel,.26+rng(35)/100);
      box(back,x+i,y-h,bw,h,a);
      if(rng(2))box(back,x+i+1,y-h-2,bw-2,2,a);
      for(let j=25;j<h-1;j+=3)dot(back,x+i+rng(bw),y-j,mix(a,lamp,.52));
      i+=bw+1;
    }
    const water=light(0x08203e,0x216d98,0x352654),shine=light(0x54d8ee,0x87e2ff,0xff9f74);
    box(c,x-69,y-26,139,2,steel);
    for(let j=0;j<20;j++){
      const base=mix(water,shine,.4*(1-j/20)**2);
      box(c,x-69,y-24+j,139,1,base);
      for(let k=0;k<8;k++)box(c,x-43+rng(81),y-24+j,1+rng(7),1,mix(base,shine,.12+rng(15)/100));
    }
    // Ripples stretch the reflected shore lights, alternating with dark,
    // broken reflections of the two lower piers.
    const ripples=[];
    for(let i=-40;i<=40;i+=8){
      const tint=i%16 ? lamp:shine;
      box(c,x+i-1,y-26,2,1,tint);
      const length=8+rng(12);
      for(let j=0;j<length;j++){
        if(rng(4)===0)continue;
        const pier=abs(i)===32;
        ripples.push([i+rng(3)-1,y-(pier?15:24)+j,1+rng(3),rng(20),
          hex(mix(water,pier?dark:tint,.89-j*.035))]);
      }
    }
    for(const dir of [-1,1]){
      // Receding stone quays and a ramp supported all the way to town.
      c.save();c.translate(x,y);c.scale(dir,1);
      for(let i=40;i<=69;i++){
        const base=min(-4,-23+round((i-40)*1.12));
        const h=deck(i)-y;
        box(c,i,base-5,1,5,dark);dot(c,i,base-5,face);
        if(i>46){
          box(c,i,h+3,1,base-3-h,steel);
          if(i%6===0)box(c,i,h+3,1,base-5-h,face);
          if(i%4<2)dot(c,i,base-2,face);
        }
      }
      // Elevated streets disappear between two rows of houses at each end.
      for(let i=0;i<2;i++){
        const u=56+i*7,h=33+10*i+rng(6);
        box(c,u,-h,7,h-4,steel);box(c,u,-h,7,1,top);box(c,u+5,-h+1,2,h-5,dark);
        for(let v=-h+3;v<-8;v+=4)box(c,u+2,v,2,2,rng(3)?face:lamp);
      }
      box(c,29,-39,7,21,dark);box(c,30,-39,3,21,face);
      box(c,28,-22,9,4,steel);box(c,27,-19,11,2,dark);
      box(c,28,-22,9,1,rim);box(c,29,-21,2,2,face);
      box(c,26,-17,13,1,mix(water,shine,.55));
      // A linked catenary, with the anchor cable terminating in the quay.
      if(!(state.detail>1))for(let i=0;i<=53;i++){
        const h=i<=32?46+round(15*(i/32)**2):61-round(26*((i-32)/21)**1.4);
        if(i%4===0)box(c,i,-h,1,h+deck(i)-y,face);
        dot(c,i,-h,dark);dot(c,i,-h-1,i%4===0?lamp:rim);
      }
      for(let i=0;i<=69;i++){
        const h=deck(i)-y;
        box(c,i,h,1,4,dark);dot(c,i,h,top);dot(c,i,h+1,i%8<3?lamp:face);
        if(i%2===0)dot(c,i,h+2,steel);
      }
      c.restore();
    }
    // Foreground steel towers and the houses that hide the ends of the ramps.
    for(const dir of [-1,1]){
      const a=x+dir*32;
      box(front,a-3,y-62,7,23,dark);box(front,a-2,y-61,5,22,steel);
      box(front,a-1,y-59,3,17,dark);box(front,a-3,y-60,1,21,face);
      for(let j=0;j<3;j++){
        const b=y-59+j*6;
        line(front,a-1,b,a+1,b+4,face);line(front,a+1,b,a-1,b+4,face);
        box(front,a-2,b+5,5,1,face);
      }
      box(front,a-4,y-62,9,2,face);box(front,a-4,y-62,9,1,top);
      box(front,a-1,y-65,3,3,steel);state.markers.push([a,y-65]);
      const u=x+(dir<0?-70:63);
      box(front,u,y-34,8,30,dark);box(front,u,y-34,8,1,top);
      box(front,u+1,y-32,6,26,steel);
      for(let j=0;j<6;j++)box(front,u+2,y-31+j*4,3,2,rng(3)?face:lamp);
    }
    state.river=(ctx,t)=>{
      for(const [u,v,len,k,col] of ripples){
        if(v>y-6)continue;
        const phase=t*2.7+k;
        ctx.globalAlpha=.56+.32*sin(phase);
        box(ctx,x+u+sin(phase*.56)*1.5,v,len,1,col);
      }
      ctx.globalAlpha=1;
      // The detailed bridge carries its own two lanes on the fine grid.
      if(state.detail>1)return;
      for(const [dir,phase,speed,color] of [[1,28,8,0xfdbc57],[-1,72,6,0x61d6d5],[1,118,8,0xe05b55]]){
        const u=dir*(floor(wrap(t*speed+phase,179))-76);
        if(abs(u)>67)continue;
        for(let i=-3;i<=3;i++){
          const a=u+i,b=deck(a);
          dot(ctx,x+a,b-1,i===3*dir?lamp:i===-3*dir?0xfb4638:color);
          if(abs(i)<3)dot(ctx,x+a,b-2,abs(i)===2?color:dark);
          if(abs(i)<2)dot(ctx,x+a,b-3,color);
        }
      }
    };
  }

  // Architectural rhythms and glazing from the original three-color clock
  // district, with new setbacks, water towers, antennae and glazed corners.
  function block(c,state,light,rng,x,w,h,near,day,dusk,lights,snow){
    const y=state.foot-h,style=rng(8),a=round(x+w/2);
    const row=near ? [
      [0x142954,0xbe7258,0x382e52],[0x10425a,0xd39869,0x294962],
      [0x362b5b,0xc17b90,0x4d3158],[0x1e3559,0xc68a77,0x373a58],
      [0x15244a,0xb36254,0x452a49],[0x103554,0x9297a3,0x384360]
    ] : [
      [0x1f3764,0xb2867b,0x59446a],[0x2d4372,0x8e8596,0x6a456b],
      [0x253460,0x9b7d82,0x4c446a],[0x333061,0xb9867a,0x74466a]
    ];
    const wall=light(...row[rng(row.length)]);
    const side=mix(wall,0x050e2b,near ? .49 : .27);
    const roof=mix(wall,light(0x7aacdf,0xffe6c6,0xffbe87),near ? .57 : .44);
    const glass=light(0x6aadd6,0xc4e4f8,0xffbc86);
    const rim=mix(roof,0xdff6ff,snow*.73);
    box(c,x,y,w,h,wall);box(c,x+w-2,y,2,h,side);box(c,x,y,w,1,rim);
    box(c,x,y+1,w-1,1,side);
    if(w>9&&style<2){
      for(let j=1;j<=2;j++){
        const hh=2*j,b=w-4*j;
        box(c,x+hh,y-j*4,b,4,wall);box(c,x+hh,y-j*4,b,1,rim);
        box(c,x+hh+b-2,y-j*4+1,2,3,side);dot(c,x+hh,y-j*4+1,roof);
      }
      box(c,a,y-13,1,6,roof);state.markers.push([a,y-13]);
    }else if(style===3&&w>=11){
      box(c,a-2,y-5,1,5,side);box(c,a+2,y-5,1,5,side);
      box(c,a-3,y-8,7,5,wall);box(c,a+2,y-8,2,5,side);
      box(c,a-3,y-7,1,4,roof);box(c,a-2,y-9,5,1,side);box(c,a-1,y-10,3,1,rim);
    }else if(style>=5){
      box(c,x+1,y-3,3,3,side);box(c,x+1,y-3,3,1,rim);
      box(c,x+w-3,y-5,1,5,roof);
      if(style===6)box(c,x+w-4,y-4,3,1,side);
    }
    const tall=near&&style===2,banks=style===4||style===7;
    const pitch=tall?5:banks?3:4,winH=tall?3:banks?1:2;
    const duskLight=clamp(1-day*.89+dusk*.56);
    const palette=[0xffad5a,0xffd277,0xff835e,0x9cdbfc,0xffba70,0xffdd9c];
    for(let j=y+2;j<state.foot-(near?8:16);j+=pitch){
      if(banks)box(c,x,j+1,w-2,1,side);
      for(let i=x+1;i+1<x+w-2;i+=3){
        const off=rng(3)===0?mix(wall,glass,.22):mix(wall,0x071429,.47);
        const on=mix(off,palette[rng(palette.length)],(.58+rng(40)/100)*(near?1:.73));
        const type=rng(10);
        let shade=type<3&&lights?mix(off,on,duskLight):off;
        if(day>.1&&(i+j+x)%9<=1)shade=mix(shade,glass,.38*day);
        box(c,i,j,2,winH,shade);
        if(near&&type===3)state.panes.push([i,j,winH,hex(on)]);
      }
    }
    if(!near)return;
    const ground=state.foot-4;
    box(c,x,ground-5,w,6,side);box(c,x,ground-6,w-1,1,roof);
    box(c,x+1,ground-4,3,5,light(0x0a1028,0x404257,0x171932));
    const shop=mix(side,light(0xffb564,0x74a7c4,0xffb375),lights ? .88 : .2);
    if(w>8)box(c,x+5,ground-4,w-7,3,shop);
    if(w>12)box(c,a+1,ground-4,1,4,side);
    if(style===4||style===5){
      const cloth=style===4?0xdb5e56:0x209490;
      box(c,x,ground-6,w,2,cloth);
      for(let i=x;i<x+w-1;i+=4)box(c,i,ground-6,2,2,light(0xf6b492,0xffdfad,0xffc875));
    }
  }

  function tree(c,rng,light,x,y,season,snow){
    const base=light(0x291e34,0x563444,0x43273f);
    box(c,x-1,y-14,2,15,base);box(c,x-2,y,4,1,base);
    for(const s of [-1,1])line(c,x,y-5,x+4*s,y-11,base);
    const foliage=[
      [0x19354c,0x225360,0x568078,0x7d9488,0xc1d4cf],
      [0x663b62,0x9b5577,0xd66a8a,0xff9fa9,0xffd8bf],
      [0x092936,0x0c4247,0x15615a,0x33816c,0x81ae7a],
      [0x562938,0x972d2b,0xb9431e,0xe87c32,0xffb933]
    ][season];
    const colors=foliage.map((color,i)=>light(mix(color,0x00182b,.42),color,mix(color,0x802545,.18)));
    for(const [dx,dy,r] of [[-4,-9,4],[4,-9,4],[0,-9,5],[-3,-13,4],[2,-13,4],[0,-15,3]]){
      for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++){
        if(sqrt(j*j+i*i)>r+(rng(16)-8)/11)continue;
        let col=colors[min(4,max(0,floor((1-j/r)*1.78-i/r*.58+rng(13)/10)))];
        if(j<-r*.56)col=mix(col,0xc9dcec,.85*snow);
        dot(c,x+dx+i,y+dy+j,col);
      }
    }
  }

  function buildTown(f,day,dusk,snow,season){
    const {w,h,seed}=f,foot=round(f.foot),lights=f.lights!==false;
    const state={w,foot,detail:f.detail,markers:[],panes:[],lamps:[],leaves:[]};
    const back=sheet(w,h),middle=sheet(w,h),front=sheet(w,h);
    const light=paint(day,dusk),ox=round(w/2);
    // Keep the hills subtle so the skyline has a strong silhouette.
    const mountain=[light(0x142752,0x93a4bd,0xb46784),light(0x122644,0x7387a5,0xa95174)];
    for(let i=0;i<2;i++)for(let x=0;x<w;x++){
      const d=x-ox, r=d+(seed%19);
      const hh=43-6*i+sin(r*.047+i*2)*4+cos(r*.021+i)*5+sin(r*.18+i)*1.7+sin(r*.62)*.7;
      box(back,x,foot-round(hh),1,round(hh),mountain[i]);
    }
    function district(key,kind){
      for(const direction of [1,-1]){
        const rng=dice(seed+key+direction*66041);
        for(let i=0;i<=w/2;){
          const bw=[3,6,9][kind]+rng([6,10,9][kind]);
          const x=ox+(direction===1?i:-i-bw);
          const dx=abs(x-ox+bw/2);
          i+=bw+rng(kind===1?4:2);
          // Keep the landmarks and the sunset readable between the peaks.
          if(kind===0){
            let height=27+rng(19);
            if(x<ox-92&&x>ox-146)height-=7;
            const y=foot-height;
            const wall=mix(light(0x162448,0x827791,0x7e4768),light(0x2d4374,0xb6a3a2,0xa45b79),rng(70)/100);
            box(back,x,y,bw,height,wall);
            if(rng(3))box(back,x+1,y-2,bw-2,2,wall);
            if(rng(2))box(back,x+bw-2,y-5,1,5,wall);
            const glass=mix(wall,light(0xf89787,0xffd8a2,0xfab87f),.54);
            for(let j=y+2;j<foot-15;j+=3)if(rng(2))dot(back,x+rng(bw),j,glass);
          }else{
            let height=kind===2?13+rng(18):22+rng(22);
            if(kind===1){
              if(abs(dx-61)<22)height+=8;
              if(dx<35)height-=5;
              if(abs(dx-119)<35||abs(dx-235)<48)height=min(30,height);
              if(abs(dx-298)<13)height+=10;
            }
            block(kind===2?front:middle,state,light,rng,x,bw,height,kind===2,day,dusk,lights,snow);
          }
        }
      }
    }
    district(1890,0);
    landmarks(back,state,light);
    district(7692,1);district(567,2);
    river(back,middle,front,state,light,seed,lights,snow);
    // Leading edge of the nearer buildings for rooftop visitors.
    const map=middle.getImageData(0,0,w,h).data;
    state.roofs=new Uint16Array(w);
    for(let x=0;x<w;x++){
      let i=max(0,foot-82);
      while(i<foot&&!map[4*(i*w+x)+3])i++;
      state.roofs[x]=i;
    }

    state.front=front.canvas;state.back=back.canvas;
    state.middle=middle.canvas;state.left=sheet(w,h);
    state.season=season;
    const lanes=ceil(w/98)+1;
    // At higher detail the promenade supplies its own trees, leaf fall and
    // pavement furniture. Perching birds still need the lantern anchors.
    if(f.detail>1){
      for(let i=-lanes;i<=lanes;i++){
        const x=ox+i*49+4;
        if(x>=0&&x<w)state.lamps.push({x,y:foot-19});
      }
      return state;
    }
    const street=sheet(w,h);
    box(street,0,foot-4,w,5,light(0x121a35,0x765251,0x271c36));
    box(street,0,foot-4,w,1,light(0x335273,0xf9b87f,0x995863));
    box(street,0,foot,w,1,light(0x233349,0xc48474,0x503044));
    for(let i=-lanes;i<=lanes;i++){
      const rng=dice(seed+700+i*983);
      const x=ox+i*49+4,top=foot-19;
      if(x<-35||x>w+35)continue;
      const pole=light(0x08122c,0x3e3442,0x171731);
      box(street,x-1,foot-4,3,3,pole);box(street,x,top+4,1,foot-top-6,pole);
      box(street,x+1,top+4,1,foot-top-8,light(0x42435a,0xa97158,0x8c4c57));
      box(street,x-2,top+1,5,5,pole);
      box(street,x-1,top,3,1,light(0x38526e,0x5a4d54,0x6d4a6b));
      box(street,x-1,top+2,3,3,lights?light(0xf49c42,0xd7b589,0xffaa57):0x7c6a69);
      if(lights){
        halo(street,x,top+3,10,0xff8737,(1-day)*.64+dusk*.23);
        box(street,x,top+2,1,3,light(0xfff8ac,0xfbdbb6,0xffea8c));
        halo(street,x,foot-1,7,0xfea345,.19*(1-day));
      }
      if(x>=0&&x<w)state.lamps.push({x,y:top});
      const plant=rng(6),tx=x+15+rng(19);
      if(plant&&abs(tx-state.bridgeX)>53){
        tree(street,rng,light,tx,foot-2,season,snow);
        if(season===1||season===3)state.leaves.push([tx,rng(50)]);
      }else{
        box(street,x+15,foot-7,10,1,pole);box(street,x+15,foot-5,10,1,pole);
        for(let j of [16,23])box(street,x+j,foot-7,1,6,pole);
      }
    }
    state.street=street.canvas;
    state.wheel=wheelPainter(ox-119,foot-39,light,lights);
    return state;
  }

  // The wheel's spindle and spokes move while the gondolas stay level.
  function wheelPainter(x,y,light,lights){
    const edge=light(0x528ccf,0xfcdbbe,0xffbd90), steel=light(0x273b63,0x495279,0x603452);
    const colors=lights?[light(0xffad6b,0xe27762,0xffc772),light(0x70dae3,0x6593b1,0x7cdeec),
      light(0xff72b7,0xb94f70,0xff8882)]:[steel,steel,steel];
    return (c,t)=>{
      if(x< -22)return;
      const angle=t*.082;
      for(let j=0;j<132;j++){
        const a=tau*j/132;
        dot(c,x+cos(a)*18,y+sin(a)*18,edge);
        dot(c,x+cos(a)*17,y+sin(a)*17,steel);
        if(j%6===0)dot(c,x+cos(a)*18,y+sin(a)*18,colors[0]);
      }
      for(let j=0;j<12;j++){
        const a=tau*j/12+angle;
        const u=x+round(cos(a)*18),v=y+round(sin(a)*18);
        line(c,x,y,u,v,steel);
        box(c,u-1,v,3,3,steel);box(c,u-1,v+1,3,1,colors[j%3]);
      }
      for(let dir of [-1,1]){
        line(c,x,y,x+dir*11,y+25,steel);
        line(c,x+1,y,x+1+dir*11,y+25,steel);
      }
      box(c,x-1,y-1,3,3,edge);dot(c,x,y,colors[2]);
    };
  }

  function streetLights(f,city){
    const c=city.left,{foot,w,season}=city;
    c.clearRect(0,0,w,f.h);
    c.drawImage(city.middle,0,0);
    city.river(c,f.t);
    c.drawImage(city.front,0,0);
    if(f.lights!==false){
      const lights=clamp(1-f.day*.86+f.dusk*.45);
      for(const [x,y,h,on] of city.panes){
        const k=wrap(f.t+x*12.23+y*19.35,36);
        if(k<9){
          c.globalAlpha=lights*fade(min(k,9-k));
          box(c,x,y,2,h,on);
        }
      }
      c.globalAlpha=1;
      for(const [x,y] of city.markers){
        const k=max(0,sin(f.t*3.1+x))**6*lights;
        if(k>.02)halo(c,x,y,4,0xff4647,k*.75);
        dot(c,x,y,mix(0x9b4a58,0xffb541,k));
      }
    }
    if(!(f.detail>1))c.drawImage(city.street,0,0);
    for(const [x,offset] of city.leaves){
      for(let i=0;i<5;i++){
        const wave=offset+i*2.76;
        const u=wrap(f.t*.24+wave,1);
        const dx=cos(wave)*6+sin(u*8+wave)*3+f.wind*u*.3;
        dot(c,x+dx,foot-13+u*12,season===1?0xffb8cd:0xff9e4b);
      }
    }
  }

  // Hand-shaped stepped cloud banks. Every sprite has a different outline
  // and a second bank of shaded lobes. Composite over the actual sky only.
  function puff(seed,width,height,streak,light,overcast){
    const c=sheet(width,height),rng=dice(seed);
    const cap=mix(light(0x465888,0xfffcf6,0xffb9a2),light(0x354061,0x8999b1,0x8b7f9a),overcast);
    const body=mix(light(0x293d68,0xbfdff7,0xb56689),light(0x1d2b45,0x5d748f,0x665a77),overcast);
    const low=mix(light(0x16294a,0x82b6dc,0x895077),light(0x121d38,0x405675,0x423e60),overcast);
    const edge=mix(light(0x5e72a0,0xe6f4ff,0xffd597),light(0x4c5568,0x99a9b5,0xa194a6),overcast);
    const base=round(height*.79),rim=round(width*.09);
    if(streak){
      const offset=round(width*.14);
      for(let j=0;j<7;j++){
        const s=rng(ceil(width*.4)), dx=rng(2*offset);
        const row=base-rng(6);
        box(c,offset+dx,row,round(width*.32)+s,1+rng(2),j<4?body:cap);
      }
      box(c,0,base,width*.7,1,edge);box(c,width*.3,base+2,width*.4,1,edge);
      return c.canvas;
    }
    const lobe=(cx,cy,rx,ry,hi,lo)=>{
      for(let y=-ry;y<=ry;y++){
        const b=round(rx*sqrt(1-(y/ry)**2));
        if(b>0)box(c,cx-b,cy+y,2*b+1,1,y<-.45*ry?hi:lo);
      }
    };
    box(c,rim,base-3,width-2*rim,4,body);
    for(let i=0;i<8;i++){
      const n=(i+.5)/8;
      const h=max(3,round(height*(.25+.5*sin(n*PI))*(.5+rng(49)/100)));
      const r=round(width*(.07+rng(9)/100)),v=ceil(h*.5);
      const x=round(rim+(width-2*rim)*n);
      lobe(x,base-v,min(r,x,width-x-1),v,cap,mix(cap,body,.38));
    }
    for(let i=0;i<8;i++){
      const n=(i+.5)/8;
      const x=round(rim+(width-2*rim)*n),v=max(2,round(height*(.06+rng(16)/100)));
      const r=round(width*(.06+rng(12)/100));
      lobe(x,base-v+1,min(r,x,width-x-1),v,body,mix(body,low,.5));
    }
    box(c,rim,base,width-rim*2,2,low);
    box(c,rim,base+1,width*(.33+rng(25)/100),1,edge);
    box(c,1,base,width*.15,1,edge);
    box(c,width*.29,base+3,width*.44,1,mix(low,edge,.57));
    return c.canvas;
  }

  function buildSky(f,day,dusk,veil,storm) {
    const {w,h,seed}=f, y=f.foot-35, surface=sheet(w,h), light=paint(day,dusk);
    const band=(n,d,z,g)=>{
      const base=light(n,d,z);
      return mix(mix(base,mix(0x0d152a,g,day+.29*dusk),veil),0x071429,storm*.36);
    };
    const gradient=surface.createLinearGradient(0,0,0,y);
    [
      [0,0x030615,0x10385e,0x0b193e,0x253550],
      [.32,0x080f26,0x245d92,0x38376c,0x485c7b],
      [.54,0x0d1832,0x428ac1,0x844c82,0x687b8f],
      [.7,0x152656,0x78b8da,0xdc6875,0x8498a7],
      [.89,0x2b4978,0xc0e2e8,0xffb06c,0xb9c2c7],
      [1,0x60517d,0xffebce,0xffdb94,0xddd2bb]
    ].forEach(([k,...colors])=>gradient.addColorStop(k,hex(band(...colors))));
    box(surface,0,0,w,h,gradient);
    const stars=[],banks=[],rng=dice(seed+237048);
    for(let j=0;j<round(y*w/300);j++)stars.push([rng(w),rng(y-20),.24+rng(58)*.01,rng(23)===0]);
    // Different layer periods avoid a repeated tile pattern on 32:9.
    for(let i=0;i<4;i++){
      const step=[47,79,64,92][i], period=ceil((w+218)/step)*step;
      for(let k=0;k<period;k+=step){
        const width=[38,60,78,101][i]+rng([37,62,70,88][i]);
        const height=[12,18,26,34][i]+rng([1,13,16,19][i]);
        const x=k+rng(step*.55),v=round((.13+rng(77)/100)*y)-round(height*.72);
        const sprite=puff(rng(750000)+3,width,height,i===0,light,veil);
        const rate=[.43,.68,.94,1.31][i]*(.95+rng(14)/100);
        banks.push({sprite,x,v,rate,period,layer:i,phase:rng(100)*.01});
      }
    }
    return {image:surface.canvas,stars,banks};
  }

  function drawMoon(c,x,y,phase,light){
    const dx=sin(tau*phase),dz=cos(tau*phase);
    halo(c,x,y,31,0x89bfff,.31*(1-dz));
    const crater=(u,v,a,b,r)=> (u-a)**2+(v-b)**2<r;
    for(let v=-10;v<=10;v++)for(let u=-10;u<=10;u++){
      const r=u*u+v*v;
      if(r>107)continue;
      const shade=crater(u,v,-4,-4,6)||crater(u,v,4,3,7)||crater(u,v,-4,6,3)||crater(u,v,6,-3,4);
      const lit=mix(0xf4faff,0x86b9e8,r*.006+(shade ? .37 : 0));
      const night=light(0x162540,0x5184ac,0x645481);
      dot(c,x+u,y+v,mix(night,lit,.5+dx*u-dz*sqrt(107-r)));
    }
  }

  function paintSun(c,x,y,day,dusk,veil){
    halo(c,x,y,105,0xffb65d,(1-.9*veil)*(.18+.4*dusk));
    halo(c,x,y,47,0xffd680,(1-.75*veil)*.65);
    halo(c,x,y,22,0xfff8b4,.65);
    for(let j=-13;j<=13;j++){
      const b=floor(sqrt(177-j*j));
      const a=clamp(.17+.37*dusk+j*.037);
      const color=mix(0xffffd4,0xffb34f,a);
      box(c,x-b,y+j,b*2+1,1,mix(color,0xff7c51,dusk*(j===8||j===11 ? .83 : 0)));
    }
  }

  function bolt(c,seed,sx,sy,destination,opacity){
    const rng=dice(seed);
    let x=sx;
    c.globalAlpha=opacity;
    for(let y=sy;y<destination;y+=5){
      const rx=x+rng(11)-5;
      line(c,x,y,rx,y+5,0xfff9ff);
      if(rng(4)===1){
        const dir=rng(2)?-1:1;
        let bx=x;
        for(let i=0;i<4;i++){
          const dx=dir*(1+rng(4));
          line(c,bx,y+i*3,bx+dx,y+i*3+3,0xbfd5fc);
          bx+=dx;
        }
      }
      x=rx;
    }
    c.globalAlpha=1;
  }
  function clouds(c,f,sky,offset,veil){
    const {w,t,cover,storm,foot}=f;
    const opacity=[.46*fade(cover*7)*(1-veil),.69*fade((cover-.1)*2.1),
      .7*fade((cover-.29)*1.58),.56*veil];
    // Choose only one bank per short storm cycle. Localized luminance
    // avoids a full-screen flash. Some cycles only light the cloud.
    const strike=floor(t/9.3),rng=dice(strike*4577+f.seed);
    const pick=rng(sky.banks.length),j=wrap(t,9.3)-.7-rng(360)*.01;
    const power=storm*max(0,1.0-abs(j)*11,.72-abs(j-.18)*8);
    const lit=storm*max(0,1-abs(j+1)*1.7,.64-abs(j-.7)*2,power);
    const smoothing=c.imageSmoothingEnabled;
    c.imageSmoothingEnabled=true;
    for(let k=0;k<sky.banks.length;k++){
      const b=sky.banks[k],a=opacity[b.layer];
      let x=wrap(b.x+offset*b.rate+202,b.period)-202;
      if(a<=.001||x>w||x+b.sprite.width<0)continue;
      c.globalAlpha=a*(.8+.2*b.phase);
      c.drawImage(b.sprite,x,b.v);
    }
    c.globalAlpha=1;c.imageSmoothingEnabled=smoothing;
    if(lit>0)for(let k=0;k<sky.banks.length;k++){
      // Use the same coordinates and wrap period as the cloud itself. Keep
      // the selected bolt under the same bank throughout its two pulses.
      const b=sky.banks[(pick+k)%sky.banks.length];
      if(b.layer<1||opacity[b.layer]<.12)continue;
      const x=round(wrap(b.x+(offset-j*f.wind*.13)*b.rate+202,b.period)-202+b.sprite.width*.5);
      const y=round(b.v+b.sprite.height*.74);
      if(x<15||x>w-15||y<14||y>foot-62)continue;
      halo(c,x+round(12*sin(j*6)),y,47,0xb9baff,lit*.72);
      if(power>.01&&rng(3)!==0){
        halo(c,x,y,24,0xffffff,power*.85);
        bolt(c,strike+f.seed,x,y,foot-24,power);
      }
      break;
    }
  }

  const cache={last:0,offset:0};
  // The sky drifts every frame but the gradients depend only on the light.
  // One transparent surface per effect, at the same resolution as the art.
  function drawSun(c,f,veil){
    const {day,dusk}=f,d=f.detail||1;
    const key=[d,round(day*128),round(dusk*128),round(veil*128)].join('/');
    if(cache.sunKey!==key){
      if(cache.sun?.canvas.width!==211*d)cache.sun=sheet(211*d,211*d);
      const g=cache.sun;
      g.setTransform(d,0,0,d,0,0);
      g.clearRect(0,0,211,211);
      g.globalAlpha=1-.5*veil;
      paintSun(g,105,105,day,dusk,veil);
      cache.sunKey=key;
    }
    c.drawImage(cache.sun.canvas,round(f.sunX)-105,round(f.sunY)-105,211,211);
  }
  function clockShade(c,f,opacity){
    if(opacity<=0)return;
    const d=f.detail||1;
    if(cache.shade?.width!==268*d){
      const g=sheet(268*d,164*d);
      g.setTransform(1.63*d,0,0,d,134*d,82*d);
      const tint=g.createRadialGradient(0,0,8,0,0,81);
      tint.addColorStop(0,"#06163088");tint.addColorStop(.52,"#06163075");tint.addColorStop(1,"#06163000");
      box(g,-82,-82,164,164,tint);
      cache.shade=g.canvas;
    }
    c.save();
    c.globalAlpha=opacity*clamp(.38+.55*f.day+.24*f.dusk);
    c.drawImage(cache.shade,f.cx-134,f.top-64,268,164);
    c.restore();
  }
  function draw(f){
    const {ctx:c,w,h,day,dusk,t,seed,foot}=f;
    const season=f.season===false?2:floor(((f.date.getMonth()+1)%12)/3);
    const veil=max(fade((f.cover-.46)/.51),f.storm*.95);
    const climate=[w,h,foot,seed,f.detail,round(day*64),round(dusk*64)];
    // Cloud shadows cool and dim the city during a storm.
    const diffuse=1-.19*veil-.22*f.storm;
    const skyline=climate.concat(season,f.lights!==false,round(f.snow*16),round(diffuse*20)).join("/");
    if(cache.skyline!==skyline){
      cache.city=buildTown(f,day*diffuse,dusk*diffuse,f.snow,season);cache.skyline=skyline;
    }
    const weather=climate.concat(round(veil*28),round(f.storm*18)).join("/");
    if(cache.weather!==weather){
      cache.sky=buildSky(f,day,dusk,veil,f.storm);cache.weather=weather;
    }
    const {city,sky}=cache;
    const dt=min(.25,max(0,t-cache.last));
    cache.offset+=dt*max(-8,min(8,f.wind*.13));
    cache.last=t;
    c.save();c.globalAlpha=1;c.imageSmoothingEnabled=false;
    c.drawImage(sky.image,0,0);
    const twilight=(1-veil)*(1-day)*(1-dusk*.47);
    if(twilight>.015)for(const [x,y,a,sparkle] of sky.stars){
      c.globalAlpha=twilight*clamp(a+.16*cos(t*1.41+x));
      if(sparkle){box(c,x-1,y,3,1,0xa5c7f7);box(c,x,y-1,1,3,0xa5c7f7)}
      dot(c,x,y,0xe0f3ff);
    }
    c.globalAlpha=1;
    if(f.celestial!==false){
      if(Number.isFinite(f.moonX)&&Number.isFinite(f.moonY)&&f.moonY<foot&&f.moonPhase>=0){
        c.globalAlpha=(1-.85*day)*(1-.3*veil);
        drawMoon(c,round(f.moonX),round(f.moonY),f.moonPhase,paint(day,dusk));
      }
      if(Number.isFinite(f.sunX)&&Number.isFinite(f.sunY)&&f.sunY<foot){
        c.globalAlpha=1;
        drawSun(c,f,veil);
      }
      c.globalAlpha=1;
    }
    if(f.cover>0||f.storm>0)clouds(c,f,sky,cache.offset,veil);
    f.bridgeX=city.bridgeX;
    if(f.detail>1)window.WCHarbor?.sky(f,sky,cache.offset,veil);
    c.drawImage(city.back,0,0);
    if(f.detail>1)window.WCHarbor.landmarks(f,city);
    else city.wheel(c,t);
    streetLights(f,city);
    cache.f=f;
    // Rooftop scenes place their actors behind the entire near shore.
    // Defer this pass so there is no stationary copy beneath a shaken one.
    if(!f.hideFront)near(c,f,city);
    c.restore();
  }

  function near(c,f,city,dx=0,dy=0,opacity=1){
    c.save();
    c.imageSmoothingEnabled=false;
    c.translate(dx,dy);
    // Extend the terminal columns during the three-pixel impacts. Otherwise
    // the sky peeks through the edge of the city for a single frame.
    if(dx){
      const edge=dx>0?0:f.w-1;
      c.drawImage(city.left.canvas,edge,0,1,f.h,dx>0?-dx:f.w,0,abs(dx),f.h);
    }
    if(dy<0)c.drawImage(city.left.canvas,0,f.foot-1,f.w,1,0,f.foot,f.w,-dy);
    c.drawImage(city.left.canvas,0,0);
    if(f.detail>1){
      window.WCHarbor?.river(f,city);
      window.WCDistrict?.draw(f,city);
    }
    c.restore();
    clockShade(c,f,opacity);
  }
  window.WCCity={
    draw,
    get lamps(){return cache.city?.lamps || []},
    roof(x){
      const city=cache.city;
      return city?.roofs[round(x)] ?? city?.foot ?? 0;
    },
    foreground(ctx,dx,dy,opacity){
      const f=cache.f;
      if(!cache.city)return;
      near(ctx,f,cache.city,dx,dy,opacity);
    }
  };
})();
