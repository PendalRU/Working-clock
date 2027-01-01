// Manual previews of the 14 standalone clock cards. The card artwork is
// offline and contains only demo values, including the animated tap trace.
(() => {
  'use strict';
  const {min,max,round,floor}=Math;
  const source=window.WCCardsData, panel=document.createElement('canvas');
  panel.width=160; panel.height=120;
  const tile=panel.getContext('2d',{alpha:false});
  tile.imageSmoothingEnabled=false;
  let active='',image,last=-1;

  function sample(name,index){
    if(active!==name){
      if(!Object.prototype.hasOwnProperty.call(source,name))return false;
      active=name;
      image=new Image();
      image.src=source[name];
      last=-1;
    }
    if(!image.naturalWidth)return false;
    if(index<last)last=-1;
    // The first tile is opaque. Each later tile replaces only changed pixels.
    // Replay skipped deltas when moving the preview slider or resuming.
    while(last<index){
      const n=++last;
      tile.drawImage(image,n%10*160,floor(n/10)*120,160,120,0,0,160,120);
    }
    return true;
  }
  const letters=[
    [6,5,5,5,6],[7,4,6,4,7],[17,27,21,17,17],[2,5,5,5,2]
  ];
  function badge(c){
    c.fillStyle='#152942';
    c.fillRect(-16,-1,32,11);
    c.fillStyle='#ffc45d';
    c.fillRect(-15,0,30,9);
    c.fillStyle='#221427';
    let start=-9;
    for(let i=0;i<4;i++){
      const width=i===2?5:3;
      for(let y=0;y<5;y++)for(let x=0;x<width;x++)
        if(letters[i][y]>>x&1)c.fillRect(start+width-1-x,2+y,1,1);
      start+=width+1;
    }
  }
  function draw(f,name,age,key){
    if(age<0||age>=6||!sample(name,min(59,floor(age*10))))return;
    const c=f.ctx,u=min(1,age/.34,(6-age)/.38),fade=u*u*(3-2*u);
    const cx=round(f.cx),y=max(2,min(f.h-122,round(f.foot-127+7*(1-fade))));
    c.save();
    c.imageSmoothingEnabled=false;
    c.globalAlpha*=fade;
    c.fillStyle='#051127ac';c.fillRect(cx-82,y-2,165,125);
    c.fillStyle='#76b8ce';c.fillRect(cx-81,y-1,162,122);
    c.drawImage(panel,cx-80,y);
    if(y>=11)c.translate(cx,y-10);
    else {
      // On short displays place the marker in the wider outside margin.
      const dir=cx<f.w/2?1:-1;
      c.translate(cx+dir*91,y+60);
      c.rotate(dir*Math.PI/2);
    }
    badge(c);
    c.restore();
  }
  window.WCCards={draw};
})();
