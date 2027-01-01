// Street vehicles, drawn at the same resolution as the shop fronts. Keep
// the original 35×17, 49×21 and 32×26 footprints and trip timings.
(() => {
  "use strict";
  const {min,max,sin,cos,round,abs,sqrt,PI}=Math;
  const ink="#11182c",rubber="#090e1e",rim="#bfd4e4",white="#fff8d5";
  const glyphs={T:[7,2,2,2,2],A:[2,5,7,5,5],X:[5,5,2,5,5],I:[7,2,2,2,7],
    0:[7,5,5,5,7],6:[7,4,7,5,7]};

  function draw(f,type,u,direction){
    const c=f.ctx,d=f.detail,s=d/4;
    const bus=type==="bus",bike=type==="bike";
    const truck=type==="truck",work=truck||type==="van";
    const w=work?(truck?244:176):bus?196:bike?128:140;
    const h=work?108:bus?84:bike?104:68;
    const phase=max(0,min(1,u/2.6,((truck?14:12)-u)/2.6));
    const travel=work?532*phase*phase*(3-2*phase):(f.w*4+w+136)*u;
    const x=round((travel-w-68)*s);
    c.save();
    c.scale(1/d,1/d);
    if(direction<0){c.translate(f.w*d,0);c.scale(-1,1)}
    c.translate(x,(f.foot+1)*d-h*s);
    const px=x=>round(x*s);
    function box(x,y,a,b,color){
      c.fillStyle=color;
      c.fillRect(px(x),px(y),max(1,px(x+a)-px(x)),max(1,px(y+b)-px(y)));
    }
    function line(x,y,a,b,width,color){
      const n=max(1,px(max(abs(a-x),abs(b-y)))),m=max(1,px(width)),k=m>>1;
      c.fillStyle=color;
      for(let i=0;i<=n;i++)c.fillRect(px(x+(a-x)*i/n)-k,px(y+(b-y)*i/n)-k,m,m);
    }
    function disc(x,y,r,color,hole=0){
      c.fillStyle=color;
      const a=px(x),b=px(y),R=px(r),r2=R*(R+1),H=min(R-1,px(hole));
      for(let j=-R;j<=R;j++){
        const n=Math.floor(sqrt(r2-j*j));
        if(abs(j)>=H)c.fillRect(a-n,b+j,2*n+1,1);
        else{
          const m=1+Math.floor(sqrt(H*H-j*j));
          c.fillRect(a-n,b+j,n-m+1,1);c.fillRect(a+m,b+j,n-m+1,1);
        }
      }
    }
    function sign(text,x,y,size,color){
      const width=(text.length*4-1)*size;
      for(let j=0;j<text.length;j++)for(let row=0;row<5;row++)
        for(let col=0;col<3;col++)if(glyphs[text[j]][row]&(4>>col)){
          const i=(j*4+col)*size;
          box(x+(direction<0?width-size-i:i),y+row*size,size,size,color);
        }
    }
    function halo(x,y,r,color,alpha){
      const a=px(x),b=px(y),R=px(r),g=c.createRadialGradient(a,b,0,a,b,R);
      g.addColorStop(0,color);g.addColorStop(1,color+"00");
      c.fillStyle=g;c.globalAlpha=alpha;c.fillRect(a-R,b-R,R*2,R*2);c.globalAlpha=1;
    }
    function wheel(a,b){
      const angle=travel/14;
      disc(a,b,15,ink);disc(a,b,13,rubber);disc(a,b,10,"#49526a");
      disc(a,b,8,rim);disc(a,b,7,"#4f6178");
      for(let i=0;i<5;i++){
        const t=angle+2*PI*i/5;
        line(a,b,a+7*cos(t),b+7*sin(t),2,rim);
      }
      disc(a,b,3,ink);disc(a,b,2,"#a3bbd1");
      box(a-3,b-10,6,1,white);box(a-1,b-2,2,1,white);
    }
    function passenger(x,y,shirt,hair,driver){
      box(x-6,y+5,12,6,shirt);box(x-3,y+3,4,4,"#d98360");
      box(x-4,y-4,9,9,"#f8ba7e");box(x+4,y,2,2,"#ffc790");
      box(x-5,y-5,9,3,hair);box(x-5,y-3,3,6,hair);box(x+2,y-1,1,2,ink);
      if(driver){
        line(x+11,y+4,x+14,y+11,2,ink);
        line(x+4,y+8,x+11,y+6,3,"#f4af71");
      }
    }
    function reflections(x,y,width,height){
      c.globalAlpha=.35;
      line(x+width-4,y+2,x+width-13,y+height-2,3,"#76c9f8");
      line(x+width-8,y+2,x+width-17,y+height-2,1,"#b8e3ff");
      c.globalAlpha=1;
    }
    function taxi(){
      const yellow="#ffb828",shine="#ffed95",edge="#de7b16";
      // Swept cabin with polished roof moulding and two side windows.
      for(let y=9;y<33;y++){
        const a=round(41-(y-9)*.82),b=round(90+(y-9)*.98);
        box(a-2,y,b-a+4,1,ink);box(a,y,b-a,1,y<13?yellow:"#245786");
        if(y>=14){
          box(a,y,5,1,yellow);box(a+5,y,6,1,"#588eb1");
          box(b-14,y,9,1,"#73bedf");box(b-5,y,5,1,yellow);
        }
      }
      box(40,8,51,2,shine);box(45,12,44,2,"#91ccdf");
      box(63,13,5,19,ink);box(64,13,2,20,yellow);
      passenger(49,22,"#ce5742","#542c40",false);
      passenger(80,21,"#40b3a5","#271b32",true);
      reflections(29,13,32,19);reflections(68,13,30,19);
      box(46,-4,37,13,ink);box(48,-3,33,12,"#fff8ab");
      sign("TAXI",64-7.5/s,3-2.5/s,1/s,ink);
      box(92,27,10,5,ink);box(91,26,9,4,yellow);
      box(0,36,140,21,ink);box(4,33,130,21,yellow);
      box(1,36,138,15,yellow);box(1,48,138,6,edge);
      box(11,31,112,3,shine);box(4,34,131,1,"#ffcf51");
      box(0,53,140,3,"#945121");box(2,56,136,2,ink);
      for(const i of [42,67,92])box(i,35,1,18,edge);
      for(const i of [47,72]){box(i,36,7,2,"#844025");box(i,36,6,1,shine)}
      for(let i=0;i<12;i++)box(44+i*4,40+4*(i&1),4,4,"#27213c");
      box(43,51,49,1,shine);box(126,46,12,3,ink);
      box(0,39,9,8,"#b52e35");box(1,40,7,3,"#ff6953");
      box(128,39,11,7,ink);box(129,40,10,5,white);
      box(0,52,10,3,rim);box(128,52,12,3,rim);
      wheel(27,52);wheel(110,52);
    }
    function coach(){
      const red="#f74731",dark="#ae2637",gold="#ffbe54";
      box(24,0,37,8,rim);box(25,2,33,5,"#7c8294");
      for(let x=28;x<58;x+=4)box(x,2,2,4,ink);
      box(5,5,185,69,ink);box(0,10,196,58,ink);
      box(3,8,190,61,red);box(8,5,179,3,"#ffc885");
      box(1,13,194,41,red);box(2,65,191,6,dark);
      box(3,48,191,7,gold);box(4,49,188,1,"#ffe096");
      for(let j=0;j<4;j++){
        const a=5+j*29;
        box(a,15,26,30,ink);box(a+2,17,22,26,"#143859");
        box(a+2,17,22,7,"#34739a");box(a+2,17,22,2,"#86cce3");
        box(a+3,31,4,12,"#08284a");
        if(j!==1)passenger(a+12,32,["#fd9341","","#e3726f","#61cabb"][j],"#553144",false);
        reflections(a+2,17,22,26);box(a+2,22,22,1,ink);
      }
      box(121,15,35,54,ink);
      for(const a of [123,140]){
        box(a,17,14,48,"#184162");box(a,17,14,5,"#5695b9");
        line(a+11,25,a+2,41,2,"#3d7594");box(a+3,42,2,10,gold);
        box(a,61,14,3,"#315677");
      }
      box(121,67,35,3,"#f5ba88");box(159,12,35,33,ink);
      sign("06",163,14,2,gold);
      box(161,25,31,18,"#16486e");box(161,25,31,3,"#65abcf");
      passenger(173,32,"#fc9147","#31263b",true);reflections(161,25,31,18);
      box(190,29,6,3,ink);box(193,29,3,7,"#5487a2");
      for(let i=0;i<5;i++)box(10+i*4,57,2,7,dark);
      for(let i=0;i<3;i++){box(66+i*17,57,16,8,dark);box(67+i*17,58,15,7,red)}
      box(0,56,8,8,"#ff7b51");box(1,57,6,3,"#fff19e");
      box(181,56,14,9,ink);box(183,57,11,6,white);
      box(182,67,14,4,rim);box(0,67,11,3,rim);
      wheel(46,68);wheel(166,68);
    }
    function courier(){
      const body=truck?"#19b9d1":"#ea4133",shadow=truck?"#126189":"#a51f33";
      const edge=truck?"#8af9f4":"#ff9569",base=w-64;
      box(1,76,w-3,21,ink);box(2,79,w-4,9,body);box(4,90,w-8,5,shadow);
      box(1,76,base,3,rim);box(0,81,9,8,"#ff4a42");box(0,81,8,3,"#ffb25a");
      box(base,22,47,69,ink);box(base+3,23,42,63,body);
      box(base+2,29,2,47,shadow);box(base-2,21,48,4,edge);
      for(let y=24;y<53;y++){
        const k=round((y-24)*.39);
        box(base+41,y,k+7,1,ink);box(base+40+k,y,5,1,body);
        if(y>29)box(base+39+k,y,4,1,"#86cfeb");
      }
      box(base+8,29,32,28,ink);box(base+10,31,28,23,"#1b436b");
      box(base+10,31,28,5,"#5da2c7");passenger(base+22,43,"#ff9b43","#393153",true);
      reflections(base+10,31,28,23);box(base+10,61,10,3,edge);box(base+10,64,10,2,shadow);
      box(w-18,53,17,40,ink);box(w-20,55,18,30,body);box(w-20,54,16,3,edge);
      box(w-14,69,12,10,ink);box(w-12,71,10,6,white);box(w-13,88,13,4,rim);
      box(w-25,48,12,4,ink);box(w-17,41,7,10,"#314169");
      wheel(w-29,92);wheel(24,92);
      if(truck){
        wheel(55,92);
        const progress=max(0,min(1,(u-2.7)/7.6));
        box(73,80,99,10,ink);
        if(progress>0)box(75,82,95*progress,6,"#6afec4");
        for(let i=0;i<10;i++){
          const a=min(1,progress*10-i);
          if(a<=0)break;
          const left=144-(i%5)*32,top=44-(i>=5?32:0)-round(9*(1-a)**2);
          c.globalAlpha=min(1,a*3);
          box(left,top,32,32,"#823826");box(left+2,top+2,28,28,"#ee9235");
          box(left+2,top,28,3,"#ffce72");box(left+24,top+3,6,27,"#ba5521");
          box(left+11,top,6,11,"#ffe7aa");box(left+12,top,4,4,white);
          box(left+4,top+18,12,8,"#ffe4a9");
          for(let j=0;j<4;j++)box(left+5+3*j,top+19,1,5,ink);
          box(left+19,top+23,4,2,"#b34c25");
        }
        c.globalAlpha=1;
      }else{
        box(0,13,113,67,ink);box(2,15,109,61,"#e3f1fa");
        box(4,15,104,4,white);box(3,72,107,6,"#97b8d7");box(5,19,3,51,rim);
        for(let j=0;j<4;j++)box(91,38+j*7,14,3,"#627da1");
        for(let y=0;y<47;y++){
          const r=round(y*.67);
          box(49-r,22+y,r*2+2,1,"#e43733");
          if(y>=9&&y<42)box(55-r,22+y,r*2-10,1,"#ffc33e");
        }
        box(47,38,6,15,ink);box(48,53,4,2,ink);box(47,58,6,4,ink);
        for(const side of [-1,1]){
          const a=56+39*side,b=.5+.5*side*sin(u*2*PI/1.1);
          const color=side<0?"#fa2448":"#337aff";
          box(a-9,11,18,4,ink);box(a-7,4,14,8,color);box(a-5,2,10,4,color);
          halo(a,8,38,color,b*.82);
          c.globalAlpha=b;box(a-4,4,7,5,white);c.globalAlpha=1;
        }
      }
    }
    function cyclist(){
      const green="#46e7bf",teal="#178488",skin="#ffcc91",red="#fa4931";
      const crank=travel*2*PI/200,hip=50+sin(crank*2)*.7;
      for(const a of [24,104]){
        disc(a,81,22,rubber,19);disc(a,81,19,rim,18);
        for(let j=0;j<10;j++){
          const angle=travel/22+PI*j/5;
          line(a,81,a+18*cos(angle),81+18*sin(angle),1,"#869cc0");
        }
        disc(a,81,3,rim);disc(a,81,1,ink);
      }
      function leg(t,far){
        const x=61+9*cos(t),y=78+9*sin(t);
        // Two fixed-length bones meeting in front of the hip. The leading
        // foot follows the pedal exactly, including the heel on the upstroke.
        const dx=x-55,dy=y-hip,L=sqrt(dx*dx+dy*dy);
        const bend=sqrt(max(0,21*21-L*L/4))/L;
        const kneeX=55+dx/2+dy*bend,kneeY=hip+dy/2-dx*bend;
        line(55,hip,kneeX,kneeY,8,far?"#203467":"#3681d5");
        line(kneeX,kneeY,x-3,y-3,6,far?"#302557":"#403676");
        box(x-6,y-4,12,4,far?"#708bb0":"#effaff");box(x-6,y,13,2,ink);
        line(61,78,x,y,2,rim);
      }
      leg(crank+PI,true);
      line(24,81,50,53,3,teal);line(24,81,61,78,3,green);
      line(50,53,61,78,4,green);line(61,78,86,54,4,green);
      line(52,57,86,54,4,green);line(83,45,104,81,4,teal);
      line(87,53,104,81,2,green);line(84,46,93,45,3,ink);
      line(47,48,52,57,3,rim);box(38,47,19,5,ink);box(40,47,16,2,"#ffb352");
      box(15,55,26,3,ink);box(16,54,5,4,"#fe365a");
      disc(61,78,5,rim,3);leg(crank,false);
      line(55,hip-5,70,30,14,"#ad2443");line(56,hip-7,71,29,11,red);
      line(69,29,79,20,7,"#de7a51");line(59,31,49,42,9,"#243c64");
      line(56,31,48,39,6,"#578aa9");line(68,31,77,43,7,"#ff8250");
      line(77,43,90,44,5,skin);box(89,43,6,5,ink);
      box(69,10,16,14,skin);box(70,21,8,4,"#f09865");
      box(68,10,5,10,"#663349");box(83,15,4,4,skin);box(81,13,3,3,ink);
      box(66,4,20,8,"#ff9b24");box(69,1,13,4,"#ffce3c");box(64,8,26,3,"#ffe991");
      box(71,4,4,2,"#f36c29");box(78,4,4,2,"#f36c29");
      box(89,50,5,4,white);halo(94,52,10,"#ffec85",.72-.55*f.day);
    }
    c.fillStyle="#10132970";c.fillRect(px(5),px(h-2),px(w-10),px(2));
    if(bike)cyclist();
    else{
      const y=work?74:h-25;
      c.fillStyle="#ffe790";
      for(let i=0;i<16*d;i++){
        c.globalAlpha=(1-i/(16*d))*(.33-.22*f.day);
        const half=round(i*.21);
        c.fillRect(px(w)+i,px(y)-half,1,2*half+px(4));
      }
      c.globalAlpha=1;
      if(work)courier();else if(bus)coach();else taxi();
      halo(w-3,y,25,"#fff8af",.74-.48*f.day);
      halo(1,y,16,"#ff3344",.54-.37*f.day);
    }
    c.restore();
  }
  function service(f,name,age,key){
    const right=f.cx<f.w*.4 || (f.cx<=f.w*.6 && !!(key&1));
    draw(f,name,age,right?-1:1);
  }
  window.WCTraffic={draw,service};
})();
