#include "Gesture.h"
pag7660 Gesture(GESTURE_THUMB_MODE); // Thumb mode is used
const int buzzer = 33;
const int pirPin = 14;
bool ruch = 0;

void setup() {
    Serial.begin(9600);
    pinMode(buzzer, OUTPUT);
    pinMode(pirPin, INPUT);
    while(!Serial) {
        delay(100);
    }
    Serial.println("\nPAG7660 TEST DEMO: Gesture thumb mode.");

    // initialize with a SPI chip select pin number to use SPI
    if(Gesture.init()) {
        Serial.println("PAG7660 initialization success");
    } else {
        Serial.println("PAG7660 initialization failed");
    }
    Serial.println("Please input your gestures:\n");
}

void loop() {
    pag7660_gesture_t result;
      if (digitalRead(pirPin) == HIGH) {
        digitalWrite(buzzer, HIGH);
        ruch = 1;
        Serial.println("wykryto ruch");
      }

      if (Gesture.getResult(result)) {
        if (result.thumb.up && ruch == 1){
            ruch = 0;
            digitalWrite(buzzer, LOW);
        }   
      }
    
}