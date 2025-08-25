#include <Arduino.h>

const int RX_PIN = 20;
const unsigned long SLOT_US = 6000;
const int PREAMBLE_SLOTS = 8;
const int PAYLOAD_BYTES = 5;
const int PAYLOAD_BITS = PAYLOAD_BYTES * 8;
volatile uint32_t edgeCount = 0;
volatile uint32_t lastEdgeUs = 0;
void IRAM_ATTR isr(){ lastEdgeUs = micros(); edgeCount++; }

uint8_t checksum8(const uint8_t *b, int n) {
    uint8_t x = 0;
    for (int i=0;i<n;i++) x ^= b[i];
    return x;
}

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) delay(10);
    pinMode(RX_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(RX_PIN), isr, CHANGE);
    Serial.printf("RX ready GPIO%d slot_us=%lu preamble=%d\r\n", RX_PIN, SLOT_US, PREAMBLE_SLOTS);
}

bool sampleSlot(unsigned long slot_us, int threshold, int &outEdges) {
    unsigned long target = micros() + slot_us;
    unsigned int localCount = 0;
    noInterrupts();
    localCount = edgeCount;
    edgeCount = 0;
    interrupts();
    unsigned long now = micros();
    if ((long)(target - now) > 0) delayMicroseconds((target - now));
    outEdges = (int)localCount;
    return localCount >= (unsigned)threshold;
}

void loop() {
    const int THRESH = 6;
    int edges;
    int runOnSlots = 0;
    for (;;) {
        if (sampleSlot(SLOT_US, THRESH, edges)) runOnSlots++; else runOnSlots = 0;
        if (runOnSlots >= PREAMBLE_SLOTS) break;
    }
    if (!sampleSlot(SLOT_US, THRESH, edges)) {
        unsigned long startMs = millis();
        uint8_t bytes[PAYLOAD_BYTES];
        memset(bytes,0,PAYLOAD_BYTES);
        for (int b=0;b<PAYLOAD_BYTES;b++){
            for (int bit=7;bit>=0;bit--){
                int e;
                bool one = sampleSlot(SLOT_US, THRESH, e);
                if (one) bytes[b] |= (1<<bit);
            }
        }
        uint8_t crc = checksum8(bytes,4);
        if (crc == bytes[4]) {
            uint32_t val = ((uint32_t)bytes[0]<<24) | ((uint32_t)bytes[1]<<16) | ((uint32_t)bytes[2]<<8) | ((uint32_t)bytes[3]);
            Serial.printf("RECV OK count=%lu crc=0x%02X time=%lums\r\n", (unsigned long)val, crc, (unsigned long)(millis()-startMs));
        } else {
            Serial.printf("RECV BAD CRC got=0x%02X expect=0x%02X\r\n", bytes[4], crc);
        }
    }
    delay(10);
}

