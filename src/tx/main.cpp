#include <Arduino.h>

const int TX_PIN = 21;
const unsigned long SLOT_US = 6000;
const unsigned long BURST_HALF_US = 500;
const int PREAMBLE_SLOTS = 8;
const int PAYLOAD_BITS = 32;
const int CHECKSUM_BITS = 8;
const unsigned long INTER_FRAME_MS = 1000;
uint32_t counterVal = 0;

void sendBurstMillis(unsigned long ms) {
    unsigned long end = micros() + ms * 1000UL;
    while ((long)(end - micros()) > 0) {
        digitalWrite(TX_PIN, HIGH);
        delayMicroseconds(BURST_HALF_US);
        digitalWrite(TX_PIN, LOW);
        delayMicroseconds(BURST_HALF_US);
    }
}

void sendSlotBit(bool bit) {
    if (bit) sendBurstMillis(SLOT_US/1000UL);
    else delay(SLOT_US/1000UL);
}

uint8_t checksum8(const uint8_t *b, int n) {
    uint8_t x = 0;
    for (int i=0;i<n;i++) x ^= b[i];
    return x;
}

void sendFrame(uint32_t count) {
    for (int i=0;i<PREAMBLE_SLOTS;i++) sendSlotBit(true);
    delayMicroseconds(SLOT_US);
    uint8_t bytes[5];
    bytes[0] = (count >> 24) & 0xFF;
    bytes[1] = (count >> 16) & 0xFF;
    bytes[2] = (count >> 8) & 0xFF;
    bytes[3] = count & 0xFF;
    bytes[4] = checksum8(bytes,4);
    for (int b=0;b<5;b++){
        for (int bit=7; bit>=0; bit--){
            bool v = (bytes[b] >> bit) & 1;
            sendSlotBit(v);
        }
    }
}

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) delay(10);
    pinMode(TX_PIN, OUTPUT);
    digitalWrite(TX_PIN, LOW);
    Serial.printf("TX ready GPIO%d slot_us=%lu preamble=%d\r\n", TX_PIN, SLOT_US, PREAMBLE_SLOTS);
    delay(200);
}

void loop() {
    unsigned long t0 = millis();
    Serial.printf("TX SEND count=%lu\r\n", (unsigned long)counterVal);
    sendFrame(counterVal);
    counterVal++;
    unsigned long used = millis() - t0;
    if (used < INTER_FRAME_MS) delay(INTER_FRAME_MS - used);
}

