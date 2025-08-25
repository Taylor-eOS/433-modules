#include <Arduino.h>
const int RX_PIN=20;
volatile uint32_t edgeCount=0;
volatile uint32_t lastEdgeUs=0;
void IRAM_ATTR isr(){ lastEdgeUs=micros(); edgeCount++; }
void setup(){
  Serial.begin(115200);
  while(!Serial&&millis()<5000)delay(100);
  pinMode(RX_PIN,INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(RX_PIN),isr,CHANGE);
  Serial.printf("RX GPIO%d pulldown enabled\r\n",RX_PIN);
}
void loop(){
  static unsigned long winStart=millis();
  static unsigned long lastPrint=0;
  unsigned long now=millis();
  if(now-winStart>=200){
    noInterrupts();
    uint32_t e=edgeCount; edgeCount=0;
    uint32_t le=lastEdgeUs;
    interrupts();
    int pinVal=digitalRead(RX_PIN);
    Serial.printf("t=%lu ms pin=%d edges_200ms=%lu lastEdge_us=%lu\r\n",now,pinVal,(unsigned long)e,(unsigned long)le);
    if(e>=50) Serial.printf("DETECT t=%lu ms edges=%lu\r\n",now,(unsigned long)e);
    winStart=now;
  }
  if(now-lastPrint>=1000){
    lastPrint=now;
    Serial.printf("HEAP=%u\r\n",(unsigned)ESP.getFreeHeap());
  }
  delay(1);
}

