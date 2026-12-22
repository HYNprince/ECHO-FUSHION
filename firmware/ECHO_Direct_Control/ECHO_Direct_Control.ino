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
const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ECHO Vision | 180 Spatial Scanner</title><style>
*{box-sizing:border-box}body{margin:0;background:#08111c;color:#eaf3fa;font:14px system-ui,sans-serif}main{max-width:1150px;margin:auto;padding:20px}header,.bar{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:12px}h1{font-size:26px;margin:0;letter-spacing:3px}h1 span{color:#65e8df}small,.note{color:#9cb1c4}#status{font:12px monospace;color:#65e8df}.metrics{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:18px 0}.metric,.panel{background:#101e2c;border:1px solid #294050;border-radius:12px;padding:14px}.metric strong{display:block;font-size:25px;color:#65e8df;margin-top:4px}.bar{justify-content:flex-start}button{background:#182e40;color:#eaf3fa;border:1px solid #3b556a;border-radius:7px;padding:11px 16px;font-weight:650;cursor:pointer}button.start{background:#65e8df;color:#092329}button.stop{color:#ffc0ae}button:disabled{opacity:.5}canvas{width:100%;height:clamp(340px,58vh,550px);display:block;touch-action:none;margin-top:10px}.controls{display:flex;gap:20px;flex-wrap:wrap;align-items:center}input[type=range]{width:130px;vertical-align:middle}.note{font-size:12px;line-height:1.55}.legend{display:flex;gap:15px;flex-wrap:wrap;font-size:12px;color:#9cb1c4}.dot{color:#65e8df}.amber{color:#ffbf6c}@media(max-width:600px){main{padding:10px}.metrics{grid-template-columns:repeat(2,1fr)}h1{font-size:20px}}
</style></head><body><main><header><div><h1>ECHO <span>/ VISION</span></h1><small>180° ultrasonic spatial scanner · direct control v3</small></div><div id="status">CONNECTING</div></header><section class="metrics"><div class="metric"><small>LIVE DISTANCE</small><strong id="distance">—</strong></div><div class="metric"><small>SCAN ANGLE (EST.)</small><strong id="angle">—</strong></div><div class="metric"><small>MEASURED BINS</small><strong id="points">0</strong></div><div class="metric"><small>NEARBY CLUSTERS</small><strong id="objects">0</strong></div></section><section class="panel"><div class="bar"><button class="start" onclick="command('start')">Start rotation</button><button class="stop" onclick="command('stop')">Stop rotation</button><button onclick="command('clear')">Clear scan</button></div><canvas id="view"></canvas><div class="legend"><span><b class="dot">●</b> Measured echo</span><span><b class="amber">□</b> Estimated object cluster</span><span>— Current sensor direction</span></div><p class="controls"><label>Orbit <input id="yaw" type="range" min="-180" max="180" value="-25"></label><label>Object range <input id="limit" type="range" min="30" max="400" value="180"> <span id="lim">180</span> cm</label><label><input id="boxes" type="checkbox" checked> Object markers</label></p><p class="note">Live ultrasonic measurements in one horizontal plane. Boxes show approximate nearby clusters of consecutive echoes; marker height is illustrative, not measured. Object identity and true 3D geometry are not inferred. Angle is estimated from motor steps. Set the sensor facing the left edge of the scan before powering up.</p></section><p class="note">The motor reverses at 180°; leave enough cable slack. No internet required. Stop immediately if the mechanism binds.</p></main><script>
const $=id=>document.getElementById(id),c=$('view'),ctx=c.getContext('2d');let data={a:0,d:0,r:false,p:[]},drag=false,x0=0;
function groups(){let g=[],current=[];data.p.forEach((r,i)=>{let prev=current[current.length-1];if(r>0&&r<=+$('limit').value){if(prev&&(i!==prev.i+1||Math.abs(r-prev.r)>Math.max(22,.22*prev.r))){if(current.length>=3)g.push(current);current=[]}current.push({i,r})}else{if(current.length>=3)g.push(current);current=[]}});if(current.length>=3)g.push(current);return g;}
function xy(i,r){let a=i*Math.PI/Math.max(1,data.p.length-1);return [r*Math.cos(a),r*Math.sin(a)];}
async function command(v){try{let r=await fetch('/'+v+'?t='+Date.now(),{method:'GET',cache:'no-store'});if(!r.ok)throw Error();await update()}catch(e){$('status').textContent='OFFLINE'}}
async function update(){try{let r=await fetch('/data',{cache:'no-store'});if(!r.ok)throw Error();data=await r.json();$('status').textContent=data.r?'● LIVE / SCANNING':'● CONNECTED / STOPPED';$('distance').textContent=data.d?data.d+' cm':'No echo';$('angle').textContent=data.a+'°';$('points').textContent=data.p.filter(v=>v>0).length;draw()}catch(e){$('status').textContent='OFFLINE / LAST SCAN'}}
function draw(){let w=c.clientWidth,h=c.clientHeight;if(!w||!h)return;let dpr=Math.min(devicePixelRatio||1,2);if(c.width!==Math.round(w*dpr)||c.height!==Math.round(h*dpr)){c.width=Math.round(w*dpr);c.height=Math.round(h*dpr)}ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);let t=+$('yaw').value*Math.PI/180,cs=Math.cos(t),sn=Math.sin(t),s=Math.min(w/900,h/580);function pr(x,y,z=0){y-=150;return[w/2+(x*cs-y*sn)*s,h*.57+(x*sn+y*cs)*s*.55-z*s]}function line(a,b,col,l=1){ctx.beginPath();ctx.moveTo(...a);ctx.lineTo(...b);ctx.strokeStyle=col;ctx.lineWidth=l;ctx.stroke()}function dot(p,col,r){ctx.fillStyle=col;ctx.beginPath();ctx.arc(...p,r,0,Math.PI*2);ctx.fill()}for(let k=-400;k<=400;k+=50)line(pr(k,0),pr(k,400),'#22394a');for(let k=0;k<=400;k+=50)line(pr(-400,k),pr(400,k),'#22394a');for(let r=100;r<=400;r+=100){for(let i=0;i<36;i++){let a=i*Math.PI/36,b=(i+1)*Math.PI/36;line(pr(r*Math.cos(a),r*Math.sin(a)),pr(r*Math.cos(b),r*Math.sin(b)),'#365465')}}let a=data.a*Math.PI/180;line(pr(0,0,10),pr(400*Math.cos(a),400*Math.sin(a),10),'#f6bd6b',1.5);dot(pr(0,0,10),'#ffcf81',5);data.p.forEach((r,i)=>{if(!r)return;let [x,y]=xy(i,r);dot(pr(x,y,10),'#65e8df',3)});let gs=groups();$('objects').textContent=gs.length;$('lim').textContent=$('limit').value;if($('boxes').checked)gs.forEach((g,i)=>{let pts=g.map(p=>xy(p.i,p.r)),xs=pts.map(p=>p[0]),ys=pts.map(p=>p[1]),x1=Math.min(...xs)-4,x2=Math.max(...xs)+4,y1=Math.min(...ys)-4,y2=Math.max(...ys)+4;let z=45,base=[[x1,y1],[x2,y1],[x2,y2],[x1,y2]];for(let k=0;k<4;k++){let q=base[k],n=base[(k+1)%4];line(pr(...q,10),pr(...n,10),'#ffbf6c',1.4);line(pr(...q,z),pr(...n,z),'#ffbf6c',1.4);line(pr(...q,10),pr(...q,z),'#ffbf6c',1.4)}let label=pr((x1+x2)/2,(y1+y2)/2,z+8);ctx.fillStyle='#ffbf6c';ctx.font='11px system-ui';ctx.fillText('CLUSTER '+(i+1),...label)});ctx.fillStyle='#9cb1c4';ctx.font='12px system-ui';ctx.fillText('LIVE RANGE POINTS / 0–4 m',12,22);ctx.fillText('Drag to orbit · height illustrative',12,h-12);}
c.onpointerdown=e=>{drag=true;x0=e.clientX;c.setPointerCapture(e.pointerId)};c.onpointermove=e=>{if(drag){$('yaw').value=Math.max(-180,Math.min(180,+$('yaw').value+(e.clientX-x0)*.7));x0=e.clientX;draw()}};c.onpointerup=c.onpointercancel=()=>drag=false;['yaw','limit','boxes'].forEach(id=>$(id).oninput=draw);window.addEventListener('resize',draw);draw();async function poll(){await update();setTimeout(poll,350)}poll();
</script></body></html>)HTML";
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
