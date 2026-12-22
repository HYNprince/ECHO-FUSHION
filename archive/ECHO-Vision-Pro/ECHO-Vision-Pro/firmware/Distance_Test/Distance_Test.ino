// ESP32 WROOM: HC-SR04 VCC=5V, GND=GND, TRIG=25,
// ECHO -> 1k resistor -> GPIO26 junction -> 2k resistor -> GND.
const int TRIG=25, ECHO=26;
void setup(){Serial.begin(115200);pinMode(TRIG,OUTPUT);pinMode(ECHO,INPUT);digitalWrite(TRIG,LOW);}
void loop(){digitalWrite(TRIG,LOW);delayMicroseconds(2);digitalWrite(TRIG,HIGH);delayMicroseconds(10);digitalWrite(TRIG,LOW);unsigned long us=pulseIn(ECHO,HIGH,30000);float cm=us*0.0343f/2; if(us && cm>=2 && cm<=400){Serial.print("{\"cm\":");Serial.print(cm,1);Serial.println("}");}else{Serial.println("{\"cm\":null}");}delay(150);}
