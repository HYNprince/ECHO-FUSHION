import http from 'node:http';
import {readFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
const html=fileURLToPath(new URL('./index.html',import.meta.url));
const server=http.createServer(async(req,res)=>{if(req.url==='/'||req.url==='/index.html'){try{res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});res.end(await readFile(html));}catch(e){res.end(String(e));}}else{res.writeHead(404);res.end();}});
server.listen(5173,'127.0.0.1',()=>console.log('ECHO Vision: http://localhost:5173  |  Ctrl+C to stop'));
