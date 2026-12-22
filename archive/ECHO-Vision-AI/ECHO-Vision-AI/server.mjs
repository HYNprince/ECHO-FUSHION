import http from 'node:http';
import {readFile} from 'node:fs/promises';
const base=new URL('./',import.meta.url);
const target=process.env.ECHO_TARGET || 'http://192.168.4.1/data';
const port=Number(process.env.PORT||5173);
const send=(res,status,type,body)=>{res.writeHead(status,{'Content-Type':type,'Cache-Control':'no-store'});res.end(body);};
const server=http.createServer(async(req,res)=>{
 const path=new URL(req.url,'http://localhost').pathname;
 if(path==='/data'){
  try{const r=await fetch(target,{signal:AbortSignal.timeout(1500),cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);const d=await r.json();if(!Number.isFinite(d.distance)||typeof d.mpu!=='boolean')throw Error('Unexpected firmware response');send(res,200,'application/json',JSON.stringify(d));}catch(e){send(res,503,'application/json',JSON.stringify({error:e.message}));}return;
 }
 if(path==='/ai/status'){
  try{for(const f of ['models/pose.task','models/objects.tflite','node_modules/@mediapipe/tasks-vision/vision_bundle.mjs'])await readFile(new URL(f,base));send(res,200,'application/json',JSON.stringify({ready:true}));}catch{send(res,200,'application/json',JSON.stringify({ready:false}));}return;
 }
 if(path==='/ai/vision_bundle.mjs'||/^\/ai\/wasm\/[\w.-]+\.(?:js|wasm)$/.test(path)||path==='/ai/models/pose.task'||path==='/ai/models/objects.tflite'){
  const file=path.startsWith('/ai/models/')?path.slice(4):'node_modules/@mediapipe/tasks-vision/'+path.slice(4);
  try{send(res,200,path.endsWith('.wasm')?'application/wasm':/\.(?:mjs|js)$/.test(path)?'text/javascript; charset=utf-8':'application/octet-stream',await readFile(new URL(file,base)));}catch{send(res,404,'text/plain','Missing AI asset. Run npm install and npm run setup while online.');}return;
 }
 if(path==='/'||path==='/index.html'){send(res,200,'text/html; charset=utf-8',await readFile(new URL('index.html',base)));return;}
 if(/^\/vendor\/[\w.-]+\.js$/.test(path)){
  try{send(res,200,'text/javascript; charset=utf-8',await readFile(new URL('node_modules/three/build/'+path.split('/').pop(),base)));}catch{send(res,404,'text/plain','Three.js missing. Run npm install while connected to internet.');}return;
 }
 send(res,404,'text/plain','Not found');
});
try{await readFile(new URL('node_modules/three/build/three.module.js',base));}catch{console.warn('Three.js not installed. Run npm install with internet before connecting to ECHO-VISION.');}
server.on('error',e=>{console.error(e.code==='EADDRINUSE'?'Port 5173 is busy. Stop the original server with Ctrl+C, then run node server.mjs again.':e.message);process.exitCode=1;});
server.listen(port,'127.0.0.1',()=>console.log(`ECHO Vision Pro Live: http://localhost:${port}/`));
