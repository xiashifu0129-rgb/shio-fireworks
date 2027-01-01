// Run in private workspace: node export.cjs OUTPUT.mp4 [score.txt] [640|960|1280|1664]
'use strict';
const fs=require('node:fs'),vm=require('node:vm'),{spawn,spawnSync}=require('node:child_process'),{once}=require('node:events');
for(const f of ['runtime.js','code.js','sound.js'])vm.runInThisContext(fs.readFileSync(f,'utf8'));
async function run(){const [target,script,res]=process.argv.slice(2);if(!target||!target.endsWith('.mp4')||target.startsWith('-')||fs.existsSync(target))throw Error('需指定一个新的 MP4 文件名');
 const p=script?decodeScore(fs.readFileSync(script,'utf8')):demo(),w=Number(res||1280),h=w*9/16;if(![640,960,1280,1664].includes(w))throw Error('分辨率不支持');
 const d=fs.mkdtempSync(require('node:os').tmpdir()+'/shio-');try{
 const M=await engine(fs.readFileSync('art/engine.wasm'));
 const gen=spawnSync('python',['atlas.py',d,p.word],{stdio:'inherit'});if(gen.status)throw Error('图集准备失败');
 for(let i=0;i<4;i++)setTex(M,i,fs.readFileSync(`${d}/${i}.bin`));M.lettering(Array.from(p.word).length);
 const [left,right]=soundscore(p),pcm=new Float32Array(NS*2);for(let i=0;i<NS;i++){pcm[i*2]=left[i];pcm[i*2+1]=right[i]}fs.writeFileSync(d+'/audio.f32',new Uint8Array(pcm.buffer));
 const ff=spawn('ffmpeg',['-nostdin','-v','error','-f','rawvideo','-pix_fmt','rgba','-s',`${w}x${h}`,'-framerate','24','-i','pipe:0','-f','f32le','-ar',String(SR),'-ac','2','-i',d+'/audio.f32','-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p','-c:v','libx264','-threads','2','-preset','veryfast','-crf','15','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:a','aac','-b:a','160k','-movflags','+faststart','-n',target],{stdio:['pipe','inherit','inherit']});const finished=once(ff,'close');
 for(let i=0;i<LEN*RATE;i++){if(!ff.stdin.write(Buffer.from(frame(M,p,i/RATE,w))))await once(ff.stdin,'drain');if(i%96===0)console.log(i,'/ 288')}
 ff.stdin.end();const [exit]=await finished;if(exit!==0)throw Error('编码失败');
 }finally{fs.rmSync(d,{recursive:true,force:true})}}
run().catch(err=>{console.error(err.message||'请检查编排码');process.exitCode=1});
