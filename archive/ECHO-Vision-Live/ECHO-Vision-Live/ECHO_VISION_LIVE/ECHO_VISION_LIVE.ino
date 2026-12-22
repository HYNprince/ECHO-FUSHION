#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <math.h>

constexpr int TRIG=25, ECHO=26;
WebServer server(80);
uint8_t mpuAddress=0;
float distanceCm=-1, vibration=0, peak=0, bx=0,by=0,bz=0;
float ax=0,ay=0,az=0;
bool imuOK=false, gravityReady=false;
unsigned long lastSonar=0,lastIMU=0,lastRetry=0,lastLog=0;
uint32_t sonarSeq=0;

bool writeReg(uint8_t addr,uint8_t reg,uint8_t val){
  Wire.beginTransmission(addr); Wire.write(reg); Wire.write(val);
  return Wire.endTransmission()==0;
}
bool initIMU(){
  for(uint8_t a=0x68;a<=0x69;a++){
    if(writeReg(a,0x6B,0x00) && writeReg(a,0x1C,0x00) && writeReg(a,0x1A,0x03)){
      mpuAddress=a; gravityReady=false; vibration=0; peak=0; return true;
    }
  }
  return false;
}
void readIMU(){
  if(!mpuAddress) return;
  Wire.beginTransmission(mpuAddress); Wire.write(0x3B);
  if(Wire.endTransmission(false)!=0 || Wire.requestFrom(mpuAddress,(size_t)6)!=6){
    imuOK=false; mpuAddress=0; return;
  }
  uint8_t b[6]; for(int i=0;i<6;i++) b[i]=Wire.read();
  ax=(int16_t)((b[0]<<8)|b[1])/16384.0f;
  ay=(int16_t)((b[2]<<8)|b[3])/16384.0f;
  az=(int16_t)((b[4]<<8)|b[5])/16384.0f;
  if(!gravityReady){bx=ax;by=ay;bz=az;gravityReady=true;}
  bx=.98f*bx+.02f*ax; by=.98f*by+.02f*ay; bz=.98f*bz+.02f*az;
  float x=ax-bx,y=ay-by,z=az-bz;
  vibration=sqrtf(.95f*vibration*vibration+.05f*(x*x+y*y+z*z));
  peak=fmaxf(vibration,peak*.995f); imuOK=true;
}
void readSonar(){
  digitalWrite(TRIG,LOW); delayMicroseconds(2);
  digitalWrite(TRIG,HIGH); delayMicroseconds(10); digitalWrite(TRIG,LOW);
  unsigned long t=pulseIn(ECHO,HIGH,25000);
  float d=t*.0343f/2;
  distanceCm=(t && d>=2 && d<=400)?d:-1; sonarSeq++;
}
const char PAGE[] PROGMEM=R"ECHOHTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ECHO / Vision</title>
<style>
:root{color-scheme:dark;--bg:#090e15;--panel:#111a25;--line:#263447;--ink:#eaf2fa;--muted:#8c9db0;--accent:#77e5d1;--blue:#7da9ff}*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 70% 0%,#153245 0%,var(--bg) 48%);font:15px -apple-system,BlinkMacSystemFont,Segoe UI,sans-serif;color:var(--ink)}main{max-width:1260px;margin:auto;padding:28px 20px}header{display:flex;justify-content:space-between;align-items:center;gap:16px;flex-wrap:wrap}.brand{font-size:27px;font-weight:750;letter-spacing:-1px}.brand span{color:var(--accent)}.kicker{font-size:10px;letter-spacing:2px;text-transform:uppercase;color:var(--muted);font-weight:700}.pill{font-size:12px;border:1px solid var(--line);border-radius:100px;padding:9px 14px;color:var(--muted)}.pill.online{color:var(--accent)}h1{font-size:clamp(29px,5vw,47px);letter-spacing:-1.8px;margin:25px 0 7px;font-weight:650}p{line-height:1.5;color:var(--muted)}.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;margin:24px 0 14px}.panel{background:linear-gradient(145deg,#142130,#101821);border:1px solid var(--line);border-radius:19px;padding:19px;min-width:0}.metric{font-size:clamp(29px,4vw,43px);font-weight:650;letter-spacing:-1.4px;margin:12px 0 4px;font-variant-numeric:tabular-nums}.unit{font-size:14px;color:var(--muted);letter-spacing:0}.sub{font-size:12px;color:var(--muted);min-height:18px}.layout{display:grid;grid-template-columns:1.25fr 1fr;gap:14px}.title{font-weight:650;font-size:19px;margin:0 0 6px}.bar{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap}.buttons{display:flex;gap:8px;flex-wrap:wrap}button{border:1px solid #35485c;border-radius:9px;background:#192838;color:var(--ink);padding:10px 13px;font:inherit;font-size:12px;cursor:pointer}button.primary{background:var(--accent);color:#082820;border-color:var(--accent);font-weight:700}button.active{border-color:var(--accent);color:var(--accent)}button:disabled{opacity:.4;cursor:default}canvas{width:100%;display:block;background:#0a121c;border:1px solid #203144;border-radius:12px;margin:14px 0}.map{height:330px}.chart{height:170px}.sliders{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin:12px 0}label{display:block;font-size:12px;color:var(--muted)}input[type=range]{width:100%;accent-color:var(--accent)}input[type=number]{background:#0b1420;color:var(--ink);border:1px solid var(--line);border-radius:7px;width:76px;padding:6px}.hint{font-size:12px;color:var(--muted);line-height:1.5}.notice{margin-top:14px;padding:12px;border-left:2px solid var(--accent);background:#10252a;color:#a5cfcb;font-size:12px}.alert{color:#ffbd78!important}.danger{color:#ff8c8c!important}.ok{color:var(--accent)!important}.footer{margin:18px 0;font-size:11px;color:var(--muted)}@media(max-width:720px){main{padding:19px 12px}.layout{grid-template-columns:1fr}.metrics{grid-template-columns:1fr 1fr}.metrics .panel:last-child{grid-column:1/-1}.panel{padding:15px}.map{height:285px}}

main{max-width:1440px;padding:20px 24px}body{background:#080f19}.metrics{margin:15px 0}.layout{grid-template-columns:minmax(0,1.75fr) minmax(0,1fr)}.panel{background:#101a27;border-color:#26394a;border-radius:16px}.map{height:clamp(330px,52vh,520px);background:radial-gradient(ellipse at center,#102c3b,#070f19 75%)}.mapLegend{display:flex;flex-wrap:wrap;gap:14px;font-size:12px;color:#a6bdce}.hitinfo{font-size:14px;color:#ffcf9b;padding:10px 0;font-variant-numeric:tabular-nums}.chart{height:240px}h1{margin:15px 0 4px}.kicker{letter-spacing:1.5px}.notice{border-radius:5px}.map{touch-action:none}@media(max-width:780px){main{padding:14px 10px}.layout{grid-template-columns:1fr}.map{height:340px}.chart{height:170px}.metrics{gap:8px}.panel{padding:12px}}
</style></head><body><main>
<header><div><div class="brand">ECHO<span> / </span>VISION</div><div class="kicker">FUSION 2026 / IA25</div></div><div class="pill" id="link">● Connecting</div></header>
<h1>Spatial command center<span style="color:#77e5d1">.</span></h1><p>Live sonar returns and machine vibration · ECHO Vision / IA25</p>
<section class="metrics"><div class="panel"><div class="kicker">Nearest echo</div><div class="metric" id="dist">—</div><div class="sub" id="prox">Awaiting data</div></div><div class="panel"><div class="kicker">Dynamic acceleration</div><div class="metric" id="vib">—</div><div class="sub" id="imu">Awaiting sensor</div></div><div class="panel"><div class="kicker">Machine condition</div><div class="metric" id="condition" style="font-size:27px">—</div><div class="sub" id="baseline">Set a healthy reference</div></div></section>
<section class="layout"><div class="panel"><div class="bar"><div><h2 class="title">Spatial explorer</h2><div class="kicker">Live obstacle markers / manually entered direction</div></div><div class="buttons"><button id="top" class="active">Radar</button><button id="three">3D room map</button></div></div><canvas class="map" id="map"></canvas><div class="mapLegend"><span style="color:#ffb66c">● Live echo</span><span style="color:#77e5d1">● Captured return</span><span>◉ Sensor origin</span></div><div id="hitinfo" class="hitinfo">Waiting for a live echo</div><label id="orbitLabel" hidden>3D view rotation <input id="orbit" type="range" min="-180" max="180" value="35"></label><div class="sliders"><label>Heading <strong id="headLabel">0°</strong><input id="heading" type="range" min="0" max="360" step="5" value="0"></label><label>Elevation <strong id="elevLabel">0°</strong><input id="elevation" type="range" min="-45" max="45" step="5" value="0"></label></div><div class="buttons"><button class="primary" id="capture" disabled>Capture real echo</button><button id="next">+15°</button><button id="clear">Clear map</button><button id="export">Export CSV</button></div><div class="notice" id="mapnote">Aim the sensor physically, enter its direction, and capture to retain that point. The orange marker moves live; green points are saved measurements. No object classification or automatic angle feedback.</div><p class="hint" id="count">0 measured points</p></div>
<div class="panel"><div class="bar"><div><h2 class="title">Machine telemetry</h2><div class="kicker">Live acceleration trend</div></div><button id="cal" class="primary" disabled>Set healthy baseline</button></div><canvas id="chart" class="chart"></canvas><div class="bar"><span class="hint" id="peak">Recent peak: —</span><span class="hint" id="ratio">Relative change: —</span></div><p class="hint" id="calnote">Place the sensor securely on a safe, stationary surface of a healthy running machine, then capture a 3-second reference. Demonstration thresholds are not fault diagnoses.</p><div class="notice" id="event">Waiting for real sensor readings.</div><div style="margin-top:18px"><label>Proximity warning distance (cm) <input type="number" id="limit" min="2" max="400" value="30"></label><p class="hint">Distance warning is a demonstration, not a safety interlock. Keep hands clear of moving machinery.</p></div></div></section>
<div class="footer">ECHO VISION / Local prototype · Manual spatial mapping · No fire-resistance or industrial safety certification · Data is kept in this browser session.</div>
</main><script>
const $=id=>document.getElementById(id);let live=null,online=false,history=[],points=[],view='top',ref=null,cal=null,lastSeq=-1,lastMessage='';
const rad=x=>x*Math.PI/180;const fmt=x=>Number(x).toFixed(3);const heading=()=>Number($('heading').value);const elevation=()=>Number($('elevation').value);
function canvas(id){const c=$(id),r=c.getBoundingClientRect(),d=Math.min(devicePixelRatio||1,2);let w=Math.round(r.width*d),h=Math.round(r.height*d);if(c.width!==w||c.height!==h){c.width=w;c.height=h}let g=c.getContext('2d');g.setTransform(d,0,0,d,0,0);g.clearRect(0,0,r.width,r.height);return [g,r.width,r.height]}
function line(g,a,b,color,width=1){g.beginPath();g.moveTo(...a);g.lineTo(...b);g.strokeStyle=color;g.lineWidth=width;g.stroke()}
function drawMap(){
 let [g,w,h]=canvas('map'),cx=w/2,cy=h/2, scale=Math.min(w,h)*.40/400;
 let a=heading()%360,e=elevation(),t=rad(a),el=rad(e),valid=online&&live&&Number.isFinite(live.distance)&&live.distance>=2&&live.distance<=400;
 let d=valid?live.distance:0, flat=d*Math.cos(el), hit={x:flat*Math.sin(t),y:flat*Math.cos(t),z:d*Math.sin(el),d};
 $('hitinfo').textContent=valid?'LIVE OBSTACLE RETURN  ·  '+d.toFixed(1)+' cm  ·  '+a+'° heading / '+e+'° elevation (manual)':'NO VALID LIVE ECHO — unobserved space is unknown';
 let grid='#284653',text='#9bb4c5';
 function label(x,y,s,c){g.font='600 12px system-ui';let tw=g.measureText(s).width;let xx=Math.max(4,Math.min(w-tw-16,x+10)),yy=Math.max(20,Math.min(h-8,y-12));g.fillStyle='#0b1622';g.fillRect(xx-5,yy-14,tw+10,20);g.fillStyle=c;g.fillText(s,xx,yy);}
 function dot(x,y,c,r){g.save();g.shadowColor=c;g.shadowBlur=12;g.fillStyle=c;g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.fill();g.restore();}
 function ring(x,y,r,c){g.strokeStyle=c;g.lineWidth=1.4;g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.stroke();}
 g.font='11px system-ui';g.fillStyle=text;
 if(view==='top'){
  for(let r=100;r<=400;r+=100){ring(cx,cy,r*scale,grid);g.fillStyle=text;g.fillText(r+' cm',cx+5,cy-r*scale+12)}
  for(let k=0;k<360;k+=45){let q=rad(k);line(g,[cx,cy],[cx+400*scale*Math.sin(q),cy-400*scale*Math.cos(q)],grid);g.fillStyle=text;g.fillText(k+'°',cx+418*scale*Math.sin(q)-9,cy-418*scale*Math.cos(q)+4)}
  g.beginPath();g.moveTo(cx,cy);g.arc(cx,cy,400*scale,t-Math.PI/2-.13,t-Math.PI/2+.13);g.closePath();g.fillStyle='#38a9e01f';g.fill();
  line(g,[cx,cy],[cx+400*scale*Math.sin(t),cy-400*scale*Math.cos(t)],'#398ca8',1.5);
  for(let p of points)dot(cx+p.x*scale,cy-p.y*scale,'#77e5d1',3.6);
  if(valid){let x=cx+hit.x*scale,y=cy-hit.y*scale;line(g,[cx,cy],[x,y],'#ffb66c',2.5);ring(x,y,11,'#ffb66c');dot(x,y,'#ffb66c',5);label(x,y,'Echo '+d.toFixed(1)+' cm','#ffcf9b')}
  dot(cx,cy,'#e7f5ff',4);
 }else{
  const yaw=rad(Number($('orbit').value)),c=Math.cos(yaw),si=Math.sin(yaw),sc=Math.min(w/1130,h/720),origin=[cx,h*.63];
  const proj=(x,y,z)=>{let u=x*c-y*si,v=x*si+y*c;return [origin[0]+u*sc,origin[1]+v*sc*.46-z*sc]};
  const path=(arr,col,fill)=>{g.beginPath();arr.forEach((p,i)=>{let q=proj(...p);i?g.lineTo(...q):g.moveTo(...q)});g.closePath();if(fill){g.fillStyle=fill;g.fill()}g.strokeStyle=col;g.stroke()};
  path([[-400,-400,0],[400,-400,0],[400,400,0],[-400,400,0]],'#35576b','#0d2330');
  for(let i=-400;i<=400;i+=100){line(g,proj(i,-400,0),proj(i,400,0),grid);line(g,proj(-400,i,0),proj(400,i,0),grid)}
  // Vertical grid is a coordinate reference, not measured room walls.
  for(let z=100;z<=300;z+=100){line(g,proj(-400,-400,z),proj(400,-400,z),'#20394a');line(g,proj(-400,-400,z),proj(-400,400,z),'#20394a')}
  for(let i=-400;i<=400;i+=100){line(g,proj(i,-400,0),proj(i,-400,300),'#20394a');line(g,proj(-400,i,0),proj(-400,i,300),'#20394a')}
  const o=proj(0,0,0);dot(...o,'#eaf5ff',5);label(...o,'Sensor','#eaf5ff');
  for(let p of points){let q=proj(p.x,p.y,p.z);line(g,proj(p.x,p.y,0),q,'#3b6f71');dot(...q,'#77e5d1',4)}
  if(valid){let q=proj(hit.x,hit.y,hit.z),base=proj(hit.x,hit.y,0);line(g,o,q,'#ffb66c',2.5);line(g,base,q,'#ffb66c',1);ring(...q,12,'#ffb66c');dot(...q,'#ffb66c',6);label(...q,'Obstacle '+d.toFixed(1)+' cm','#ffcf9b')}
  g.font='11px system-ui';g.fillStyle=text;g.fillText('3D reference grid · not measured walls',12,19);
 }
}
function drawChart(){let [g,w,h]=canvas('chart');let max=Math.max(.05,ref?ref*3:0,...history.filter(v=>v!==null))*1.15;g.font='10px sans-serif';for(let i=0;i<=4;i++){let y=12+(h-29)*i/4;line(g,[40,y],[w-8,y],'#24384a');g.fillStyle='#8c9db0';g.fillText((max*(1-i/4)).toFixed(2),4,y+4)}if(ref!==null){let y=12+(h-29)*(1-ref/max);line(g,[40,y],[w-8,y],'#f3b879')}
 let last=null;history.forEach((v,i)=>{if(v===null){last=null;return}let a=[40+i*(w-48)/119,12+(h-29)*(1-v/max)];if(last)line(g,last,a,'#77e5d1',2);last=a});}
function render(){const good=online&&live;let m=good&&live.mpu;let d=good?live.distance:-1;let warn=d>=0&&d<=Math.max(2,Math.min(400,Number($('limit').value)||30));$('link').textContent=good?'● LIVE / ESP32':'● OFFLINE';$('link').className='pill'+(good?' online':'');$('dist').innerHTML=d>=0?d.toFixed(1)+' <span class="unit">cm</span>':'—';$('prox').textContent=!good?'Connection lost':d<0?'No valid echo':warn?'PROXIMITY WARNING':'Echo detected';$('prox').className='sub'+(warn?' alert':'');$('vib').innerHTML=m?fmt(live.vibration)+' <span class="unit">g</span>':'—';$('imu').textContent=m?'MPU6050 connected':'MPU6050 unavailable';$('peak').textContent='Recent peak: '+(m?fmt(live.peak)+' g':'—');$('cal').disabled=!m||!!cal;$('capture').disabled=!good||d<0;
 let state=!m?'OFFLINE':cal?'SAMPLING':ref===null?'UNBASELINED':live.vibration>Math.max(.04,ref*3)?'ELEVATED':'WITHIN REF';$('condition').textContent=state;$('condition').className='metric'+(state==='ELEVATED'?' alert':state==='WITHIN REF'?' ok':'');$('baseline').textContent=ref===null?'Set a healthy reference':'Reference '+fmt(ref)+' g';$('ratio').textContent='Relative change: '+(m&&ref!==null&&ref>=.001?(live.vibration/ref).toFixed(1)+'×':'—');$('event').textContent=!good?'Connection lost — no live measurements.':warn?'Nearby obstacle detected.':state==='ELEVATED'?'Movement above demo reference threshold — investigate.':m?'Telemetry active.':'Distance sensing active; MPU6050 not detected.';drawMap();drawChart();}
async function poll(){try{let ac=new AbortController(),timer=setTimeout(()=>ac.abort(),1800);let r;try{r=await fetch('/data',{cache:'no-store',signal:ac.signal})}finally{clearTimeout(timer)}if(!r.ok)throw Error();live=await r.json();if(!Number.isFinite(live.distance)||typeof live.mpu!=='boolean')throw Error('Invalid telemetry');online=true;history.push(live.mpu?live.vibration:null);if(cal){if(live.mpu)cal.values.push(live.vibration);else{cal=null;$('calnote').textContent='Baseline canceled: sensor offline.'}if(cal&&performance.now()-cal.start>=3000){if(cal.values.length>=8){ref=cal.values.reduce((a,b)=>a+b,0)/cal.values.length;$('calnote').textContent='Reference saved. Elevated = above 3× reference and 0.04 g (demo rule).'}else $('calnote').textContent='Too few samples. Try again.';cal=null}}}catch(e){online=false;history.push(null);if(cal){cal=null;$('calnote').textContent='Baseline canceled: connection lost.'}}if(history.length>120)history.shift();render();setTimeout(poll,200)}
$('cal').onclick=()=>{cal={start:performance.now(),values:[]};$('calnote').textContent='Sampling for 3 seconds. Keep the sensor on the reference surface.';render()};
function angleChanged(){$('headLabel').textContent=heading()+'°';$('elevLabel').textContent=elevation()+'°';drawMap()}
$('heading').oninput=angleChanged;$('elevation').oninput=angleChanged;$('next').onclick=()=>{$('heading').value=(heading()+15)%360;angleChanged()};
$('capture').onclick=()=>{if(!online||!live||live.distance<0)return;if(live.seq===lastSeq){$('mapnote').textContent='Wait for a fresh echo before capturing again.';return}lastSeq=live.seq;let a=heading()%360,e=elevation(),d=live.distance,flat=d*Math.cos(rad(e));points=points.filter(p=>p.a!==a||p.e!==e);points.push({a,e,d,x:flat*Math.sin(rad(a)),y:flat*Math.cos(rad(a)),z:d*Math.sin(rad(e))});$('count').textContent=points.length+' measured points';$('mapnote').textContent='Captured '+d.toFixed(1)+' cm at '+a+'° / '+e+'°. Physically aim at the next angle.';drawMap()};
$('clear').onclick=()=>{points=[];lastSeq=-1;$('count').textContent='0 measured points';drawMap()};$('orbit').oninput=drawMap;$('top').onclick=()=>{view='top';$('orbitLabel').hidden=true;$('top').className='active';$('three').className='';drawMap()};$('three').onclick=()=>{view='3d';$('orbitLabel').hidden=false;$('three').className='active';$('top').className='';drawMap()};
$('export').onclick=()=>{let csv='heading_deg,elevation_deg,distance_cm,x_cm,y_cm,z_cm\n'+points.map(p=>[p.a,p.e,p.d,p.x.toFixed(2),p.y.toFixed(2),p.z.toFixed(2)].join(',')).join('\n');let url=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));let a=document.createElement('a');a.href=url;a.download='echo-measured-points.csv';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000)};
$('limit').oninput=render;window.addEventListener('resize',()=>{drawMap();drawChart()});render();poll();
</script></body></html>)ECHOHTML";
void setup(){
  Serial.begin(115200); pinMode(TRIG,OUTPUT); pinMode(ECHO,INPUT); digitalWrite(TRIG,LOW);
  Wire.begin(21,22); Wire.setTimeOut(25); mpuAddress=0; initIMU();
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP("ECHO-VISION","echo2026")){Serial.println("WIFI FAILED");return;}
  server.on("/",HTTP_GET,[](){server.send_P(200,"text/html; charset=utf-8",PAGE);});
  server.on("/data",HTTP_GET,[](){
    char buf[240]; snprintf(buf,sizeof(buf),"{\"distance\":%.2f,\"vibration\":%.4f,\"peak\":%.4f,\"mpu\":%s,\"seq\":%lu}",distanceCm,vibration,peak,imuOK?"true":"false",(unsigned long)sonarSeq);
    server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",buf);
  });server.begin();Serial.println("ECHO VISION DEMO ONLINE");Serial.println(WiFi.softAPIP());
}
void loop(){
  server.handleClient();unsigned long now=millis();
  if(!mpuAddress && now-lastRetry>=2000){lastRetry=now;initIMU();}
  if(now-lastIMU>=10){lastIMU=now;readIMU();}
  if(now-lastSonar>=150){lastSonar=now;readSonar();}
  if(now-lastLog>=1000){lastLog=now;Serial.printf("Distance %.1f cm | Vibration %.3f g | MPU %s\n",distanceCm,vibration,imuOK?"OK":"OFFLINE");}
  delay(1);
}
