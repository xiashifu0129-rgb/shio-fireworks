// Paired with the offline renderer. No filenames or executable expressions in a score.
function giveText(str){return Array.from(str.trim().replace(/[\x00-\x1f\x7f]/g,'')).slice(0,4).join('')||'欢迎回来'}
function encodeScore(p){const bytes=new TextEncoder().encode(JSON.stringify(p));return 'SHIO1.'+btoa(String.fromCharCode(...bytes))}
function decodeScore(s){s=s.trim().replace(/\s+/g,'');if(!s.startsWith('SHIO1.')||s.length>5000)throw Error();let p=JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(s.slice(6)),x=>x.charCodeAt(0))));
 if(typeof p.word!=='string'||p.word!==giveText(p.word)||!['wind','light','tilt'].every(k=>Number.isFinite(p[k]))||p.tilt<-.58||p.tilt>.85||Math.min(p.light,p.wind)<0||Math.max(p.light,p.wind)>1.5||!Array.isArray(p.events)||p.events.length>24)throw Error();
 let ids=new Set();for(let e of p.events){if(!Array.isArray(e)||e.length!==7||!e.every(Number.isFinite))throw Error();let [t,x,y,r,k,c,id]=e;if(![k,c,id].every(Number.isInteger)||t<0||t>=12||x<0||x>860||y<0||y>565||r<.25||r>1.2||k<0||k>6||c<0||c>=6||id<0||id>480000||ids.has(id))throw Error();ids.add(id)}
 return {wind:p.wind,light:p.light,tilt:p.tilt,word:p.word,events:p.events}}
