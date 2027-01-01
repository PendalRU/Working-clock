(() => {
  'use strict';
  const schema=[
    ["Layout"],
    ["detail","City detail","combo","4",{"4":"Ultra","3":"High","2":"Medium","1":"Classic"}],
    ["clockx","Clock X","slider",50,0,100,"%"],
    ["clocky","Clock Y","slider",43,0,100,"%"],
    ["zoom","Pixel scale","slider",100,75,120,"%"],
    ["clearance","Taskbar space","slider",6,0,15,"%"],
    ["seconds","Seconds on pavement","bool",true],
    ["calendar","Date and temperature","bool",true],
    ["hours","Hours","color","#a7dff8"],
    ["minutes","Minutes","color","#ffbe56"],
    ["Sky"],
    ["light","Light","combo","auto",{"auto":"Local time","day":"Day","sunset":"Sunset","night":"Night"}],
    ["sky","Weather","combo","fair",{"fair":"Passing clouds","clear":"Clear","cloudy":"Overcast","rain":"Rain","snow":"Snow","thunder":"Thunderstorm","live":"Live by city"}],
    ["city","City","textinput",""],
    ["wind","Wind","slider",12,-60,60," km/h"],
    ["celestial","Sun and Moon","bool",true],
    ["lights","Window lights","bool",true],
    ["season","Seasonal colors","bool",true],
    ["Street life"],
    ["scene","Scene","combo","all",{"all":"Automatic","flight":"Flight · example","giants":"Godzilla vs Kong","nyan":"Nyan Cat","supervisor":"Site inspection","coffee":"Coffee break","nap":"Nap","wrench":"Lost wrench","robot":"Robot","umbrella":"Wind and rain","snowman":"Snowman","dropin":"Drop on arrival","dropout":"Drop on return","dance":"Dance","van":"Service van · example","truck":"Download · example","bus":"City bus","taxi":"Taxi","bike":"Bicycle","flock":"Flock","balloon":"Hot air balloon","star":"Shooting star","meteors":"Meteor shower","ufo":"UFO","dinosaur":"Dinosaur","fireworks":"Fireworks","perch0":"Digit · Blue tit","perch1":"Digit · Robin","perch2":"Digit · Pigeon","lamp0":"Lamp · Blue tit","lamp1":"Lamp · Robin","lamp2":"Lamp · Pigeon","bird0":"Street · Blue tit","bird1":"Street · Robin","bird2":"Street · Pigeon","forecast":"Forecast · demo","air":"Air check · demo","airout":"Air out · demo","airok":"Air OK · demo","wash":"Washing · demo","washdone":"Wash done · demo","dryer":"Dryer done · demo","open":"Open door · demo","doorbell":"Doorbell · demo","home":"Welcome home · demo","nextalarm":"Next alarm · demo","alarm":"Alarm · demo","snooze":"Snooze · demo","tap":"Tap test · demo"}],
    ["localflights","Live flights","bool",false],
    ["flightboardx","Flight board X","slider",100,0,100,"%"],
    ["flightboardy","Flight board Y","slider",0,0,100,"%"],
    ["animate","Clock workers","bool",true],
    ["events","Visitors","combo","calm",{"off":"Off","calm":"Every 2–5 min","busy":"Frequent","demo":"Showreel"}],
    ["newyear","New Year fireworks","bool",true],
    ["music","Dance","combo","off",{"off":"Off","player":"Music player","on":"Always"}],
    ["seed","City variation","slider",37,1,100,""],
    ["limit","Frame limit","combo","25",{"15":"15 fps","20":"20 fps","25":"25 fps","30":"30 fps","60":"60 fps"}]
  ];
  const $=id=>document.getElementById(id);
  const pane=$("panel"),stage=$("stage"),options=$("options");
  const lab=document.body.classList.contains('lab');
  const inside=!!(window.wallpaperGetUtilities||window.wallpaperRegisterMediaPlaybackListener||window.wallpaperRegisterAudioListener);
  const props=new Map(schema.filter(row=>row.length>1).map(row=>[row[0],row]));
  if(lab)delete props.get("sky")[4].live;
  const settings=Object.fromEntries([...props].map(([key,row])=>[key,row[3]]));
  const controls={},labels={},storage="working-clock.river.1";
  let section,usesNative=false,mediaState=false,mediaType="",previewAt=0,previewStamp=0;
  let wallFps=60,paused=false,subscribed=false;
  const button=(label,fn)=>{const b=document.createElement('button');b.type='button';b.textContent=label;b.onclick=fn;return b};
  function block(name){
    section=document.createElement('section');options.append(section);
    const h=document.createElement('h2');h.textContent=name;section.append(h)
  }
  function note(message,id){
    const box=document.createElement('div');box.className="notes";box.textContent=message;
    if(id)box.id=id;section.append(box)
  }
  function picker(name,key,list,chosen,fn){
    const line=document.createElement('label');line.className='field';
    const input=document.createElement('select');input.id=key;
    for(const [k,v] of Object.entries(list))input.add(new Option(v,k));
    input.value=chosen;input.onchange=()=>fn(input.value);
    line.append(name,input);section.append(line);return input
  }
  function set(key,value){
    const row=props.get(key);
    if(!row)return;
    const [, ,type,def,a,b]=row;
    if(type==='slider'){
      if(!Number.isFinite(+value))return;
      value=Math.max(a,Math.min(b,Math.round(+value)))
    }else if(type==='bool'){if(typeof value!=='boolean')return}
    else if(type==='combo'){if(!Object.hasOwn(a,String(value)))return;value=String(value)}
    else if(type==='color'){
      if(typeof value!=='string')return;
      if(!/^#[a-f0-9]{6}$/i.test(value)){
        const arr=value.trim().split(/\s+/).map(Number);
        if(arr.length!==3||!arr.every(x=>x>=0&&x<=1))return;
        value='#'+arr.map(x=>Math.round(x*255).toString(16).padStart(2,'0')).join('')
      }
    }else if(type==='textinput'){value=String(value??def).slice(0,64)}
    settings[key]=value;
    const input=controls[key];
    if(type==='bool')input.checked=value;
    else if(input.value!==String(value))input.value=value;
    if(labels[key])labels[key].value=value+row[6];
  }
  function sync(){
    if(!lab&&!subscribed&&settings.music==='player'&&window.wallpaperRegisterMediaPlaybackListener){
      subscribed=true;
      window.wallpaperRegisterMediaPlaybackListener(e=>{mediaState=e.state===(window.wallpaperMediaIntegration?.PLAYBACK_PLAYING??1)});
      window.wallpaperRegisterMediaPropertiesListener?.(e=>{mediaType=e.contentType||''});
      window.wallpaperRegisterMediaStatusListener?.(e=>{if(e.enabled===false){mediaState=false;mediaType=''}})
    }
    const live=settings.sky==='live';
    for(const key of ['city','privacy','status'])$(key).hidden=!live;
    controls.city.parentElement.hidden=!live;
    controls.localflights.parentElement.hidden=true;
    controls.wind.parentElement.hidden=live;
    window.WCApp?.layout();
  }
  function save(){
    if(!lab&&!usesNative)try{localStorage.setItem(storage,JSON.stringify(settings))}catch{}
  }
  function change(key,v){set(key,v);sync();save()}
  function jump(minutes){
    previewAt=minutes===null?0:Date.now();
    const d=new Date();d.setHours(Math.floor(minutes/60),minutes%60,52,0);
    previewStamp=d.getTime();buttons()
  }
  function buttons(){
    if(!lab)return;
    $('running').setAttribute('aria-pressed',String(!previewAt));
    $('shift').setAttribute('aria-pressed',String(!!previewAt))
  }
  function simulated(){
    if(!previewAt)return Date.now();
    const delta=(Date.now()-previewAt+7000)%35000;
    return previewStamp-7000+delta
  }
  if(lab){
    settings.light='sunset';settings.events='demo';
    const fit=button("Full screen",async()=>{
      try{if(document.fullscreenElement)await document.exitFullscreen();else await stage.requestFullscreen()}catch{}
    });
    fit.id='expand';pane.querySelector('header').append(fit);
  }
  for(const [key,name,type,def,a,b] of schema){
    if(!name){block(key);continue}
    if(type==='combo'){
      controls[key]=picker(name,key,a,settings[key],v=>change(key,v));continue
    }
    const label=document.createElement('label'),input=document.createElement('input');
    controls[key]=input;input.id=key;
    label.className='field';label.append(name);section.append(label);
    input.type=({slider:'range',color:'color',textinput:'text',bool:'checkbox'})[type];
    if(type==='slider'){
      input.min=a;input.max=b;input.step=1;label.classList.add('range');
      labels[key]=document.createElement('output');label.append(labels[key])
    }
    if(type==='textinput'){input.maxLength=64;input.placeholder='Enter city';input.autocomplete='off'}
    label.append(input);
    set(key,settings[key]);
    input.addEventListener('input',()=>change(key,type==='bool'?input.checked:input.value));
    if(key==='city'){
      note('Open-Meteo receives the city name and rounded city coordinates. Local sky works offline.','privacy');
      note('','status')
    }
  }
  if(lab){
    block('Preview');
    picker('Screen','ratio',{'32':'32∶9 · 7680 × 2160','21':'21∶9','16':'16∶9','4':'4∶3'},'32',v=>{
      stage.style.aspectRatio=(v==='4'?'4/3':v+'/9');window.WCApp?.layout()
    });
    section.append(controls.scene.parentElement,controls.flightboardx.parentElement,controls.flightboardy.parentElement);
    const row=document.createElement('div');row.className='twins';section.append(row);
    const normal=button('Local time',()=>jump(null));normal.id='running';
    const show=button('20:59 → 21:00',()=>jump(1259));show.id='shift';row.append(normal,show);
    note('Offline preview. Choose a scene to loop it, or select Automatic to resume. Flight and notice examples use sample data.');
    jump(1259);pane.hidden=false
  }else{
    if(!window.__frameBridge)try{for(const [k,v] of Object.entries(JSON.parse(localStorage.getItem(storage)||'{}')))set(k,v)}catch{}
    if(!inside)$("open").classList.remove("hidden")
  }
  function open(){
    if(lab||usesNative)return;
    pane.classList.toggle('left',settings.clockx>=55);
    pane.hidden=!pane.hidden;
    $('open').classList.toggle('hidden',inside||!pane.hidden)
  }
  $('open').onclick=$('close').onclick=open;
  document.addEventListener('keydown',e=>{if(e.key==='Escape'&&!pane.hidden&&!lab)open()});
  $('reset').onclick=()=>{
    for(const [key,row] of props)set(key,row[3]);
    if(lab){
      set('events','demo');set('light','sunset');set('scene','all');
      $('ratio').value='32';stage.style.aspectRatio='32/9';jump(1259)
    }
    save();sync()
  };
  if(!lab){
    window.wallpaperPropertyListener={
      applyUserProperties(batch){
        for(const [key,p] of Object.entries(batch||{})){
          if(props.has(key)){usesNative=true;set(key,p.value)}
        }
        if(usesNative){pane.hidden=true;$('open').classList.add('hidden')}
        sync()
      },
      applyGeneralProperties(props){
        if(Number(props?.fps)>0)wallFps=Number(props.fps)
      },
      setPaused(value){
        paused=!!value;
        if(paused){window.WCWeather.stop();window.WCFlights.stop()}
        else window.WCApp?.wake()
      }
    };
  }
  window.WCControls={
    settings,lab,open,clock:simulated,
    notify(text){$('status').textContent=text},
    dims(text){if($('dims').textContent!==text)$('dims').textContent=text},
    get noUI(){return usesNative||lab},
    get paused(){return paused||document.hidden},
    get fps(){return Math.min(wallFps,+settings.limit)},
    get eventPreview(){return settings.scene==='all'?'':settings.scene},
    get music(){return settings.music==='on'||(settings.music==='player'&&mediaState&&mediaType==='music')}
  };
  sync()
})();
