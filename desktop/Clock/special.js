// The clock's two guest animations, composited at logical pixel size.
(() => {
  'use strict';
  const {min,max,round,floor,abs}=Math;
  const art=window.WCSpecialData;
  const sheet=new Image();
  sheet.src=art.atlas;
  const unit=x=>min(1,max(0,x));
  function ease(t,a,b){
    const u=unit((t-a)/(b-a));
    return u*u*(3-2*u);
  }
  function dial(age){
    // Flip::sceneTime adds 1.16 seconds before the wave and departure.
    return 1-ease(age,1.21,2.23)+ease(age,18.68,19.90);
  }
  function stamp(c,pose,x,y){
    if(!sheet.naturalWidth||pose[2]<0)return;
    const [u,v,w,h]=art.rects[pose[2]];
    c.drawImage(sheet,u,v,w,h,x+pose[0],y+pose[1],w,h);
  }
  const ribbon=['#ff0000','#ff9900','#ffff00','#33ff00','#0099ff','#6633ff'];
  function nyan(f,age,reverse){
    if(age<0||age>=10.5)return;
    const {ctx:c,w,foot,top}=f;
    const left=floor((w+116)*age/10.5)-32;
    const beat=floor(age*10)%6;
    // The full-width arc and the wake share a path, even on a 32:9 desktop.
    const base=round(min(foot-72,top+30));
    const arc=x=>base+round(16*min(1,abs((x-w/2)/(w*.59)))**2);
    c.save();
    c.imageSmoothingEnabled=false;
    if(reverse){c.translate(w,0);c.scale(-1,1)}
    const alpha=c.globalAlpha;
    const fade=unit(10.5-age);
    for(let d=0;d<84;d++){
      const u=left+7-d;
      if(u<0)break;
      if(u>=w)continue;
      const y=arc(u+9)+1+((d+floor(age*20))>>3&1);
      c.globalAlpha=alpha*fade*.88*min(1,(84-d)/51);
      for(let j=0;j<6;j++){
        c.fillStyle=ribbon[j];
        c.fillRect(u,y+3*j,1,3);
      }
    }
    c.globalAlpha=alpha;
    stamp(c,art.cat[beat],left,arc(left+16)+(beat<3?0:1));
    c.restore();
  }
  let previous=-1,previousKey;
  function giants(f,age,key,reverse){
    const {ctx:c,w,foot}=f;
    // Move the entire near shore together. Sky and clock stay in place.
    function foreground(dx,dy){
      window.WCCity.foreground(c,reverse?-dx:dx,dy,dial(age));
    }
    if(age<0||age>=20.56){if(f.hideFront)foreground(0,0);return}
    let frame=floor(age*25);
    // Preserve the single contact frame even on a 15 FPS wallpaper.
    if(frame>=330&&frame<336){
      if(previous<330||previousKey!==key||frame<previous)frame=330;
      else if(frame===330&&previous>330)frame=331;
    }
    previous=frame;previousKey=key;
    const pose=art.frames[frame];
    // The stage belongs to the city. Moving the clock towards the waterfront
    // must not take the fight out of the central district with it.
    const center=round(w/2);
    const floorY=foot-132;
    const fade=1-dial(age);
    const beam=ease(age,4.12,5.01)-ease(age,6.25,6.65);
    let flash=0;
    for(const t of [7.86,8.53,9.1,13.2])if(age>=t&&age<t+.28)flash=1-ease(age,t,t+.28);
    c.save();
    c.imageSmoothingEnabled=false;
    c.beginPath();c.rect(0,0,w,foot-11);c.clip();
    if(frame===330){
      c.fillStyle='#100c21';
      c.fillRect(0,0,w,foot);
    }else if(fade>0){
      const glow=c.createRadialGradient(center,foot-65,0,center,foot-65,136);
      glow.addColorStop(0,'rgba('+[118+round(137*(beam+flash)),
        84+round(93*flash-14*beam),140+round(15*beam-82*flash),.46].join(',')+')');
      glow.addColorStop(.68,'rgba(118,84,140,.21)');
      glow.addColorStop(1,'rgba(118,84,140,0)');
      c.globalAlpha=fade;
      c.fillStyle=glow;
      c.fillRect(center-136,foot-201,272,201);
      c.globalAlpha=1;
    }
    c.translate(center,0);
    if(reverse)c.scale(-1,1);
    // On the small display both visitors cross the edge of the frame. Here
    // they enter and leave through the distant roofline on wider displays.
    const sink=round(76*(1-ease(age,.70,1.71)+ease(age,19.12,20.44)));
    stamp(c,pose,-80,floorY+sink);
    c.restore();
    foreground(pose[3],pose[4]);
  }
  function draw(f,name,age,key){
    const reverse=!!(key&0x10000);
    if(name==='nyan')nyan(f,age,reverse);
    if(name==='giants')giants(f,age,key,reverse);
  }
  window.WCSpecial={draw,dial};
})();
