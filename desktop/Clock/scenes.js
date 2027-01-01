// A single stage for visitors. A real route may cross a ground scene.
(() => {
  'use strict';
  const air=new Set('nyan balloon giants flock ufo meteors star fireworks flight'.split(' '));
  const reel=('intro nyan coffee taxi bird0 snowman giants lamp1 wrench balloon perch2 robot '+
    'umbrella bike dinosaur meteors nap dropin ufo bird2 lamp0 supervisor lamp2 perch1 dropout '+
    'bird1 dance perch0 star fireworks bus flock').split(' ');
  const street='bus taxi bike flock lamp0 lamp1 lamp2 bird0 bird1 bird2 perch0 perch1 perch2 robot wrench coffee nap balloon'.split(' ');
  const fixed={nyan:10.5,giants:21,dance:21,dropin:24,dropout:24};
  const cards=n=>Object.hasOwn(WCCardsData,n);
  let mode='',ticket=null,due=0,index=0,serial=0,inspected=-1;
  function mix(n){
    n=Math.imul(n^(n>>>16),0x7feb352d);n=Math.imul(n^(n>>>15),0x846ca68b);
    return (n^(n>>>16))>>>0
  }
  function length(f,n){
    if(cards(n))return 6;
    if(f.preview&&n.startsWith('perch'))return 8;
    return fixed[n]||WCExtras.duration[n]||WCEvents.duration(n,f.w)
  }
  function choose(f,k){
    if((k&255)===0)return 'nyan';
    if((k&255)===1)return 'giants';
    if(f.snow>.2&&k%4===0)return 'snowman';
    if(f.rain>.2&&k%5===0)return 'umbrella';
    if(f.day<.27&&k%8===0)return k%24?'star':'meteors';
    if(k%30===0)return 'ufo';
    if(k%30===1)return 'dinosaur';
    return street[(k>>>9)%street.length]
  }
  function begin(f,s){
    const manual=f.eventPreview,d=f.date,sec=d.getSeconds()+d.getMilliseconds()/1000;
    const party=!manual&&s.newyear&&!d.getMonth()&&d.getDate()===1&&!d.getHours()&&d.getMinutes()<10;
    const which=manual|| (party?'holiday':s.events);
    const demo=which==='demo',auto=!manual&&!party&&!demo;
    f.preview=!!manual||demo;
    if(mode!==which){
      mode=which;index=0;ticket=null;due=f.t+(auto?16:0);
      if(f.preview)WCFlights.stop()
    }
    if(ticket){
      ticket.age=f.t-ticket.start;
      if(ticket.age>=ticket.span){
        ticket=null;
        if(f.preview||party)due=f.t+(party?0:.65)
      }
    }
    f.flight=f.preview?null:WCFlights.read(s.localflights&&!!window.__frameBridge,party||!!ticket&&air.has(ticket.name));
    const day=Math.floor(Date.UTC(d.getFullYear(),d.getMonth(),d.getDate())/86400000);
    const hour=16+mix(day^s.seed)%5;
    const inspect=auto&&s.events!=='off'&&day%3===0&&inspected!==day&&
        d.getHours()===hour-1&&d.getMinutes()===59&&sec>=45&&sec<47;
    const busy=s.events==='busy';
    if(!ticket&&(inspect||f.t>=due)&&(which!=='off')){
      const k=mix((f.now/60000|0)^s.seed^(++serial*14897));
      let n=manual||(party?'fireworks':demo?reel[index++%reel.length]:inspect?'supervisor':choose(f,k));
      let span=length(f,n);
      const rest=n==='coffee'||n==='nap';
      if(auto&&rest)span=Math.max(9,Math.min(26,45-sec));
      if((auto&&!inspect&&(f.music||((n==='giants'||n==='dinosaur'||rest)&&(sec<9||sec+span>46))))||
          (f.flight&&air.has(n))){
        due=f.t+(party ? .1 : 3);
      }else if(span>0){
        ticket={name:n,key:k,age:0,start:f.t,span};
        if(inspect)inspected=day;
        due=f.t+(busy?23+k%16:120+k%181);
      }
    }
    const {name='',age=0,span=0}=ticket||{};
    f.hideFront=name==='giants'||name==='dinosaur';f.restDuration=span;
    f.dropPreview=(name==='dropin'||name==='dropout')?name:'';
    if(f.preview){
      f.music=name==='dance'&&age<14;
      if(name==='flight')f.flight={city:'PARIS',origin:'DUBLIN',age,heading:127,paint:4,example:true,
        info:{call:'EIN524',airline:'Aer Lingus',from:'DUB',to:'CDG',type:'A320',reg:'EI-DEI',
          altitude:10668,speed:826,climb:0,km:318,total:784,progress:466/784,elapsed:34,remaining:23}};
      if(name==='umbrella'){f.wind=35;f.rain=1;f.snow=0;f.cover=.91}
      if(name==='snowman'){f.snow=1;f.rain=0;f.cover=.82}
      if(f.dropPreview||name==='supervisor'){
        const moment=new Date(f.now);
        moment.setHours(20,name==='dropin'?57:name==='dropout'?58:59,name==='dropout'?54:45,0);
        f.now=moment.getTime()+Math.floor(age*1000);f.date=new Date(f.now);f.animate=true
      }
    }
  }
  // The detailed shop fronts have opaque walls. Keep all pavement actors
  // in front of those walls and behind the workers and ladders.
  const sidewalk=new Set('bus taxi bike bird0 bird1 bird2 lamp0 lamp1 lamp2'.split(' '));
  function behind(f){
    if(ticket){
      const {name,age,key}=ticket;
      if(f.detail>1&&name==='intro')WCEvents.drawTicket(f,'flock',age,0);
      else if(name==='nyan'||name==='giants')WCSpecial.draw(f,name,age,key);
      else if(name!=='flight'&&!name.startsWith('perch')&&!(f.detail>1&&sidewalk.has(name))&&WCEvents.duration(name,f.w))
        WCEvents.drawTicket(f,name,age,key)
    }
    if(f.flight)WCEvents.drawTicket(f,'flight',f.flight.age)
  }
  function streetArt(f){
    if(f.detail>1&&ticket?.name==='intro')WCEvents.drawTicket(f,'bus',ticket.age,64);
    if(f.detail>1&&ticket&&sidewalk.has(ticket.name))WCEvents.drawTicket(f,ticket.name,ticket.age,ticket.key);
    if(ticket&&WCExtras.duration[ticket.name])WCExtras.draw(f,ticket.name,ticket.age,ticket.key)
  }
  function front(f){
    if(!ticket)return;
    const {name,age,key}=ticket;
    if(name.startsWith('perch'))WCEvents.drawTicket(f,name,age,key);
    if(cards(name))WCCards.draw(f,name,age,key)
  }
  window.WCScenes={begin,behind,street:streetArt,front,
    get opacity(){
      if(ticket&&cards(ticket.name)){
        const u=Math.min(1,ticket.age/.34,(6-ticket.age)/.38);
        return 1-u*u*(3-2*u)
      }
      return ticket?.name==='giants'?WCSpecial.dial(ticket.age):1
    },
    get current(){return ticket}}
})();
