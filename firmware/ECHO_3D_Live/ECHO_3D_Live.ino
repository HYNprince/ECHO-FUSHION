#include <WiFi.h>
#include <WebServer.h>

// Existing, tested motor pin order. HC-SR04 ECHO MUST be level-shifted to 3.3V.
const int motorPins[]={16,17,18,19};
const int TRIG=25, ECHO=26;
const int STEPS=2048, BINS=91; // nominal 180 degrees, no position encoder
const int seq[8][4]={{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};
int phase=0,pos=0,dir=1,rangeCm=0;
int scan[BINS]={0};
bool running=false;
unsigned long lastStep=0,lastPing=0;
// Echo edge timing is captured independently of motor stepping.
portMUX_TYPE echoMux = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t echoRise=0, echoWidth=0;
volatile bool echoArmed=false, echoHigh=false, echoReady=false;
void IRAM_ATTR echoISR(){
  uint32_t now=micros();
  bool high=digitalRead(ECHO);
  portENTER_CRITICAL_ISR(&echoMux);
  if(echoArmed){
    if(high){echoRise=now;echoHigh=true;}
    else if(echoHigh){echoWidth=now-echoRise;echoReady=true;echoArmed=false;echoHigh=false;}
  }
  portEXIT_CRITICAL_ISR(&echoMux);
}
WebServer server(80);
const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ECHO Vision | Spatial View</title><style>
*{box-sizing:border-box}body{margin:0;background:#07101a;color:#e3f0fa;font:14px system-ui,sans-serif}main{max-width:1440px;margin:auto;padding:22px}header,.row,.head{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap}h1{margin:0;font-size:26px;letter-spacing:.16em}h1 span,.accent{color:#5ce6e3}small,.muted{color:#8faabd}#status{font:12px monospace;color:#5ce6e3}.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:20px 0 12px}.stat,.panel{border:1px solid #263c50;background:#0e1c2b;border-radius:13px}.stat{padding:15px}.stat strong{display:block;font-size:27px;color:#5ce6e3;margin-top:5px}.layout{display:grid;grid-template-columns:minmax(0,1fr) 260px;gap:12px}.head{padding:15px 18px;border-bottom:1px solid #263c50}.head b{font-size:15px}.view{position:relative;background:radial-gradient(ellipse at 50% 48%,#142d3d,#08131f 70%);overflow:hidden}canvas{width:100%;height:clamp(350px,60vh,680px);display:block;touch-action:none}.hud{position:absolute;top:14px;left:15px;pointer-events:none;font:11px monospace;color:#8faabd;line-height:1.7}.legend{padding:12px 16px;display:flex;gap:16px;flex-wrap:wrap;font-size:12px;color:#a6bece}.note{font-size:12px;color:#8faabd;line-height:1.6;margin:0;padding:0 16px 15px}.side{padding:16px}.side h2{font-size:15px;margin:0 0 13px}.side label{display:block;margin:16px 0 6px;color:#b3c7d5;font-size:12px}.side input[type=range]{width:100%;accent-color:#5ce6e3}.side button{width:100%;margin:0 0 8px}button{background:#172e40;border:1px solid #355367;color:#e3f0fa;border-radius:8px;padding:10px 14px;font:600 13px system-ui;cursor:pointer}button.start{background:#5ce6e3;color:#092328;border-color:#5ce6e3}button.stop{color:#ffad91}button:hover{filter:brightness(1.15)}.objects{max-height:185px;overflow:auto}.obj{border-top:1px solid #263c50;padding:9px 0;display:flex;justify-content:space-between;gap:8px;font-size:12px}.obj b{color:#ffc17a}.smallrow{display:flex;gap:6px}.smallrow button{flex:1}.footer{margin:12px 0;color:#8faabd;font-size:12px}.cyan{color:#5ce6e3}.amber{color:#ffc17a}@media(max-width:760px){main{padding:10px}.layout{grid-template-columns:1fr}.stats{grid-template-columns:repeat(2,1fr)}h1{font-size:21px}.stat strong{font-size:22px}}
</style></head><body><main><header><div><h1>ECHO <span>/ VISION</span></h1><small>FUSION 2026 · LIVE SPATIAL SCANNER</small></div><div id="status">CONNECTING</div></header><div class="stats"><div class="stat"><small>LIVE DISTANCE</small><strong id="distance">—</strong></div><div class="stat"><small>AZIMUTH (EST.)</small><strong id="angle">0°</strong></div><div class="stat"><small>MEASURED BINS</small><strong id="points">0</strong></div><div class="stat"><small>NEARBY CLUSTERS</small><strong id="count">0</strong></div></div><div class="layout"><section class="panel"><div class="head"><b>Live 3D spatial view</b><small>Drag to orbit · scroll to zoom</small></div><div class="view"><canvas id="view"></canvas><div class="hud">180° ULTRASONIC SCAN<br>LIVE RANGE / 0–4 m<br><span id="scale"></span></div></div><div class="legend"><span class="cyan">● Measured returns</span><span class="amber">□ Estimated object envelope</span><span>◉ Sensor origin / scan ray</span></div><p class="note">Measured points lie in one horizontal plane. Shaded object height is illustrative; actual height, identity and full 3D shape are not measured. The angle is estimated from motor steps.</p></section><aside class="panel side"><h2>Scan control</h2><button class="start" onclick="command('start')">Start rotation</button><button class="stop" onclick="command('stop')">Stop rotation</button><button onclick="command('clear')">Clear scan</button><small id="feedback" role="status">Ready</small><label>Object range <b id="lim" class="accent">200</b> cm</label><input id="limit" type="range" min="30" max="400" value="200"><label>Camera zoom</label><input id="zoom" type="range" min="50" max="240" value="115"><label><input type="checkbox" id="boxes" checked> Show object volumes</label><div class="smallrow"><button id="reset">3D view</button><button id="top">Top view</button></div><button id="export">Export scan JSON</button><h2 style="margin-top:15px">Detected clusters</h2><div class="objects" id="objects"><small>No measured clusters yet.</small></div></aside></div><p class="footer">Offline dashboard · ESP32 / HC-SR04 / ULN2003 · 180° reversible motion · keep cable slack</p></main><script>
const $=id=>document.getElementById(id),c=$('view'),ctx=c.getContext('2d');let data={a:0,d:0,r:false,p:[]},yaw=-.52,pitch=.65,drag=null,zoom=1.15,busy=false;
function xy(i,r){let a=i*Math.PI/Math.max(1,data.p.length-1);return [r*Math.cos(a),r*Math.sin(a)];}
function groups(){let gs=[],g=[];function flush(){if(g.length>=2)gs.push(g);g=[]}data.p.forEach((r,i)=>{if(r>0&&r<=+$('limit').value){let last=g[g.length-1];if(last&&(i!==last.i+1||Math.abs(r-last.r)>Math.max(18,.18*last.r)))flush();g.push({i,r})}else flush()});flush();return gs;}
function updateMetrics(){ $('status').textContent=data.r?'● LIVE / SCANNING':'● CONNECTED / STOPPED';$('distance').textContent=data.d?data.d+' cm':'No echo';$('angle').textContent=data.a+'°';$('points').textContent=data.p.filter(r=>r>0).length; }
async function command(v){if(busy)return;busy=true;try{let r=await fetch('/'+v+'?t='+Date.now(),{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);$('feedback').textContent=await r.text();await update()}catch(e){$('feedback').textContent='Command failed — check Wi-Fi'}finally{busy=false}}
async function update(){try{let r=await fetch('/data',{cache:'no-store'});if(!r.ok)throw Error();let next=await r.json();if(!Array.isArray(next.p))throw Error();data=next;updateMetrics();draw()}catch(e){$('status').textContent='OFFLINE / LAST SCAN'}}
function draw(){let w=c.clientWidth,h=c.clientHeight;if(!w||!h)return;let dpr=Math.min(devicePixelRatio||1,2);if(c.width!==Math.round(w*dpr)||c.height!==Math.round(h*dpr)){c.width=Math.round(w*dpr);c.height=Math.round(h*dpr)}ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);let scale=Math.min(w/920,h/690)*zoom,cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);
function project(p){let [x,y,z]=p;y-=160;let X=x*cy-y*sy,Y=x*sy+y*cy,V=Y*sp-z*cp,D=Y*cp+z*sp;let f=1200/Math.max(450,1200-D);return [w/2+X*scale*f,h*.55+V*scale*f,D]}
function line(a,b,col,l=1,dash=[]){let p=project(a),q=project(b);ctx.beginPath();ctx.moveTo(p[0],p[1]);ctx.lineTo(q[0],q[1]);ctx.strokeStyle=col;ctx.lineWidth=l;ctx.setLineDash(dash);ctx.stroke();ctx.setLineDash([])}
function poly(v,fill,stroke){let ps=v.map(project);ctx.beginPath();ctx.moveTo(ps[0][0],ps[0][1]);ps.slice(1).forEach(p=>ctx.lineTo(p[0],p[1]));ctx.closePath();if(fill){ctx.fillStyle=fill;ctx.fill()}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=1;ctx.stroke()}}
function dot(p,col,r){let q=project(p);ctx.beginPath();ctx.arc(q[0],q[1],r,0,Math.PI*2);ctx.fillStyle=col;ctx.fill()}
function label(p,t,col='#9ab5c6'){let q=project(p);ctx.font='11px system-ui';ctx.fillStyle=col;ctx.fillText(t,q[0]+5,q[1]-5)}
poly([[-400,0,0],[400,0,0],[400,400,0],[-400,400,0]],'#0c1e2d88','#28475a');for(let x=-400;x<=400;x+=50)line([x,0,0],[x,400,0],x===0?'#3c697b':'#203b4c');for(let y=0;y<=400;y+=50)line([-400,y,0],[400,y,0],y%100?'#203b4c':'#345667');
for(let r=100;r<=400;r+=100){for(let i=0;i<60;i++){let a=i*Math.PI/60,b=(i+1)*Math.PI/60;line([r*Math.cos(a),r*Math.sin(a),1],[r*Math.cos(b),r*Math.sin(b),1],'#35596b')}label([0,r,0],r/100+' m')}
let a=data.a*Math.PI/180,range=data.d||400;let fan=[];for(let i=0;i<=20;i++){let t=Math.max(0,Math.min(Math.PI,a-.14+i*.014));fan.push([400*Math.cos(t),400*Math.sin(t),12])}poly([[0,0,12],...fan],data.r?'#47e6dc15':'#47e6dc08');line([0,0,12],[400*Math.cos(a),400*Math.sin(a),12],'#5ce6e355',1,[4,5]);line([0,0,12],[range*Math.cos(a),range*Math.sin(a),12],'#5ce6e3',2);if(data.d)dot([range*Math.cos(a),range*Math.sin(a),12],'#ffffff',4);
let gs=groups();$('count').textContent=gs.length;$('lim').textContent=$('limit').value;$('scale').textContent='ZOOM '+Math.round(zoom*100)+'%';let obj=gs.map((g,i)=>{let pts=g.map(v=>xy(v.i,v.r)),xs=pts.map(p=>p[0]),ys=pts.map(p=>p[1]);let x=(Math.min(...xs)+Math.max(...xs))/2,y=(Math.min(...ys)+Math.max(...ys))/2;let dx=Math.max(12,Math.max(...xs)-Math.min(...xs)+8),dy=Math.max(12,Math.max(...ys)-Math.min(...ys)+8);return {i,x,y,dx,dy,r:Math.min(...g.map(v=>v.r))}});
$('objects').innerHTML=obj.length?obj.map(o=>`<div class="obj"><b>Cluster ${String(o.i+1).padStart(2,'0')}</b><span>${o.r} cm</span></div>`).join(''):'<small>No measured clusters within range.</small>';
let returns=data.p.map((r,i)=>r>0?[...xy(i,r),12]:null).filter(Boolean);for(let p of returns)line([p[0],p[1],0],p,'#5ce6e335');
if($('boxes').checked){let faces=[];obj.forEach(o=>{let x=o.x-o.dx/2,y=o.y-o.dy/2,X=x+o.dx,Y=y+o.dy,z=55,v=[[x,y,0],[X,y,0],[X,Y,0],[x,Y,0],[x,y,z],[X,y,z],[X,Y,z],[x,Y,z]];[[0,1,5,4],[1,2,6,5],[2,3,7,6],[3,0,4,7],[4,5,6,7]].forEach((ids,i)=>{let ps=ids.map(j=>v[j]);faces.push({ps,d:ps.reduce((s,p)=>s+project(p)[2],0)/4,col:i===4?'#ffc17a33':i%2?'#ff9e5230':'#ffb46c22'})})});faces.sort((a,b)=>a.d-b.d).forEach(f=>poly(f.ps,f.col,'#ffc17aa0'));obj.forEach(o=>label([o.x,o.y,65],`C${o.i+1} · ${o.r} cm`,'#ffc17a'))}
returns.sort((a,b)=>project(a)[2]-project(b)[2]).forEach(p=>{dot(p,'#5ce6e32b',6);dot(p,'#79fff5',2.6)});line([0,0,0],[0,0,12],'#9afff9',2);dot([0,0,12],'#5ce6e333',10);dot([0,0,12],'#e5fffd',4);label([0,0,12],'ECHO SENSOR','#a7fff5');}
function setCamera(y,p,z){yaw=y;pitch=p;zoom=z;$('zoom').value=Math.round(z*100);draw()}
$('reset').onclick=()=>setCamera(-.52,.65,1.15);$('top').onclick=()=>setCamera(0,Math.PI/2,1.15);$('zoom').oninput=()=>{zoom=+$('zoom').value/100;draw()};['limit','boxes'].forEach(id=>$(id).oninput=draw);
c.onpointerdown=e=>{drag=[e.clientX,e.clientY];c.setPointerCapture(e.pointerId)};c.onpointermove=e=>{if(!drag)return;yaw+=(e.clientX-drag[0])*.008;pitch=Math.max(.08,Math.min(Math.PI/2,pitch+(e.clientY-drag[1])*.008));drag=[e.clientX,e.clientY];draw()};c.onpointerup=c.onpointercancel=()=>drag=null;c.addEventListener('wheel',e=>{e.preventDefault();zoom=Math.max(.5,Math.min(2.4,zoom*Math.exp(-e.deltaY*.001)));$('zoom').value=Math.round(zoom*100);draw()},{passive:false});$('export').onclick=()=>{let payload={mode:'live horizontal scan',angleEstimated:data.a,points:data.p.map((r,i)=>({angle:i*180/Math.max(1,data.p.length-1),distanceCm:r||null}))};let u=URL.createObjectURL(new Blob([JSON.stringify(payload,null,2)],{type:'application/json'})),a=document.createElement('a');a.href=u;a.download='echo-scan.json';a.click();setTimeout(()=>URL.revokeObjectURL(u),1000)};window.addEventListener('resize',draw);draw();async function poll(){await update();setTimeout(poll,350)}poll();
</script></body></html>
)HTML";
void releaseMotor(){for(int i=0;i<4;i++)digitalWrite(motorPins[i],LOW);}
void serviceRange(){
  uint32_t now=millis(), width=0; bool ready=false;
  portENTER_CRITICAL(&echoMux);
  if(echoReady){width=echoWidth;echoReady=false;ready=true;}
  if(echoArmed && now-lastPing>=30){echoArmed=false;echoHigh=false;ready=true;}
  portEXIT_CRITICAL(&echoMux);
  if(ready){int cm=(int)(width*0.0343f/2);rangeCm=(cm>=2&&cm<=400)?cm:0;
    if(running){int bin=(pos*(BINS-1)+STEPS/2)/STEPS;scan[bin]=rangeCm;}}
  if(now-lastPing>=65){lastPing=now;
    portENTER_CRITICAL(&echoMux);echoArmed=true;echoHigh=false;echoReady=false;portEXIT_CRITICAL(&echoMux);
    digitalWrite(TRIG,LOW);delayMicroseconds(2);digitalWrite(TRIG,HIGH);delayMicroseconds(10);digitalWrite(TRIG,LOW);
  }
}
void setup(){Serial.begin(115200);for(int i=0;i<4;i++)pinMode(motorPins[i],OUTPUT);releaseMotor();pinMode(TRIG,OUTPUT);digitalWrite(TRIG,LOW);pinMode(ECHO,INPUT);attachInterrupt(digitalPinToInterrupt(ECHO),echoISR,CHANGE);WiFi.mode(WIFI_AP);WiFi.softAP("ECHO-VISION","echo12345");
server.on("/",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html",PAGE);});
server.on("/start",HTTP_ANY,[]{running=true;lastStep=micros();Serial.println("START rotation");server.sendHeader("Cache-Control","no-store");server.send(200,"text/plain","OK: scanning started");});
server.on("/stop",HTTP_ANY,[]{running=false;releaseMotor();Serial.println("STOP rotation");server.send(200,"text/plain","OK");});
server.on("/clear",HTTP_ANY,[]{for(int i=0;i<BINS;i++)scan[i]=0;server.send(200,"text/plain","OK");});
server.on("/data",HTTP_GET,[]{String out;out.reserve(640);out="{\"a\":";out+=pos*180/STEPS;out+=",\"d\":";out+=rangeCm;out+=",\"r\":";out+=(running?"true":"false");out+=",\"p\":[";for(int i=0;i<BINS;i++){if(i)out+=',';out+=scan[i];}out+="]}";server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);});server.begin();Serial.print("ECHO IP: ");Serial.println(WiFi.softAPIP());}
void loop(){if(Serial.available()){char cmd=Serial.read();if(cmd=='s'||cmd=='S'){running=true;lastStep=micros();Serial.println("START via serial");}else if(cmd=='x'||cmd=='X'){running=false;releaseMotor();Serial.println("STOP via serial");}}server.handleClient();if(running&&micros()-lastStep>=4000){lastStep=micros();if(pos>=STEPS)dir=-1;else if(pos<=0)dir=1;phase=(phase+dir+8)%8;for(int i=0;i<4;i++)digitalWrite(motorPins[i],seq[phase][i]);pos+=dir;}
serviceRange();
}
