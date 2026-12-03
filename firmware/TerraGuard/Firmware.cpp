#include <Arduino.h>
#include <ctype.h>
#include <cstring>
#include <cstdio>
#include <Wire.h>
#include <Preferences.h>
#include "Risk.h"
#if TG_ENABLE_LCD
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(TG_LCD_ADDRESS,16,2);
bool lcdReady=false;
#endif
#if TG_ENABLE_TELEGRAM
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "Secrets.h"
#endif
using namespace tg;
struct Calibration {uint32_t magic;int dry,wet;Vec base;uint8_t imuId,imuAddr;};
constexpr uint32_t CAL_MAGIC=0x54473131;
Calibration cal{CAL_MAGIC,-1,-1,{0,0,0},0,0};
Preferences prefs;
bool storageReady=false;
uint8_t imuAddr=0,imuId=0;
Vec filtered{0,0,0};bool filterReady=false;
struct Point {Vec direction;uint32_t time;};
Point history[64];size_t head=0,used=0;
Decision decision;
Reading reading{NAN,NAN,NAN,false,false,false,TG_ENABLE_SOIL!=0};
int soilRaw=-1;uint32_t soilMv=0,lastSample=0,lastImuTry=0,sequence=0;
bool imuConfigured=false,calibrating=false;
Vec baseSum{0,0,0},baseFirst{0,0,0};int baseCount=0;uint32_t lastCal=0;
char command[48];size_t commandLen=0;bool commandOverflow=false;

bool readReg(uint8_t addr,uint8_t reg,uint8_t* buf,size_t n){
  Wire.beginTransmission(addr);Wire.write(reg);
  if(Wire.endTransmission(false)!=0)return false;
  if(Wire.requestFrom(addr,(uint8_t)n)!=(int)n){while(Wire.available())Wire.read();return false;}
  for(size_t i=0;i<n;i++)buf[i]=Wire.read();return true;
}
bool writeReg(uint8_t addr,uint8_t reg,uint8_t value){Wire.beginTransmission(addr);Wire.write(reg);Wire.write(value);return Wire.endTransmission()==0;}
bool probe(uint8_t addr){Wire.beginTransmission(addr);return Wire.endTransmission()==0;}
bool initImu(){
  for(uint8_t addr=0x68;addr<=0x69;addr++){
    uint8_t id=0;if(!readReg(addr,0x75,&id,1))continue;
    Serial.printf("I2C 0x%02X WHO_AM_I=0x%02X\n",addr,id);
    if(id!=0x68 && id!=0x70)continue;
    if(!writeReg(addr,0x6B,0x01))continue;
    delay(30); // Wake/clock settling; only during initialization or retry.
    if(!writeReg(addr,0x6C,0x00)||!writeReg(addr,0x1A,0x03)||!writeReg(addr,0x19,9)||!writeReg(addr,0x1B,0)||!writeReg(addr,0x1C,0))continue;
    if(id==0x70 && !writeReg(addr,0x1D,0x03))continue;
    imuAddr=addr;imuId=id;return true;
  }return false;
}
int16_t word(const uint8_t* b){return (int16_t)((uint16_t(b[0])<<8)|b[1]);}
bool gravity(Vec& a){
  uint8_t b[14];if(!readReg(imuAddr,0x3B,b,sizeof(b))){imuConfigured=false;return false;}
  Vec raw{word(b)/16384.0f,word(b+2)/16384.0f,word(b+4)/16384.0f};
  Vec gyro{word(b+8)/131.0f,word(b+10)/131.0f,word(b+12)/131.0f};
  float n=norm(raw);if(n<0.85f||n>1.15f||norm(gyro)>20.0f)return false;
  a=unit(raw);return true;
}
bool baselineValid(){float n=norm(cal.base);return std::isfinite(n)&&n>0.95f&&n<1.05f&&cal.imuId==imuId&&cal.imuAddr==imuAddr&&imuConfigured;}
bool saveCal(const Calibration& next){
  if(!storageReady||prefs.putBytes("cal",&next,sizeof(next))!=sizeof(next)){Serial.println("ERROR: calibration not saved");return false;}
  cal=next;return true;
}
void resetFilter(){filterReady=false;used=0;head=0;}
void buzzer(bool on){digitalWrite(cfg::BUZZER,(on==(TG_BUZZER_ACTIVE_HIGH!=0))?HIGH:LOW);}
void outputs(uint32_t now){
  State s=decision.state;
  digitalWrite(cfg::RED,s==State::CRITICAL);
  digitalWrite(cfg::GREEN,s==State::NORMAL);
  digitalWrite(cfg::YELLOW,s==State::WARNING||(s==State::FAULT&&now%1000<500));
  buzzer(s==State::CRITICAL||(s==State::WARNING&&now%2000<250)||(s==State::FAULT&&now%4000<100));
}
void sampleSoil(){
  if(!TG_ENABLE_SOIL){soilRaw=-1;soilMv=0;reading.soilOk=false;reading.moisture=NAN;return;}
  uint32_t sum=0,mv=0;for(int i=0;i<16;i++){sum+=analogRead(cfg::SOIL);mv+=analogReadMilliVolts(cfg::SOIL);}
  soilRaw=(sum+8)/16;soilMv=mv/16;
  reading.soilOk=soilRaw>5&&soilRaw<4090&&validRefs(cal.dry,cal.wet);
  reading.moisture=reading.soilOk?moisture(cal.dry,cal.wet,soilRaw):NAN;
}
void sampleImu(uint32_t now){
  reading.imuOk=false;reading.creepOk=false;reading.tilt=NAN;reading.creep=NAN;
  if(calibrating){resetFilter();return;}
  if(!imuConfigured && now-lastImuTry>=5000){lastImuTry=now;imuConfigured=initImu();}
  if(!imuConfigured){resetFilter();return;}
  Vec a;if(!gravity(a)||!baselineValid()){resetFilter();return;}
  if(!filterReady){filtered=a;filterReady=true;}
  else {float k=cfg::FILTER_ALPHA;filtered=unit(Vec{filtered.x*(1-k)+a.x*k,filtered.y*(1-k)+a.y*k,filtered.z*(1-k)+a.z*k});}
  reading.imuOk=true;reading.tilt=angle(cal.base,filtered);
  if(used){size_t prev=(head+63)%64;if(now-history[prev].time>2*cfg::SAMPLE_MS){used=0;head=0;}}
  for(size_t i=0;i<used;i++){
    const Point& p=history[(head+64-1-i)%64];uint32_t dt=now-p.time;
    if(dt>=cfg::CREEP_WINDOW_MS){if(dt<=cfg::CREEP_WINDOW_MS+2*cfg::SAMPLE_MS){reading.creep=angle(p.direction,filtered)*60000.0f/dt;reading.creepOk=true;}break;}
  }
  history[head]={filtered,now};head=(head+1)%64;if(used<64)++used;
}
void printValue(float x){if(std::isfinite(x))Serial.print(x,3);else Serial.print("NA");}
void printReading(){
  Serial.printf("%s seq=%lu uptime_ms=%lu raw=%d mv=%lu moisture=",cfg::NODE_ID,(unsigned long)sequence,(unsigned long)millis(),soilRaw,(unsigned long)soilMv);
  printValue(reading.moisture);Serial.print(" tilt_deg=");printValue(reading.tilt);Serial.print(" creep_deg_min=");printValue(reading.creep);
  Serial.print(" state=");Serial.print(name(decision.state));Serial.printf(" soil=%s imu=%s mode=%s\n",TG_ENABLE_SOIL?(reading.soilOk?"OK":"INVALID"):"OFF",reading.imuOk?"OK":"INVALID",TG_ENABLE_SOIL?"FUSION":"TILT_ONLY");
}
#if TG_ENABLE_LCD
void lcdLine(int row,const char* s){char buf[17];snprintf(buf,sizeof(buf),"%-16.16s",s);lcd.setCursor(0,row);lcd.print(buf);}
void updateLcd(){if(!lcdReady)return;char a[24],b[24],m[8],t[8];
  if(reading.soilOk)snprintf(m,sizeof(m),"%.0f",reading.moisture);else strcpy(m,"--");
  if(reading.imuOk)snprintf(t,sizeof(t),"%.1f",reading.tilt);else strcpy(t,"--");
  snprintf(a,sizeof(a),"M:%s%% T:%s",m,t);snprintf(b,sizeof(b),"%s%s",name(decision.state),TG_ENABLE_SOIL?"":" TILT");lcdLine(0,a);lcdLine(1,b);
}
#endif
#if TG_ENABLE_TELEGRAM
struct Snapshot {Reading r;State state;uint32_t seq;};
QueueHandle_t queue=nullptr;
String encode(const String& s){String out;const char* hex="0123456789ABCDEF";for(size_t i=0;i<s.length();++i){unsigned char c=s[i];if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')out+=(char)c;else{out+='%';out+=hex[c>>4];out+=hex[c&15];}}return out;}
String value(float x){return std::isfinite(x)?String(x,2):String("N/A");}
bool sendAlert(const Snapshot& snap){
  if(!TELEGRAM_CA[0]||!BOT_TOKEN[0]||!CHAT_ID[0]||time(nullptr)<1700000000)return false;
  WiFiClientSecure client;client.setCACert(TELEGRAM_CA);client.setHandshakeTimeout(5);
  HTTPClient http;http.setConnectTimeout(4000);http.setTimeout(4000);
  String url=String("https://api.telegram.org/bot")+BOT_TOKEN+"/sendMessage";
  if(!http.begin(client,url))return false;
  http.addHeader("Content-Type","application/x-www-form-urlencoded");
  String msg=String("TerraGuard BENCH DEMO | ")+cfg::NODE_ID+"\nState: "+name(snap.state)+"\nMoisture index: "+value(snap.r.moisture)+"%\nTilt: "+value(snap.r.tilt)+" deg\nCreep: "+value(snap.r.creep)+" deg/min\nIMU: "+(snap.r.imuOk?"OK":"INVALID")+"\nSoil: "+(snap.r.soilEnabled?(snap.r.soilOk?"OK":"INVALID"):"OFF")+"\nNot a public safety advisory.";
  int code=http.POST(String("chat_id=")+encode(CHAT_ID)+"&text="+encode(msg));
  String response=code==200?http.getString():String();http.end();
  // Telegram normally returns {"ok":true,...} on success; HTTP status also checked.
  return code==200&&(response.indexOf("\"ok\":true")>=0||response.indexOf("\"ok\": true")>=0);
}
void networkTask(void*){
  if(!WIFI_SSID[0]||!BOT_TOKEN[0]||!CHAT_ID[0]||!TELEGRAM_CA[0]){Serial.println("Telegram disabled: credentials/CA missing");vTaskDelete(nullptr);return;}
  WiFi.mode(WIFI_STA);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);WiFi.setAutoReconnect(true);
  configTime(0,0,"pool.ntp.org","time.nist.gov");
  Snapshot latest{};bool have=false,sent=false,wasOnline=false;State last=State::FAULT;uint32_t lastSuccess=0,lastTry=0,lastReconnect=millis();bool retryPending=false;
  for(;;){
    Snapshot s;if(xQueueReceive(queue,&s,pdMS_TO_TICKS(250))==pdTRUE){latest=s;have=true;}
    uint32_t now=millis();bool online=WiFi.status()==WL_CONNECTED;
    if(!online && now-lastReconnect>=30000){lastReconnect=now;WiFi.reconnect();}
    if(online&&!wasOnline)sent=false;wasOnline=online;
    bool due=have&&(!sent||latest.state!=last||(latest.state!=State::NORMAL&&now-lastSuccess>=cfg::ALERT_REPEAT_MS));
    if(online&&due&&(!retryPending||now-lastTry>=cfg::RETRY_MS)&&time(nullptr)>=1700000000){
      lastTry=now;if(sendAlert(latest)){retryPending=false;last=latest.state;sent=true;lastSuccess=millis();Serial.println("Telegram delivered (API accepted)");}else {retryPending=true;Serial.println("Telegram send failed; will retry latest state");}
    }
  }
}
#endif
void help(){Serial.println("Commands (New Line): STATUS, DRY, WET, BASELINE, CLEAR, HELP. Calibration is bench-only; alarms are not validated.");}
void startBaseline(){
  if(!imuConfigured){Serial.println("IMU not available");return;}
  if(calibrating){Serial.println("Calibration already running");return;}
  calibrating=true;baseCount=0;baseSum={0,0,0};lastCal=millis();resetFilter();Serial.println("Hold sensor stationary for 200 samples (~2 s)");
}
void calibrationTick(uint32_t now){
  if(!calibrating||now-lastCal<10)return;lastCal=now;Vec v;
  if(!gravity(v)||(baseCount&&angle(baseFirst,v)>1.0f)){calibrating=false;Serial.println("BASELINE rejected: movement or I2C failure; previous reference kept");return;}
  if(!baseCount)baseFirst=v;
  baseSum={baseSum.x+v.x,baseSum.y+v.y,baseSum.z+v.z};
  if(++baseCount>=cfg::BASELINE_SAMPLES){Calibration next=cal;next.base=unit(baseSum);next.imuId=imuId;next.imuAddr=imuAddr;
    if(saveCal(next))Serial.printf("BASELINE saved: %.6f %.6f %.6f\n",cal.base.x,cal.base.y,cal.base.z);calibrating=false;resetFilter();}
}
void handleCommand(char* cmd){
  for(char* p=cmd;*p;++p)*p=toupper((unsigned char)*p);
  if(!strcmp(cmd,"HELP")){help();return;}
  if(!strcmp(cmd,"STATUS")){Serial.printf("D=%d W=%d baseline=[%.6f %.6f %.6f] WHO_AM_I=0x%02X\n",cal.dry,cal.wet,cal.base.x,cal.base.y,cal.base.z,imuId);printReading();return;}
  if(calibrating){Serial.println("Wait for baseline capture to finish");return;}
  if(!strcmp(cmd,"BASELINE")){startBaseline();return;}
  if(!strcmp(cmd,"CLEAR")){Calibration blank{CAL_MAGIC,-1,-1,{0,0,0},0,0};if(saveCal(blank))Serial.println("Calibration cleared");resetFilter();return;}
  if(!strcmp(cmd,"DRY")||!strcmp(cmd,"WET")){
    if(!TG_ENABLE_SOIL){Serial.println("Soil disabled in Config.h");return;}
    // Capture a short average after the user has let soil readings settle.
    sampleSoil();if(soilRaw<=5||soilRaw>=4090){Serial.println("Rejected ADC rail reading; check wiring");return;}
    Calibration next=cal;if(!strcmp(cmd,"DRY"))next.dry=soilRaw;else next.wet=soilRaw;
    if(next.dry>=0&&next.wet>=0&&!validRefs(next.dry,next.wet)){Serial.println("Rejected: D/W separation too small; check samples or CLEAR");return;}
    if(saveCal(next))Serial.printf("Saved %s=%d (D=%d W=%d)\n",cmd,soilRaw,cal.dry,cal.wet);return;
  }Serial.println("Unknown command; type HELP");
}
void serialTick(){while(Serial.available()){char c=Serial.read();if(c=='\r')continue;if(c=='\n'){command[commandLen]=0;if(commandOverflow)Serial.println("Command too long");else if(commandLen)handleCommand(command);commandLen=0;commandOverflow=false;}else if(commandLen<sizeof(command)-1)command[commandLen++]=c;else commandOverflow=true;}}
void tgSetup(){
  pinMode(cfg::RED,OUTPUT);pinMode(cfg::YELLOW,OUTPUT);pinMode(cfg::GREEN,OUTPUT);pinMode(cfg::BUZZER,OUTPUT);outputs(millis());
  Serial.begin(115200);Wire.begin(cfg::SDA,cfg::SCL);Wire.setClock(100000);Wire.setTimeOut(20);
  analogReadResolution(12);analogSetPinAttenuation(cfg::SOIL,ADC_11db);
  storageReady=prefs.begin("terraguard",false);
  if(storageReady && prefs.getBytesLength("cal")==sizeof(cal)){Calibration stored{};if(prefs.getBytes("cal",&stored,sizeof(stored))==sizeof(stored)&&stored.magic==CAL_MAGIC)cal=stored;}
  imuConfigured=initImu();lastImuTry=millis();
  if(!imuConfigured)Serial.println("IMU not detected/unsupported; check I2C");
#if TG_ENABLE_LCD
  lcdReady=probe(TG_LCD_ADDRESS);if(lcdReady){lcd.init();lcd.backlight();lcdLine(0,"TerraGuard v1.1");lcdLine(1,"BENCH PROTOTYPE");}else Serial.println("LCD not detected; continuing without display");
#endif
#if TG_ENABLE_TELEGRAM
  queue=xQueueCreate(1,sizeof(Snapshot));if(queue && xTaskCreate(networkTask,"telegram",12288,nullptr,1,nullptr)!=pdPASS){vQueueDelete(queue);queue=nullptr;Serial.println("Network task failed");}
#endif
  Serial.println("TerraGuard v1.1 | educational prototype");help();
  lastSample=millis()-cfg::SAMPLE_MS;
}
void tgLoop(){
  serialTick();uint32_t now=millis();calibrationTick(now);now=millis();
  if(now-lastSample>=cfg::SAMPLE_MS){lastSample=now;sampleSoil();sampleImu(now);decision.update(classify(reading));++sequence;outputs(millis());printReading();
#if TG_ENABLE_LCD
    updateLcd();
#endif
#if TG_ENABLE_TELEGRAM
    if(queue){Snapshot s{reading,decision.state,sequence};xQueueOverwrite(queue,&s);}
#endif
  }
  outputs(millis());delay(2);
}
