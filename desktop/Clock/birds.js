// Three local species. The same poses are used at a lamp, on the ground
// and on a segment. All coordinates anchor at the feet for a clean landing.
(() => {
  'use strict';
  const {min,max,abs,round,floor,ceil,sqrt}=Math;
  const styles=[
    // shadow, coverts, primary, bright edge, crown, throat, breast, belly, beak, legs
    ['#172341','#285587','#3685c1','#87e3f7','#258ad4','#fffbe0','#ffd73f','#fff09e','#f6ac44','#935340'],
    ['#342335','#6e4140','#985d45','#d18b53','#9f6849','#ff7928','#f1ae4e','#ffebbc','#f9b251','#853e35'],
    ['#17243a','#45456a','#737eaa','#afbada','#59618b','#50b9aa','#9a8dba','#d1d2dd','#ffb18e','#e66b66']
  ];
  const atlas=new Map();
  function nib(c){
    const r=(x,y,w,h,ink)=>{c.fillStyle=ink;c.fillRect(round(x),round(y),w,h)};
    function stroke(x,y,u,v,ink){
      const n=max(1,abs(u-x),abs(v-y));
      for(let j=0;j<=n;j++)r(x+(u-x)*j/n,y+(v-y)*j/n,1,1,ink)
    }
    function oval(x,y,a,b,ink){
      for(let v=-b;v<=b;v++){
        const w=floor((a+.38)*sqrt(1-v*v/((b+.2)**2)));
        r(x-w,y+v,1+2*w,1,ink)
      }
    }
    function patch(points,ink){
      const y=points.filter((_,i)=>i&1),end=max(...y);
      for(let j=min(...y);j<end;j++){
        const cross=[];
        for(let i=0,k=points.length-2;i<points.length;k=i,i+=2){
          const a=points[i+1],b=points[k+1];
          if((a>j)!==(b>j))cross.push(points[i]+(j-a)*(points[k]-points[i])/(b-a))
        }
        cross.sort((a,b)=>a-b);
        for(let i=1;i<cross.length;i+=2){
          const x=round(cross[i-1]);
          r(x,j,1+round(cross[i])-x,1,ink)
        }
      }
    }
    return {r,stroke,oval,patch}
  }
  function swift(b,n){
    const {r,stroke,oval,patch}=b;
    const dark='#243053',light='#626790',accent='#ffddad';
    const h=(3-n)*3;
    patch([-3,1,-7,h*.52|0,-6,h,-3,round(h*.6),2,0],light);
    patch([-10,-3,-5,-1,6,-1,11,0,3,2,-6,2,-10,4,-8,0],dark);
    oval(5,-1,3,2,dark);r(3,1,4,1,accent);
    patch([3,1,-1,h*.64|0,-11,h,-5,h*.55|0,-2,1],dark);
    stroke(-10,h,-2,round(h*.59),light);
    r(1,0,3,1,light);r(6,-2,1,1,accent)
  }
  function songbird(b,k,pose){
    const {r,stroke,oval,patch}=b;
    const [ink,shade,coat,rim,cap,bib,chest,belly,beak,foot]=styles[k];
    const flying=pose<8,peck=pose>=12?pose===13?2:1:0;
    const bob=pose===9?1:pose===10?-1:0;
    const y=flying?-11:peck?-9:-11+bob-(k===2?2:0);
    const big=k===2?1:0;
    // The tips lead the upstroke and trail the downstroke.
    function wing(far){
      const dy=[-11,-17,-10,1,10,14,7,-4][pose];
      const tx=[-16,-11,-7,-13,-10,-6,-12,-18][pose]+(far?6:0);
      const a=far?4:1,j=y+(far?-2:0);
      const ty=j+dy+(far?-2:0),up=dy<=0?-1:1;
      const elbow=round(j+dy*.70);
      patch([a+4,j-1,a+2,elbow,tx,ty,tx+2,ty-4*up,a-8,j+3,a-2,j+4],ink);
      patch([a+3,j,a+1,elbow,tx+2,ty-up,tx+4,ty-4*up,a-7,j+1,a-2,j+3],far?shade:coat);
      stroke(a+1,elbow,tx+2,ty-up,far?coat:rim);
      for(let i=0;i<3;i++){
        const x=tx+i*2,v=ty-3*i*up;
        stroke(x,v,a-5,round(j+(dy*.5-i*up)*.6),ink);
        stroke(x+1,v,a-4,round(j+(dy*.5-i*up)*.6),far?shade:coat)
      }
      oval(a-2,j,4,3,far?shade:coat);
      if(!far)stroke(a-5,j+up*2,a+1,j+up*2,k===0?'#edf9ff':rim)
    }
    if(flying)wing(true);
    if(!flying){
      for(const s of [-1,1]){
        const x=s*2;
        stroke(x-1,y+4,x, -2,ink);stroke(x,y+5,x+1,-2,foot);
        r(x-1,-1,5,1,ink);r(x,-2,3,1,foot)
      }
    }else{
      stroke(-7,y+3,-2,y+4,ink);stroke(-7,y+4,-5,y+4,foot)
    }
    // A long blue tail, a cocked robin tail and dark bars on the pigeon.
    const tip=y+(flying?-1:peck?-7:k===1?-6:k===2?3:2)+bob;
    const far=k===0?-19:k===1?-15:-18;
    patch([0,y-3,far,tip-2,far+1,tip+3,-3,y+4],ink);
    stroke(far+2,tip,0,y,coat);stroke(far+1,tip-1,-4,y-2,rim);
    if(k===2)stroke(far+4,tip-1,far+5,tip+2,ink);
    oval(0,y,10+big,7+big,ink);oval(0,y,9+big,6+big,shade);
    oval(3,y+1,6+big,5+big,chest);
    oval(1,y+3,6+big,3+big,belly);
    if(k===1)oval(6,y,3,4,bib);
    if(k===2){oval(5,y-3,4,5,'#54689c');stroke(3,y-2,8,y-4,'#46bcab');r(6,y-2,3,1,'#b67ec3')}
    const x=flying?10:peck===2?12:peck?10:5+bob+big;
    const z=flying?y-2:peck===2?-7:peck?-10:y-7-big;
    oval(x,z,6,6,ink);oval(x,z,5,5,cap);oval(x+1,z+2,4,3,bib);
    if(k===0){
      r(x-3,z-3,8,2,'#eeffff');r(x-4,z-1,10,2,ink);r(x-2,z+5,7,2,ink);
      r(x-1,z-5,4,1,rim);r(x-3,z-4,2,1,coat)
    }else if(k===1){
      oval(x+2,z,3,4,bib);r(x-3,z-4,4,1,rim);r(x+1,z+4,3,1,'#ffb642')
    }else{
      r(x-2,z-4,5,1,rim);r(x-4,z+3,3,2,shade);r(x+1,z+1,3,2,coat)
    }
    const beakY=z+(peck?2:1);
    if(peck===2){
      patch([x+3,z+2,x+7,z+3,x+8,0,x+4,z+4],ink);
      stroke(x+5,z+3,x+7,-2,beak)
    }else{
      patch([x+5,beakY-2,x+10,beakY,x+5,beakY+2],ink);
      r(x+5,beakY-1,3,1,beak);r(x+5,beakY,2,1,k===2?'#b98079':'#ce7429')
    }
    const ex=x+2,ey=z-1+(peck?1:0);
    if(pose===11)r(ex-1,ey,4,1,ink);
    else{
      if(k===2)oval(ex,ey,2,2,'#fcaf58');
      r(ex-1,ey-1,3,3,'#151326');r(ex,ey-1,1,1,'#fffbee')
    }
    if(flying)wing(false);
    else{
      oval(-4,y-1,7,5,ink);oval(-4,y-1,6,4,coat);
      patch([-2,y-5,-13,y+1,-10,y+3,-2,y+3],shade);
      stroke(-8,y-3,-3,y-5,rim);
      stroke(-10,y+1,-4,y-2,rim);
      stroke(-5,y+2,0,y-1,k===0?'#e7f7ff':rim);
      if(k===2)for(let i=0;i<2;i++)stroke(-9+i*3,y-3,-6+i*3,y+2,ink)
    }
  }
  function draw(f,k,pose,x,y,flip){
    const id=k*20+pose;
    let art=atlas.get(id);
    if(!art){
      art=document.createElement('canvas');art.width=52;art.height=48;
      const c=art.getContext('2d');c.translate(26,35);
      if(k===3)swift(nib(c),pose);else songbird(nib(c),k,pose);
      atlas.set(id,art)
    }
    const c=f.ctx,d=f.detail;
    c.save();c.imageSmoothingEnabled=false;
    c.translate(round((x+.5)*d)/d,round((y+(k===3?.5:1))*d)/d);
    c.scale(flip?-.25:.25,.25);c.drawImage(art,-26,-35);c.restore()
  }
  window.WCBirds={draw};
})();
