// Click-only fallback for wallpaper hosts with no native project controls.
(() => {
  'use strict';
  if (!(window.wallpaperGetUtilities || window.wallpaperRegisterMediaPlaybackListener ||
        window.wallpaperRegisterAudioListener)) return;
  const $=id=>document.getElementById(id);
  const el=(kind,parent,cls)=>{
    const item=document.createElement(kind);
    if(cls)item.className=cls;
    parent.append(item);
    return item
  };
  function button(parent,text,action){
    const b=el('button',parent);
    b.type='button';b.textContent=text;b.onclick=action;return b
  }
  const panel=$('panel'), sections=Array.from($('options').children);
  const tabs=el('nav',panel),picker=el('div',panel,'picker');
  panel.insertBefore(tabs,$('options'));
  panel.insertBefore(picker,panel.querySelector('footer'));
  panel.classList.add('desktop');
  function choose(i){
    picker.hidden=true;$('options').hidden=false;
    sections.forEach((s,j)=>{
      s.hidden=i!==j;
      tabs.children[j].setAttribute('aria-pressed',String(i===j))
    })
  }
  sections.forEach((s,i)=>button(tabs,s.querySelector('h2').textContent,()=>choose(i)));
  choose(0);
  function open(input){
    $('options').hidden=true;picker.hidden=false;
    const i=sections.indexOf(input.closest('section'));
    picker.replaceChildren();
    el('h2',picker).textContent=input.parentElement.firstChild.textContent;
    const done=value=>{
      if(value!==undefined){
        input.value=value;
        input.dispatchEvent(new Event(input.tagName==='SELECT'?'change':'input',{bubbles:true}))
      }
      choose(i)
    };
    if(input.tagName==='SELECT'){
      const options=Array.from(input.options);
      if(options.length<=9){
        for(const opt of options)button(picker,opt.textContent,()=>done(opt.value)).setAttribute('aria-pressed',String(opt.selected))
      }else{
        const grid=el('div',picker,'pages'),bar=el('div',picker,'pager');
        let page=Math.floor(input.selectedIndex/8);
        const render=()=>{
          grid.replaceChildren();
          for(const opt of options.slice(page*8,(page+1)*8))
            button(grid,opt.textContent,()=>done(opt.value)).setAttribute('aria-pressed',String(opt.selected));
          counter.textContent=(page+1)+' / '+Math.ceil(options.length/8);
          prev.disabled=page<=0;next.disabled=(page+1)*8>=options.length
        };
        const prev=button(bar,'‹ Back',()=>{page--;render()}),counter=el('span',bar);
        const next=button(bar,'Next ›',()=>{page++;render()});
        render()
      }
    }else if(input.type==='color'){
      const swatches=el('div',picker,'swatches');
      for(const col of ['#a7dff8','#71fcfc','#36baff','#4375fe','#bba2ff','#ff9fe9','#ff6b91','#ff5055',
        '#ff8b38','#ffbe56','#ffef75','#f9ffd9','#a3ff4a','#39ff88','#42f4cd','#ffffff']){
        const b=button(swatches,'',()=>done(col));
        b.style.backgroundColor=col;b.title=col
      }
    }else{
      const text=el('output',picker);
      text.textContent=input.value;
      const keys=el('div',picker,'keyboard');
      for(const key of 'QWERTYUIOPASDFGHJKLZXCVBNM-ÄÖÜ')
        button(keys,key,()=>{if(text.textContent.length<64)text.textContent+=key});
      button(picker,'Space',()=>{if(text.textContent.length<64)text.textContent+=' '});
      button(picker,'⌫',()=>{text.textContent=text.textContent.slice(0,-1)});
      button(picker,'Clear',()=>{text.textContent=''});
      button(picker,'Use city',()=>done(text.textContent.trim())).setAttribute('aria-pressed','true')
    }
    button(picker,'Cancel',()=>done())
  }
  const update=[];
  for(const input of panel.querySelectorAll('select, input[type=color], input[type=text]')){
    const b=button(input.parentElement,'',()=>open(input));
    input.style.display='none';
    update.push(()=>{
      if(input.tagName==='SELECT')b.textContent=input.selectedOptions[0]?.textContent||'Choose';
      else if(input.type==='color'){b.style.backgroundColor=input.value;b.className='swatch'}
      else b.textContent=input.value||'Choose city'
    })
  }
  const sync=()=>update.forEach(refresh=>refresh());
  sync();panel.addEventListener('change',sync);panel.addEventListener('input',sync);
  $('reset').addEventListener('click',()=>{choose(0);sync()});
  $('close').addEventListener('click',()=>choose(0));
})();
