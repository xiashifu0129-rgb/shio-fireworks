const $=id=>document.getElementById(id);
const symbols={play:'M7 4L20 12 7 20Z',pause:'M8 5V19M16 5V19',sound:'M3 9H7L12 5V19L7 15H3ZM15 9Q19 12 15 15M18 6Q25 12 18 18',mute:'M3 9H7L12 5V19L7 15H3ZM16 10L21 15M16 15L21 10',save:'M3 7H7L9 4H15L17 7H21V20H3ZM16 13A4 4 0 1 1 8 13A4 4 0 1 1 16 13',wide:'M3 9V4H9M15 4H21V9M21 15V20H15M9 20H3V15',inspect:'M3 3H21V21H3ZM9 3Q13 13 9 21M15 3Q20 13 15 21M3 9Q12 6 21 9M3 15Q12 12 21 15',home:'M5 5V19M19 5L8 12 19 19Z',undo:'M8 6L3 11 8 16M3 11H14Q21 11 21 18',clearAll:'M3 6H21M7 6L8 21H16L17 6M9 3H15',demo:'M3 10A9 9 0 1 1 4 17M3 4V10H9M10 8L16 12 10 16Z',project:'M8 6L2 12 8 18M16 6L22 12 16 18M14 4L10 20',wink:'M2 11Q12 19 22 11M5 13L3 16M10 15L9 18M15 15L16 18M19 13L21 16',windy:'M2 8H12A3 3 0 1 0 9 5 M5 12H19A2.5 2.5 0 1 0 16.5 9.5 M2 16H13A2.5 2.5 0 1 1 10.5 18.5',bow:'M8 15Q16 15 16 8C16 1 4 1 4 8L2 12 4 13 5 16 8 15 8 20 M21 9Q21 17 14 20M15 16L13 20 18 21',help:'M12 1L14.5 9.5 23 12 14.5 14.5 12 23 9.5 14.5 1 12 9.5 9.5Z',launch:'M4 20L18 6M9 6H18V15',0:'M12 19V10M12 12Q6 6 2 16M12 12Q5 2 4 9M12 12Q11 3 8 3M12 12Q13 3 17 4M12 12Q21 2 22 12M12 12Q19 9 21 18M12 12Q6 12 7 20M12 12Q16 12 16 20',1:'M12 2V8M12 16V22M2 12H8M16 12H22M4 4L9 9M15 15L20 20M4 20L9 15M15 9L20 4M8 3L9 6M16 3L15 6M3 8L6 9M3 16L6 15M16 21L15 18M8 21L9 18M21 8L18 9M21 16L18 15',2:'M22 12A10 10 0 1 1 2 12A10 10 0 1 1 22 12M17.5 12A5.5 5.5 0 1 1 6.5 12A5.5 5.5 0 1 1 17.5 12M12 11V13',3:'M3 4H16M10 4V20M6 20H14M18 8L19.6 13 23 14 19.6 15 18 20 16.4 15 13 14 16.4 13Z'};
const icon=name=>`<svg class="svg" aria-hidden="true" viewBox="0 0 24 24"><path d="${symbols[name]}"/></svg>`;
const types=['金柳','花球','双环','星字','眨眼','起风','点头'],cols=['琥珀','蔷薇','冰蓝','薄荷','藤紫','月白'],keys=['wind','light','tilt'],delay=[.85,.61,.55,1.28,.122,.47,.704];
let score=demo(),stack=[],selected=-1,kind=0,tone=0,serial=12,elapsed=0,baseTime=0,playing=false,ready=false,mesh=false,mode=0,quality=800,slow=0,fast=0,previous=-100,muted=true,ac,source,loop,dirty=true,bus,tm,backTimer,lastWord='',defaultWord,M;
const art=$('art'),view=art.getContext('2d',{alpha:false}),overlay=$('scope').getContext('2d'),lane=$('seek'),notices=$('toast'),stage=$('screenBox');
const on=(id,fn)=>$(id).onclick=fn,press=(el,v)=>el.setAttribute('aria-pressed',String(v));
function toast(msg){notices.textContent=msg;notices.classList.add('on');clearTimeout(tm);tm=setTimeout(()=>notices.classList.remove('on'),1800)}
function controls(){for(const id of ['save','wide','inspect','home','undo','clearAll','demo','project','wink','windy','bow'])$(id).innerHTML=icon(id)+`<span>${$(id).textContent}</span>`;
 $('hint').innerHTML=icon('help')+'<span>点左侧夜空放烟花，点她眨眼。拖时间轴可逐帧看。</span>';
 for(let i=0;i<4;i++){let b=document.createElement('button');b.innerHTML=icon(i)+types[i];b.onclick=()=>{kind=i;paletteUI()};$('types').append(b)}
 COLORS.forEach((c,i)=>{let b=document.createElement('button');b.title=cols[i];b.setAttribute('aria-label',cols[i]);b.style.setProperty('--col',c);b.onclick=()=>{tone=i;paletteUI()};$('colors').append(b)});
 paletteUI();refresh();audioTitle();playTitle();
}
function paletteUI(){[...$('types').children].forEach((b,i)=>press(b,i===kind));[...$('colors').children].forEach((b,i)=>press(b,i===tone));$('field').hidden=kind!==3;$('fire').innerHTML=icon('launch')+'发射 · '+cols[tone]+types[kind]}
function audioTitle(){$('sound').innerHTML=icon(muted?'mute':'sound')+(muted?'声音关':'声音开');press($('sound'),!muted)}
function playTitle(){$('play').innerHTML=icon(playing?'pause':'play');$('play').setAttribute('aria-label',playing?'暂停':'播放')}
function clock(){return playing?phase((performance.now()-baseTime)/1000):elapsed}
function tick(){let v=elapsed/LEN*100;$('needle').style.left=v+'%';$('pos').textContent=elapsed.toFixed(2).padStart(5,'0');lane.setAttribute('aria-valuenow',elapsed.toFixed(3))}
function lanes(){const a=$('skyLane'),b=$('actLane');a.replaceChildren();b.replaceChildren();let hit;
 for(const e of score.events){let [t,x,y,s,k,c,id]=e,act=k>=4,tint=act?'#9edce2':COLORS[c],len=[1.88,1.38,1.17,2.35,.52,1.37,1.47][k];
  let tag=document.createElement('div');tag.className='tag';tag.style.cssText=`left:${t/LEN*100}%;width:${100*len/LEN}%;color:${tint};background:linear-gradient(90deg,${tint}40,${tint}0b)`;
  tag.innerHTML=icon(act?['wink','windy','bow'][k-4]:k)+(len>1.35?`<span>${types[k]}</span>`:'');
  if(id===selected){hit=e;tag.style.outline='1px solid #ffdeab';tag.style.outlineOffset='-1px';tag.style.zIndex='2'}(act?b:a).append(tag)}
 $('selectBar').hidden=!hit;if(hit)$('what').textContent=types[hit[4]]+'  '+hit[0].toFixed(2)+'s';$('count').textContent=String(score.events.length).padStart(2,'0')+' / 24';$('undo').disabled=!stack.length;tick()}
function labels(){for(let k of keys)$(k+'N').value=(k==='tilt'?(score[k]*5.4).toFixed(1)+'°':Math.round(score[k]*100)+'%')}
function refresh(){for(const k of keys)$(k).value=Math.round(score[k]*100);labels();$('letter').value=score.word;lanes()}
function keep(){let now=JSON.stringify(score);if(stack.at(-1)!==now)stack.push(now);if(stack.length>40)stack.shift();$('undo').disabled=false}
function glyphs(){if(lastWord===score.word)return;if(score.word==='欢迎回来'&&defaultWord){setTex(M,3,defaultWord);M.lettering(4);lastWord=score.word;return}let cw=document.createElement('canvas');cw.width=480;cw.height=120;let cc=cw.getContext('2d');cc.fillStyle='black';cc.fillRect(0,0,480,120);cc.fillStyle='white';cc.textBaseline='middle';cc.textAlign='center';cc.font='500 94px sans-serif';let chars=Array.from(score.word);
 chars.forEach((c,i)=>cc.fillText(c,60+120*i,60,111));setTex(M,3,cc.getImageData(0,0,480,120).data);M.lettering(chars.length);lastWord=score.word}
function inspectGrid(){let c=overlay,uv=new Float32Array(M.memory.buffer,M.inspect(),19*23*2);c.clearRect(0,0,960,540);c.save();c.scale(960/1664,960/1664);c.lineWidth=1.35;c.strokeStyle='rgba(157,246,234,.46)';c.beginPath();for(let j=0;j<23;j++)for(let i=0;i<19;i++){let n=(j*19+i)*2;if(i<18){c.moveTo(uv[n],uv[n+1]);c.lineTo(uv[n+2],uv[n+3])}if(j<22){c.moveTo(uv[n],uv[n+1]);c.lineTo(uv[n+38],uv[n+39])}}c.stroke();
 for(let i=0;i<uv.length;i+=2){let u=uv[i],v=uv[i+1],flex=u>1400&&v>210&&v<600;c.fillStyle=flex?'#ffbb83':'#bafdf5';c.fillRect(u-2.4,v-2.4,4.8,4.8)}c.restore();
 c.fillStyle='#0c1422db';c.fillRect(18,17,260,54);c.font='16px monospace';c.fillStyle='#a7ede2';c.fillText('UV  /  19 × 23     '+elapsed.toFixed(2)+' s',32,40);c.fillStyle='#ffd7a9';c.font='14px sans-serif';c.fillText('形变采样 · 橘色标记发梢区域',32,60)}
function draw(){if(!ready)return;glyphs();let width=mode===0?quality:mode===1?640:1280,st=performance.now();let buf=frame(M,score,elapsed,width);if(art.width!==width){art.width=width;art.height=width*9/16}view.putImageData(new ImageData(buf,width,width*9/16),0,0);if(mesh)inspectGrid();tick();
 if(mode===0&&playing){let dur=performance.now()-st;slow=dur>42?slow+1:Math.max(0,slow-1);fast=dur<26?fast+1:0;if(slow>=5&&quality>640){quality-=160;slow=fast=0}if(fast>=48&&quality<960){quality+=160;slow=fast=0}}
}
function haltAudio(){if(source){try{source.stop()}catch{}source.disconnect();source=null}}
function syncSound(){haltAudio();if(!ac||muted||!playing)return;try{if(dirty||!loop){let b=soundscore(score);loop=ac.createBuffer(2,NS,SR);b.forEach((v,i)=>loop.getChannelData(i).set(v));dirty=false}
 source=ac.createBufferSource();source.buffer=loop;source.loop=true;source.connect(bus);source.start(0,clock());}catch{muted=true;audioTitle();toast('此浏览器未能启用音效')}}
async function switchSound(){try{if(muted){if(!ac){ac=new (window.AudioContext||window.webkitAudioContext)();bus=ac.createGain();bus.gain.value=.8;bus.connect(ac.destination)}await ac.resume();muted=false;syncSound()}else{muted=true;haltAudio()}audioTitle()}catch{muted=true;audioTitle();toast('声音不可用，仍可播放画面')}}
function play(v){if(!ready)return;elapsed=clock();playing=v;playTitle();baseTime=performance.now()-elapsed*1000;syncSound();draw()}
function seek(t){elapsed=phase(t);baseTime=performance.now()-elapsed*1000;draw()}
function loopDraw(t){if(playing&&t-previous>=39){previous=t;elapsed=clock();draw()}requestAnimationFrame(loopDraw)}
function changed(){dirty=true;refresh();syncSound();draw()}
function insert(k,x=400,y=241){if(!ready)return;if(score.events.length>=24){toast('本轮已有 24 个事件，可先删除或清空');return}
 if(k===3){let word=giveText($('letter').value);if(word!==score.word){keep();score.word=word;lastWord=''}let half=Math.min(296,Array.from(word).length*89+13);x=clamp(x,half,876-half)}
 keep();let t=clock();if(k<4&&playing)t=phase(t+.32);t=phase(Math.round(t*24)/24);let id=++serial;score.events.push([t,Math.round(x),Math.round(y),k<4?.94:1,k,tone,id]);selected=playing?-1:id;
 if(!playing){elapsed=phase(t+delay[k]);}changed();if(!playing)toast('已加入 '+types[k]+' · 暂停预览')}
function one(id){return score.events.findIndex(x=>x[6]===id)}
function modify(dt){let i=one(selected);if(i<0)return;keep();if(dt===null){score.events.splice(i,1);selected=-1}else{let e=score.events[i];e[0]=phase(e[0]+dt);seek(e[0]+delay[e[4]])}changed()}
function restore(obj){score=obj;selected=-1;lastWord='';serial=Math.max(12,...score.events.map(e=>e[6]));changed()}
function dialog(isPrint){if(!ready)return;play(false);$('modalTitle').textContent=isPrint?'这一帧 · 汐夜':'编排码';$('print').hidden=!isPrint;$('codes').hidden=isPrint;
 if(isPrint){let canv=document.createElement('canvas');canv.width=1664;canv.height=936;canv.getContext('2d').putImageData(new ImageData(frame(M,score,elapsed,1664),1664,936),0,0);let link=canv.toDataURL('image/png');$('photo').src=link;$('download').href=link;$('download').download='汐夜_'+elapsed.toFixed(2)+'.png'}else{$('code').value=encodeScore(score);$('codeMsg').textContent=''}$('modal').showModal()}
function theater(on){document.body.classList.toggle('theater',on);clearTimeout(backTimer);$('back').classList.remove('fade');if(on){if(!playing)play(true);backTimer=setTimeout(()=>$('back').classList.add('fade'),1350)}}
function wire(){on('play',()=>{if(!playing){selected=-1;lanes()}play(!playing)});on('home',()=>{selected=-1;lanes();seek(0);syncSound()});on('inspect',()=>{mesh=!mesh;press($('inspect'),mesh);overlay.clearRect(0,0,960,540);draw()});on('quality',()=>{mode=(mode+1)%3;$('quality').textContent=['自动','省电','高清'][mode];draw()});on('sound',switchSound);
 on('wide',()=>theater(true));on('back',()=>theater(false));on('save',()=>dialog(true));on('project',()=>dialog(false));on('close',()=>$('modal').close());
 on('copy',()=>{let a=$('code');a.focus();a.select();a.setSelectionRange(0,a.value.length);let ok=false;try{ok=document.execCommand('copy')}catch{}$('codeMsg').textContent=ok?'已复制。':'已选中，请长按复制。'});
 on('load',()=>{let obj;try{obj=decodeScore($('code').value)}catch{$('codeMsg').textContent='编排码不完整或不属于这个版本。';return}keep();restore(obj);$('modal').close();seek(0);play(true)});
 on('fire',()=>insert(kind));['wink','windy','bow'].forEach((n,i)=>on(n,()=>insert(i+4)));
 on('remove',()=>modify(null));on('earlier',()=>modify(-.1));on('later',()=>modify(.1));on('undo',()=>{if(stack.length)restore(JSON.parse(stack.pop()))});
 on('clearAll',()=>{keep();play(false);score.events=[];selected=-1;seek(0);changed();toast('已清空，点撤销可以找回')});on('demo',()=>{keep();restore(demo());seek(0);play(true)});
 on('reset',()=>{keep();Object.assign(score,{wind:.76,light:1,tilt:0});refresh();draw()});
 $('letter').onchange=()=>{let t=giveText($('letter').value);if(score.word!==t){keep();score.word=t;lastWord='';for(const e of score.events)if(e[4]===3){let h=Math.min(296,Array.from(t).length*89+13);e[1]=clamp(e[1],h,876-h)}changed()}$('letter').value=t};
 for(let k of keys){let sliding=false;$(k).oninput=()=>{if(!sliding){keep();sliding=true}score[k]=Number($(k).value)/100;labels();if(!playing)draw()};$(k).onchange=()=>sliding=false}
 stage.onpointerdown=e=>{if(!ready||e.button!==0||$('modal').open)return;if(document.body.classList.contains('theater')){theater(false);return}
 let r=art.getBoundingClientRect(),x=(e.clientX-r.left)*1664/r.width,y=(e.clientY-r.top)*936/r.height;if(x>=916){insert(4);return}insert(kind,clamp(x,100,798),clamp(y,102,497))};
 let dragging=false,moved=false,initial=0;
 function scrub(e){let r=lane.getBoundingClientRect(),p=clamp((e.clientX-r.left-lane.clientLeft)/lane.clientWidth),t=Math.min(11.95833,Math.round(p*288)/24);seek(t)}
 lane.onpointerdown=e=>{if(!ready)return;play(false);lane.setPointerCapture(e.pointerId);dragging=true;initial=e.clientX;moved=false;selected=-1;lanes();scrub(e)};
 lane.onpointermove=e=>{if(!dragging)return;if(Math.abs(e.clientX-initial)>3)moved=true;if(moved)scrub(e)};
 lane.onpointercancel=()=>dragging=false;lane.onpointerup=e=>{if(!dragging)return;dragging=false;if(!moved){let r=lane.getBoundingClientRect(),t=clamp((e.clientX-r.left-lane.clientLeft)/lane.clientWidth)*LEN,y=e.clientY-r.top;if(y<20)return;let a=score.events.filter(x=>(x[4]>=4)===(y>52));let dist=x=>Math.abs(x[0]-t);a.sort((l,r)=>dist(l)-dist(r));let ev=a[0];if(ev&&dist(ev)<.58){selected=ev[6];seek(ev[0]+delay[ev[4]]);lanes()}}};
 document.addEventListener('visibilitychange',()=>{if(document.hidden&&playing)play(false)});
 document.addEventListener('keydown',e=>{if($('modal').open||['INPUT','TEXTAREA'].includes(e.target.tagName))return;if(e.key==='Escape')theater(false);if(e.code==='Space'&&e.target.tagName!=='BUTTON'){e.preventDefault();$('play').click()}if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();play(false);seek(elapsed+(e.key==='ArrowRight'?1:-1)/RATE)}});
}
async function loadTex(i,url){let img=new Image();await new Promise((resolve,reject)=>{img.onload=resolve;img.onerror=()=>reject(Error('图片资源未能解码'));img.src=url});let b=document.createElement('canvas');b.width=img.naturalWidth;b.height=img.naturalHeight;let ctx=b.getContext('2d');ctx.drawImage(img,0,0);setTex(M,i,ctx.getImageData(0,0,b.width,b.height).data);b.width=b.height=0}
async function boot(){controls();M=await engine(Uint8Array.from(atob(assets.wasm),x=>x.charCodeAt(0)));for(let i=0;i<4;i++)await loadTex(i,assets.pics[i]);defaultWord=new Uint8Array(M.memory.buffer,M.tex(3),480*120*4).slice();M.lettering(4);lastWord='欢迎回来';$('status').hidden=true;ready=true;wire();seek(0);play(true);requestAnimationFrame(loopDraw)}
boot().catch(err=>{$('status').hidden=false;$('status').textContent='未能启动，请用支持 WebAssembly 的浏览器打开。\n'+err.message;console.error(err)});
