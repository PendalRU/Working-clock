// Painted, folded metal rails. The same six-sided blank is used at the depot,
// on the ladder, edge-on during a handoff, and in the finished dial.
(() => {
  'use strict';
  const {abs, cos, sin, round, max, min, PI} = Math;
  const cache = new Map(), limit = 96;
  const saturate = n => min(1,max(0,n));
  function mix(a,b,t){
    const r=(a>>16)*(1-t)+(b>>16)*t;
    const g=(a>>8&255)*(1-t)+(b>>8&255)*t;
    const l=(a&255)*(1-t)+(b&255)*t;
    return (round(r)<<16)|(round(g)<<8)|round(l);
  }
  function plate(angle,pal,radius,depth,d){
    const p=pal.map(s=>parseInt(s.slice(1),16));
    const rim=mix(p[6],0x14162f,.60),lip=mix(p[0],0x191c3b,.39);
    const shine=mix(p[2],0xffffff,.82);
    const width=(2*radius+1)*d,half=width/2;
    const sprite=document.createElement('canvas');
    sprite.width=sprite.height=width;
    const ctx=sprite.getContext('2d'),im=ctx.createImageData(width,width);
    const ca=cos(angle*PI/180),sa=sin(angle*PI/180);
    const diagonal=abs(ca)+abs(sa),side=max(abs(ca),abs(sa));
    // Sample at pixel centres. Opposing tips in adjacent sockets leave one
    // logical cell free, including when a cell contains an even number of pixels.
    const length=(radius-.5)*d,span=(depth+.5)*d,eps=.000001;
    const stud=length-2.95*d;
    for(let j=0;j<width;j++)for(let i=0;i<width;i++){
      const x=i+.5-half,y=j+.5-half;
      const u=x*ca+y*sa,v=y*ca-x*sa,U=abs(u),V=abs(v);
      if(V>span+eps||U+V>length+eps)continue;
      // Distance to the outside in four-connected pixels. A single dark
      // outline remains crisp even on the short diagonals of a carried rail.
      const tip=(length-U-V+eps)/diagonal,rail=(span-V+eps)/side;
      const edge=min(tip,rail);
      const su=u<0?-1:1,sv=v<0?-1:1;
      // A fixed light at the top left. Normals turn with the bar and never
      // swap abruptly as a worker pivots it between two sockets.
      const cross=sv*(sa*.82-ca),end=-su*(ca*.82+sa);
      const bevel=tip<rail?(cross+end)*.7071:cross;
      const lit=saturate(.5+bevel*.49);
      let rgb;
      if(edge<1){
        rgb=mix(rim,lip,lit);
      }else if(edge<2){
        rgb=mix(p[6],shine,lit*.93);
      }else{
        // The narrow edge visible while two hands pass a rail is still a
        // full-length plank. Compress the facets, keeping the outer lip.
        const across=V/span;
        const light=saturate(.5+cross*.49);
        const band=mix(p[5],p[1],light),face=mix(p[4],p[2],light);
        if(across>.76)rgb=mix(p[6],p[0],light);
        else if(across>.62)rgb=band;
        else if(across>.51)rgb=mix(band,face,.5);
        else if(across>.30)rgb=face;
        else rgb=mix(p[3],face,.31);
        // Short polished returns at the points and a reflected strip of sky
        // on the long enamelled face. The paired glints rotate with the load.
        if(tip<d*1.08)rgb=mix(rgb,mix(p[6],p[2],lit),.65);
        else if(tip<d*1.08+1)rgb=mix(rgb,shine,.28+.36*lit);
        else {
          const streak=abs(u+.44*v);
          if(across<.51&&streak<stud-1.25*d){
            const dx=streak-d*1.7;
            if((dx>0&&dx<d*1.1)||(dx>d*1.6&&dx<d*1.95))
              rgb=mix(rgb,shine,.42);
          }
          if(abs(V-span*.44)<.52&&U<stud)
            rgb=mix(rgb,shine,light*.86);
          if(abs(V-span*.62)<.48&&U<stud-d)
            rgb=mix(rgb,rim,(1-light)*.24);
        }
        // Recessed fasteners, with a bright shoulder and a dark lower edge.
        const du=U-stud,size=min(d*.7,span*.42);
        if(depth>1&&abs(du)+V<=size+.26){
          const sun=du*end+V*cross;
          rgb=abs(du)+V>size-.85 ? mix(rim,shine,saturate(.52-sun*.32))
                                : mix(p[6],shine,saturate(.62+sun*.43));
        }
      }
      const k=(j*width+i)*4;
      im.data[k]=rgb>>16;im.data[k+1]=rgb>>8&255;
      im.data[k+2]=rgb&255;im.data[k+3]=255;
    }
    ctx.putImageData(im,0,0);
    return sprite;
  }
  function draw(c,x,y,angle,pal,radius,depth=3,density=4){
    const a=((round(angle)%180)+180)%180;
    const key=[density,radius,depth,a,...pal].join('');
    let sprite=cache.get(key);
    if(!sprite){
      sprite=plate(a,pal,radius,depth,density);
      if(cache.size>=limit)cache.delete(cache.keys().next().value);
    }else cache.delete(key);
    cache.set(key,sprite);
    c.drawImage(sprite,x-radius,y-radius,2*radius+1,2*radius+1);
  }
  window.WCEnamel={draw};
})();
