// ECHO Vision, ESP32-WROOM Dev Module. USB serial at 115200.
// Manually mark azimuth zero before power-on. No absolute homing switch.
#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
const int TRIG=25,ECHO=26, SERVO=23;
const int MOTOR[4]={16,17,18,19};
const int SEQ[8][4]={{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};
const int STEPS_PER_REV=4096; // nominal; calibrate actual gearbox
const int ELS[3]={-10,10,30};
Servo tilt; Adafruit_MPU6050 mpu; bool mpuOK=false;
int pos=0,phase=0,goal=0,idx=0,attempts=0,valid=0; float samples[3];
uint32_t lastStep=0,due=0,lastV=0,lastRange=0; bool aborted=false;
enum State {IDLE,MOVE,SETTLE,PING,HOME}; State state=IDLE;
String command; float sx=0,sy=0,sz=0,ss=0; int vn=0;
void releaseMotor(){for(int pin:MOTOR)digitalWrite(pin,LOW);}
void motorTick(){if(pos==goal||micros()-lastStep<3000)return;lastStep=micros();int dir=goal>pos?1:-1;phase=(phase+dir+8)%8;for(int j=0;j<4;j++)digitalWrite(MOTOR[j],SEQ[phase][j]);pos+=dir;}
float ping(){digitalWrite(TRIG,LOW);delayMicroseconds(2);digitalWrite(TRIG,HIGH);delayMicroseconds(10);digitalWrite(TRIG,LOW);unsigned long us=pulseIn(ECHO,HIGH,26000);float cm=us*.0343f/2;return us&&cm>=2&&cm<=400?cm:-1;}
int az(){int a=idx%24;return (idx/24==1?23-a:a)*15;}
void target(){goal=lroundf(az()*STEPS_PER_REV/360.0f);tilt.write(90-ELS[idx/24]);state=MOVE;}
void startScan(){if(state!=IDLE){Serial.println("{\"type\":\"info\",\"message\":\"Scanner busy or returning home\"}");return;}idx=0;aborted=false;Serial.println("{\"type\":\"scan_begin\"}");target();}
void stopScan(){if(state!=IDLE){aborted=true;goal=0;state=HOME;}}
void emitPoint(){float cm=-1,lo=1000,hi=-1;for(int i=0;i<valid;i++){lo=min(lo,samples[i]);hi=max(hi,samples[i]);}if(valid){for(int i=0;i<valid;i++)for(int j=i+1;j<valid;j++)if(samples[j]<samples[i]){float t=samples[i];samples[i]=samples[j];samples[j]=t;}cm=valid==2?(samples[0]+samples[1])/2:samples[valid/2];}bool reliable=valid==3&&hi-lo<=12;Serial.printf("{\"type\":\"point\",\"az\":%d,\"el\":%d,\"cm\":",az(),ELS[idx/24]);if(cm>0)Serial.print(cm,1);else Serial.print("null");Serial.printf(",\"reliable\":%s}\n",reliable?"true":"false");if(++idx>=72){goal=0;state=HOME;}else target();}
void scanTick(){motorTick();uint32_t now=millis();if(state==MOVE&&pos==goal){due=now+250;state=SETTLE;}if(state==SETTLE&&(int32_t)(now-due)>=0){attempts=valid=0;state=PING;due=now;}if(state==PING&&(int32_t)(now-due)>=0){float cm=ping();if(cm>0)samples[valid++]=cm;attempts++;due=millis()+65;if(attempts>=3)emitPoint();}if(state==HOME&&pos==0){releaseMotor();tilt.write(90);state=IDLE;Serial.printf("{\"type\":\"scan_end\",\"complete\":%s}\n",aborted?"false":"true");}}
void vibrationTick(){if(!mpuOK)return;uint32_t now=millis();if(now-lastV<10)return;lastV=now;sensors_event_t a,g,t;mpu.getEvent(&a,&g,&t);float x=a.acceleration.x/9.80665f,y=a.acceleration.y/9.80665f,z=a.acceleration.z/9.80665f;sx+=x;sy+=y;sz+=z;ss+=x*x+y*y+z*z;vn++;if(vn>=50){float mx=sx/vn,my=sy/vn,mz=sz/vn;float rms=sqrtf(fmaxf(0,ss/vn-mx*mx-my*my-mz*mz));Serial.printf("{\"type\":\"vibration\",\"rms\":%.4f}\n",rms);vn=0;sx=sy=sz=ss=0;}}
void setup(){Serial.begin(115200);pinMode(TRIG,OUTPUT);pinMode(ECHO,INPUT);for(int pin:MOTOR)pinMode(pin,OUTPUT);releaseMotor();tilt.setPeriodHertz(50);tilt.attach(SERVO,500,2400);tilt.write(90);Wire.begin(21,22);mpuOK=mpu.begin();if(mpuOK){mpu.setAccelerometerRange(MPU6050_RANGE_8_G);mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);}Serial.println("{\"type\":\"info\",\"message\":\"ECHO firmware online; zero heading assumed\"}");if(!mpuOK)Serial.println("{\"type\":\"info\",\"message\":\"MPU6050 not detected; vibration disabled\"}");}
void loop(){while(Serial.available()){char c=Serial.read();if(c=='\n'){command.trim();if(command=="SCAN")startScan();else if(command=="STOP")stopScan();command="";}else if(command.length()<32)command+=c;else command="";}scanTick();vibrationTick();if(state==IDLE&&millis()-lastRange>300){lastRange=millis();float cm=ping();Serial.print("{\"cm\":");if(cm>0)Serial.print(cm,1);else Serial.print("null");Serial.println("}");}}
