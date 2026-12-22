import http from 'node:http';
import {readFile} from 'node:fs/promises';
const page = await readFile(new URL('./index.html',import.meta.url));
const target = 'http://192.168.4.1/data';
http.createServer(async(req,res)=>{
 const path=new URL(req.url,'http://localhost').pathname;
 if(path==='/data'){
  try{const r=await fetch(target,{signal:AbortSignal.timeout(1500),cache:'no-store'});if(!r.ok)throw Error('ESP32 HTTP '+r.status);let d=await r.json();if(!Number.isFinite(d.distance)||typeof d.mpu!=='boolean')throw Error('Unexpected firmware response');res.writeHead(200,{'Content-Type':'application/json','Cache-Control':'no-store'});res.end(JSON.stringify(d));}
  catch(e){res.writeHead(503,{'Content-Type':'application/json','Cache-Control':'no-store'});res.end(JSON.stringify({error:'Connect Mac Wi-Fi to ECHO-VISION and confirm ESP32 /data is available'}));}return;
 }
 if(path==='/'||path==='/index.html'){res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});res.end(page);return;}
 res.writeHead(404);res.end();
}).listen(5180,'127.0.0.1',()=>console.log('ECHO LIVE: http://localhost:5180/ — connect Mac Wi-Fi to ECHO-VISION'));
