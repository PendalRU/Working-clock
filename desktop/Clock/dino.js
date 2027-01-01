// The little green rooftop dinosaur, on the fine River District pixel grid.
// Poses and the foot clock are the same as the original 68 × 33 visitor.
(() => {
  'use strict';
  const {min,max,round,abs,sqrt}=Math;
  const outline=0x1e283f,deep=0x145057,dark=0x157359,green=0x27a95c,
        leaf=0x62c949,lime=0x96e359,light=0xc6f783,cream=0xffefaf;
  const atlas=new Map();
  function sprite(id,w,h,paint){
    if(atlas.has(id))return atlas.get(id);
    const canvas=document.createElement('canvas');
    canvas.width=w;canvas.height=h;
    const ctx=canvas.getContext('2d'),im=ctx.createImageData(w,h);
    const art=new Uint32Array(w*h);
    function box(col,x,y,s,t){
      for(let j=max(0,y);j<min(h,y+t);j++)art.fill(col,j*w+max(0,x),j*w+min(w,x+s));
    }
    function oval(col,x,y,rx,ry){
      for(let j=-ry;j<=ry;j++){
        const r=round(rx*sqrt(1-j*j/(ry+.35)**2));
        box(col,x-r,y+j,2*r+1,1);
      }
    }
    function poly(col,...points){
      const ys=points.filter((_,k)=>k%2);
      for(let j=min(...ys);j<max(...ys);j++){
        const row=[];
        for(let i=0,k=points.length-2;i<points.length;k=i,i+=2){
          const a=points[i+1],b=points[k+1];
          if((a>j)!==(b>j))row.push(round(points[i]+(points[k]-points[i])*(j+.5-a)/(b-a)));
        }
        row.sort((a,b)=>a-b);
        for(let i=0;i<row.length;i+=2)box(col,row[i],j,row[i+1]-row[i],1);
      }
    }
    function line(col,x,y,r,b,thick=2){
      const n=max(1,abs(r-x),abs(b-y));
      for(let i=0;i<=n;i++)box(col,round(x+(r-x)*i/n),round(y+(b-y)*i/n),thick,thick);
    }
    paint(oval,poly,line,box);
    // Ink outside the silhouette only. Transparent holes between the toes,
    // the tiny arms and the call marks never pick up the sky colour.
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
      const k=j*w+i;
      let rgb=art[k];
      if(!rgb){
        if((i>1&&art[k-2])||(i<w-2&&art[k+2])||art[k-2*w]||art[k+2*w]||
           (i>0&&(art[k-1]||art[k-w-1]||art[k+w-1]))||
           (i<w-1&&(art[k+1]||art[k-w+1]||art[k+w+1]))||art[k+w]||art[k-w])
          rgb=outline;
        else continue;
      }
      im.data[4*k]=rgb>>16;im.data[4*k+1]=rgb>>8&255;
      im.data[4*k+2]=rgb&255;im.data[4*k+3]=255;
    }
    ctx.putImageData(im,0,0);
    if(atlas.size===80)atlas.delete(atlas.keys().next().value);
    atlas.set(id,canvas);
    return canvas;
  }
  const tails=[56,52,48,32,40,56,52,36,36,52],jaws=[0,8,20,20,8,0,0,12,20,4];
  function body(pose){
    return sprite(pose,272,132,(oval,poly,line,box)=>{
      const t=tails[pose],jaw=jaws[pose],reach=round(jaw/4);
      // The tip lifts on both calls. Amber spines grow out of the green ridge.
      for(let i=2;i<88;i++){
        const u=min(1,(i-2)/56),top=round(67-(67-t)*(1-u)**1.45);
        const h=round(3+33*(i-2)/85);
        box(deep,i,top,1,h);box(dark,i,top,1,round(h*.84));
        box(green,i,top,1,round(h*.50));box(leaf,i,top,1,round(h*.22));
      }
      for(const [x,y,z] of [[48,69,14],[69,69,20],[91,62,20],[113,58,21],[128,49,21],[139,36,15]]){
        poly(0x632840,x-9,y+5,x-6,y-z+4,x-2,y-z,x+2,y-z+2,x+15,y+2,x+12,y+8);
        poly(0xe84e38,x-7,y+3,x-3,y-z+3,x,y-z+3,x+12,y+3);
        poly(0xff9437,x-6,y+1,x-3,y-z+3,x,y-z+3,x+4,y-6);
        line(0xffcc64,x-3,y-z+4,x-5,y-6);
      }
      // Torso, ribs and the curved apricot-coloured bib.
      oval(deep,117,90,54,31);oval(dark,115,88,53,30);
      oval(green,115,85,50,28);
      poly(green,84,70,111,58,127,53,141,25,174,22,191,54,181,82,150,106,108,102);
      poly(leaf,66,75,78,67,92,63,113,59,126,54,136,35,162,28,139,62,117,68,91,69);
      poly(0xe78240,92,107,115,104,133,91,152,59,174,47,191,51,186,75,172,90,153,109,137,117,118,117);
      poly(0xffbb4e,107,106,132,97,153,62,175,48,188,51,183,74,164,94,141,113,126,117);
      poly(cream,131,103,155,70,177,49,188,51,179,73,154,96);
      for(const [x,y,u,v] of [[126,105,143,113],[136,95,156,102],[146,84,166,91],[155,73,176,79],[162,61,184,68]]){
        line(0xd98943,x,y,u,v);line(0xffdc77,x+2,y-2,u,v-2);
      }
      for(const [x,y,r] of [[39,73,3],[53,77,2],[77,74,4],[87,73,3],[94,78,2],[101,72,4],
                          [114,75,3],[121,71,2],[128,79,3],[136,68,3],[119,87,2],[128,59,2]]){
        oval(dark,x,y+2,r,r);oval(0x79da65,x,y,r,r-1);
        line(light,x-1,y-r+1,x+1,y-r+1,1);
      }
      // Short reaching arm, two folded fingers and small ivory claws.
      const hand=81-reach;
      oval(dark,157,77,12,9);
      poly(deep,154,71,169,70,181,hand-3,193,hand-3,202,hand+2,204,hand+11,199,hand+13,190,hand+5,171,hand+6,157,83);
      poly(green,151,73,166,69,181,hand-4,195,hand-5,201,hand+1,202,hand+8,193,hand+3,172,hand+3,154,81);
      poly(leaf,151,72,159,68,168,69,181,hand-4,194,hand-5,199,hand,179,hand,163,76);
      line(lime,157,70,164,70);
      line(lime,183,hand-4,192,hand-4);
      line(dark,190,hand+2,194,hand+8,3);
      poly(cream,193,hand+5,197,hand+4,197,hand+11);
      poly(cream,198,hand+6,203,hand+4,204,hand+12);

      // The neck is continuous with the cheek. The broad raised brow, big
      // cream eye, round green snout and spotted cheek keep his expression.
      poly(green,125,62,137,35,151,16,182,21,181,44,154,56);
      poly(leaf,131,57,144,21,163,9,180,20,174,41,154,51);
      oval(green,174,29,34,25);
      oval(leaf,174,26,32,24);
      poly(leaf,151,20,161,7,171,3,200,2,209,6,216,17,200,30);
      poly(lime,145,22,155,10,170,3,200,2,210,8,182,7,161,13);
      line(light,158,10,170,5,3);line(light,170,5,188,4);
      oval(light,151,19,4,2);
      for(const [x,y] of [[148,32],[155,27],[159,35],[152,40],[165,31]]){
        oval(green,x,y,2,2);box(lime,x-1,y-2,3,1);
      }
      oval(0xffa34f,169,40,6,3);line(0xffdd78,167,39,170,39,1);
      const bottom=56+jaw;
      poly(0x823345,177,40,236,39,234,bottom-5,222,bottom,185,54);
      poly(0x4c243a,182,40,234,41,228,bottom-6,205,51,183,51);
      if(jaw){
        poly(0xdb4663,186,49,196,47,205,49,211,52,224,bottom-11,226,bottom-6,194,53);
        line(0xff9a86,193,48,201,49);
      }
      for(let i=0;i<4;i++){
        const u=193+i*12,h=48+min(5,round(jaw*.3))-(i%2);
        poly(0xf7ba65,u,41,u+9,41,u+5,h+1);
        poly(0xfff9cd,u+1,41,u+8,41,u+4,h);
      }
      poly(0xdd8a47,178,42,183,46,203,48+round(jaw*.53),232,bottom-10,237,bottom-10,235,bottom-4,228,bottom,213,bottom-1,185,56);
      poly(0xffd76c,180,44,197,49+round(jaw*.40),225,bottom-9,236,bottom-10,232,bottom-5,223,bottom-3,208,bottom-6,185,53);
      line(cream,196,49+round(jaw*.39),220,bottom-8,3);
      line(cream,219,bottom-8,234,bottom-9,3);
      poly(dark,182,27,205,16,233,18,241,22,245,35,243,41,236,44,190,43,186,45,177,39);
      poly(green,187,21,211,15,234,18,241,23,244,34,240,40,192,40,185,42,179,38);
      poly(leaf,191,15,212,15,234,17,241,23,242,31,213,34,184,31);
      poly(lime,205,16,213,14,235,17,240,21,234,20,216,19);
      line(light,218,16,231,18,2);
      oval(dark,235,29,4,3);oval(deep,236,28,3,2);
      line(lime,230,25,235,24,2);
      line(dark,177,40,187,45,2);line(dark,176,41,179,37);
      if(pose===5){
        line(dark,172,27,182,23,3);line(deep,182,23,194,26,3);
        line(lime,172,30,182,27,2);
      }else{
        oval(green,183,24,15,15);oval(deep,184,23,13,14);
        oval(0xffdb91,184,24,11,13);oval(0xfffbe0,185,22,10,11);
        oval(outline,189,23,6,10);oval(0x3e4860,190,29,3,2);
        oval(0xffffff,187,17,2,2);
        line(0xffffff,191,25,192,25,1);
      }
      if(jaw>=12){
        for(const s of [-1,0,1]){
          const y=49+s*13;
          line(0xff9836,253,y,267,y+s*10,3);line(0xfff4a8,253,y,267,y+s*10,2);
        }
      }
    });
  }
  // The foot stays planted in world space throughout the stance phase.
  // Only the opposite leg swings, bending the knee as the heel lifts.
  function leg(back,delta,height){
    const id='leg/'+Number(back)+'/'+delta+'/'+height;
    return sprite(id,88,84,(oval,poly,line,box)=>{
      const ankle=36+4*delta,bottom=height-2,knee=46+2*delta;
      const shade=back?deep:dark,skin=back?dark:green,bright=back?green:leaf;
      poly(shade,23,18,knee+10,23,ankle+6,bottom-9,ankle-10,bottom-6,ankle-11,bottom-18);
      poly(skin,34,21,knee+8,22,ankle+4,bottom-8,ankle-4,bottom-11);
      line(bright,knee+6,26,ankle+3,bottom-11,3);
      oval(shade,38,19,19,17);oval(skin,39,16,18,14);
      oval(bright,44,13,10,7);
      oval(skin,knee,27,11,10);oval(bright,knee+2,25,9,7);
      line(shade,knee-9,30,knee,33);
      if(!back){
        oval(lime,47,11,4,2);oval(lime,knee+5,24,3,2);
        oval(leaf,31,16,3,3);oval(leaf,28,23,2,2);
      }
      poly(shade,ankle-10,bottom-15,ankle+6,bottom-15,ankle+17,bottom-10,ankle+20,bottom-3,
           ankle+17,bottom,ankle-8,bottom,ankle-12,bottom-4);
      poly(skin,ankle-9,bottom-13,ankle+6,bottom-13,ankle+15,bottom-9,ankle+18,bottom-5,
           ankle-9,bottom-5);
      for(const j of [1,9,17]){
        const i=ankle+j;oval(shade,i,bottom-7,5,5);
        poly(back?0xe4a754:cream,i-1,bottom-10,i+2,bottom-10,i+6,bottom-5,i+7,bottom-3,i-2,bottom-3);
      }
    });
  }
  function draw(f,x,y,ground,dir,pose,step,shift,lift){
    const c=f.ctx,d=f.detail||4;
    c.save();c.imageSmoothingEnabled=false;
    c.translate(x+(dir<0?1:0),y-4);c.scale((dir<0?-1:1)/d,1/d);
    const put=(img,u,v)=>c.drawImage(img,u*d,v*d,img.width*d/4,img.height*d/4);
    function foot(i){
      const swing=i!==(step&1);
      const delta=(swing?1:-1)*(round(shift*8)-4);
      const h=4*(ground-y+17-(swing?round(5*lift):0));
      put(leg(!!i,delta,h),-9+(i?-4:-14),17);
    }
    foot(1);
    put(body(pose),-37,0);
    foot(0);
    c.restore();
  }
  window.WCDino={draw};
})();
