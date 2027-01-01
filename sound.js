// Designed sound, no music or recorded samples. Mix the same 12-second loop for web and MP4.
const SR=32000,NS=LEN*SR;
const soundBank=new Map();
function fxSeed(n){return ()=>{n^=n<<13;n^=n>>>17;n^=n<<5;return n/2147483648}}
function effect(kind){
 if(soundBank.has(kind))return soundBank.get(kind);
 let R=fxSeed(81773+kind*971),buf=new Float32Array(SR*3),lo=0,mid=0,hi=0,b=0,k=Math.PI*2;
 for(let i=0;i<buf.length;i++){
  let t=i/SR,x=R();hi+=(x-hi)*.68;mid+=(x-mid)*.116;lo+=(x-lo)*.029;b+=(x-b)*.008;
  if(kind===5){buf[i]=(lo-b+.21*(mid-lo))*.245*act(t,.49,.64,1.86);continue}
  if(t<.70){let hz=kind===2?1540:1020;buf[i]=(.008*Math.sin(k*(t*hz-329*t*t+Math.sin(t*20)*.27))+.041*(mid-lo))*act(t,.19,.33,.72)}
  let z=t-.76;
  if(z>0){let thump=(kind===0?65:kind===1?85:kind===2?112:74),s=(t-1)*3;
   buf[i]+=((.21*Math.sin(k*(thump*z+1.77*(1-Math.exp(-45*z))))+.14*Math.sin(k*(thump*1.86*z+1.15*(1-Math.exp(-21*z)))))*Math.exp(-8.8*z)*rise(z/.006)+(.46*b+.86*(lo-b)+.49*(mid-lo)*Math.exp(-10*z)+.22*(hi-mid)*Math.exp(-24*z))*Math.exp(-4.6*z)*rise(z/.0018));}
 }
 if(kind!==5){for(let i=0;i<(kind===3?221:115);i++){
  let q=R()*.5+.5,from=Math.floor((1.05+q*1.59)*SR),a=.085*(1-q*.74)*(.55+.45*R());let h=0;
  for(let m=0;m<720;m++){let x=R();h+=(x-h)*.47;buf[from+m]+=a*(x-h*.53)*Math.exp(-m/126)}
 }}
 soundBank.set(kind,buf);return buf;
}
let river;
function ambience(){if(river)return river;river=[];let k=2*Math.PI;
 for(let channel=0;channel<2;channel++){
  const R=fxSeed(9617+channel*55),buf=new Float32Array(NS);let l=0,b=0,m=0,h=0;river.push(buf);
  for(let i=0;i<NS;i++){let p=i/NS,t=p*k,x=R();h+=(x-h)*.38;m+=(x-m)*.067;l+=(x-l)*.012;b+=(x-b)*.003;
   let strength=.61+.18*Math.sin(5*t+.1*channel)+.17*Math.cos(8*t+channel*.3)+.16*Math.cos(11*t+1.8);
   buf[i]=(.12*(l-b)+strength*(.086*(m-l)+.017*(h-m)+.19*b))*rise(Math.min(i,NS-i)/500)}
  for(let j=0;j<560;j++){
   let from=Math.floor((R()+1)*NS*.5),f=485+1022*(R()+1),a=.0065*(1+R())**2*(.63+.36*Math.cos(k*8*from/NS));
   for(let i=0;i<976;i++){let u=i/SR;buf[(i+from)%NS]+=a*Math.sin(k*f*u*(1+4*u))*Math.exp(-139*u)*rise(u/.002)}
  }
 }
 return river;
}
function soundscore(p){let [A,B]=ambience().map(x=>x.slice());for(let [when,x,y,size,kind,col,id] of p.events){if(kind===4||kind===6)continue;
 let src=effect(kind),pos=kind===5?.58:x/1664,from=Math.round(phase(when-(kind===5?0:.39))*SR),sz=size*(kind===5?.75:.78),delay=3080+(id%4)*317;
 for(let n=0;n<src.length;n++){let i=(n+from)%NS,v=src[n]*sz;
  A[i]+=v*(1.03-pos*.35);B[(i+9)%NS]+=v*(.68+pos*.37);A[(i+delay)%NS]+=.174*v;B[(i+delay+776)%NS]+=.21*v;
 }}
 for(let buf of [A,B])for(let n=0;n<NS;n++)buf[n]=.88*buf[n]/(1+.84*Math.abs(buf[n]));
 return [A,B]}
