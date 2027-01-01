'use strict';
const LEN=12, RATE=24, COLORS=['#ffb562','#ff718d','#70beff','#75efce','#b093ff','#ffedc9'];
function demo(){return {wind:.76,light:1,tilt:0,word:'欢迎回来',events:[
 [0.55,410,250,.94,0,0,1],[2.73,210,227,.70,2,2,2],[3.36,618,309,.68,1,4,3],
 [5.41,468,191,1.04,0,1,4],[7.28,216,315,.61,1,3,5],[8.83,437,263,1,3,0,6],
 [1.83,0,0,1,4,0,7],[2.95,0,0,1,5,0,8],[5.82,0,0,1,6,0,9],[6.37,0,0,1,4,0,10],[8.67,0,0,1,5,0,11],[10.72,0,0,1,4,0,12]]}}
const clamp=(x,l=0,h=1)=>Math.max(l,Math.min(x,h)),phase=(t)=>((t+LEN)%LEN+LEN)%LEN;
function rise(x){x=clamp(x);return x*x*(3-2*x)}
const act=(a,x,y,z)=>rise(a/x)*rise((z-a)/(z-y));
async function engine(buf){const {instance:{exports:M}}=await WebAssembly.instantiate(buf,{env:{expf:Math.exp,sinf:Math.sin,cosf:Math.cos}});return M}
function setTex(M,i,data){new Uint8Array(M.memory.buffer,M.tex(i),data.length).set(data)}
function frame(M,p,t,width){M.start(width,t);let blink=0,gust=0,nod=0;
 for(const [start,x,y,s,type,color,id] of p.events){let a=phase(t-start);if(a>LEN-1.18)a-=LEN;
  if(type<4)M.add(x,y,a,s,type,color,id);
  if(type===4)blink=Math.max(blink,act(a,.108,.155,.328));
  if(type===5)gust=Math.max(gust,act(a,.48,.59,1.74));
  if(type===6)nod=Math.max(nod,act(a,.65,.82,1.65));}
 const ptr=M.paint(p.wind,p.light,p.tilt,blink,gust,nod);return new Uint8ClampedArray(M.memory.buffer,ptr,width*(width*9/16)*4)}
