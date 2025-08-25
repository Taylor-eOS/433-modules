#include <Arduino.h>
const int TX_PIN=21;
const uint32_t BURST_INTERVAL_MS=1000;
const uint32_t BURST_DURATION_MS=200;
const uint32_t PULSE_HIGH_US=500;
const uint32_t PULSE_LOW_US=500;
unsigned long lastBurst=0;
void setup(){
  Serial.begin(115200);
  while(!Serial&&millis()<5000)delay(100);
  pinMode(TX_PIN,OUTPUT);
  digitalWrite(TX_PIN,LOW);
  lastBurst=millis();
  Serial.printf("TX GPIO%d 1kHz bursts %lu ms every %lu ms\r\n",TX_PIN,(unsigned long)BURST_DURATION_MS,(unsigned long)BURST_INTERVAL_MS);
}
void loop(){
  unsigned long now=millis();
  if(now-lastBurst>=BURST_INTERVAL_MS){
    lastBurst=now;
    Serial.printf("TX BURST START t=%lu ms\r\n",now);
    unsigned long t0=millis();
    while(millis()-t0<BURST_DURATION_MS){
      digitalWrite(TX_PIN,HIGH);
      delayMicroseconds(PULSE_HIGH_US);
      digitalWrite(TX_PIN,LOW);
      delayMicroseconds(PULSE_LOW_US);
    }
    Serial.printf("TX BURST END t=%lu ms\r\n",millis());
  }
  delay(1);
}

