#include <Wire.h>
void setup(){Serial.begin(115200);Wire.begin(21,22);Wire.setTimeOut(20);}
void loop(){Serial.println("I2C scan:");for(uint8_t a=1;a<127;a++){Wire.beginTransmission(a);if(Wire.endTransmission()==0)Serial.printf("Found 0x%02X\n",a);}delay(3000);}
