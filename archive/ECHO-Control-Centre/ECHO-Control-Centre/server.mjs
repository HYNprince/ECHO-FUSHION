import http from 'node:http';
import {readFile} from 'node:fs/promises';
const port=5180;
const html=await readFile(new URL('./index.html',import.meta.url));
const device=process.env.ECHO_DEVICE || 'http://192.168.4.1';
const send=(res,status,body,type='application/json')=>{res.writeHead(status,{'Content-Type':type,'Cache-Control':'no-store'});res.end(body)};
http.createServer(async(req,res)=>{
 try{
  const path=new URL(req.url,'http://localhost').pathname;
  if(path==='/'&&req.method==='GET')return send(res,200,html,'text/html; charset=utf-8');
  if(path==='/api/data'&&req.method==='GET'){
   const r=await fetch(device+'/data',{signal:AbortSignal.timeout(1800)});if(!r.ok)throw Error('Device HTTP '+r.status);const d=await r.json();if(typeof d.seq!=='number'||typeof d.mpu!=='boolean'||typeof d.distance!=='number')throw Error('Unexpected firmware response');return send(res,200,JSON.stringify(d));
  }
  if(path==='/api/control'&&req.method==='POST'){
   let body='';for await(const c of req){body+=c;if(body.length>1024)return send(res,413,'{}')}
   const p=new URLSearchParams(body);const a=p.get('action');if(!['baseline','neutral','stop'].includes(a))return send(res,400,JSON.stringify({message:'Only monitoring controls are supported'}));
   const r=await fetch(device+'/control',{method:'POST',body:new URLSearchParams({action:a}),signal:AbortSignal.timeout(1800)});return send(res,r.status,JSON.stringify({message:await r.text()}));
  }
  send(res,404,'{}');
 }catch(e){send(res,503,JSON.stringify({message:'ESP32 unavailable: '+e.message}));}
}).listen(port,'127.0.0.1',()=>console.log(`ECHO Control Centre — http://localhost:${port}/\nConnect Mac Wi-Fi to ECHO-VISION. No internet needed.`));
