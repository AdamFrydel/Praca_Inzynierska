// do wyświetlania led
#include <Adafruit_NeoPixel.h>
#ifdef __AVR__
  #include <avr/power.h>
#endif
const int PIN = 32;
const int NUMPIXELS = 8;
Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

// do pomiaru światła
const int fotoRez = 36;
float pomiarSwiat;
int poziomMroku;

void setup() {
  Serial.begin(9600);
  pinMode(fotoRez, INPUT);

  #if defined(__AVR_ATtiny85__) && (F_CPU == 16000000)
    clock_prescale_set(clock_div_1);
  #endif

  pixels.begin();

}

void loop() {
  pomiarSwiat = analogRead(fotoRez);
  Serial.println(pomiarSwiat);
   pixels.clear();
  
  if( pomiarSwiat < 1400 ){
    pixels.clear();
    poziomMroku = 0;
    pixels.show();

  }else if(pomiarSwiat < 1500 ){
    poziomMroku = 1;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.show();
  }else if(pomiarSwiat < 1600){
    poziomMroku = 2;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.show();

  }else if(pomiarSwiat < 1700){
    poziomMroku = 3;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.show();

  }else if(pomiarSwiat < 1800){
    poziomMroku = 4;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.show();

  }else if(pomiarSwiat < 1900){
    poziomMroku = 5;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.show();

  }else if(pomiarSwiat < 2000){
    poziomMroku = 6;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.show();

  }else if(pomiarSwiat < 2100){
    poziomMroku = 7;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.setPixelColor(6, pixels.Color(150, 0, 0));
    pixels.show();

  }else if(pomiarSwiat > 2200 ){
    poziomMroku = 8;
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.setPixelColor(6, pixels.Color(150, 0, 0));
    pixels.setPixelColor(7, pixels.Color(150, 0, 0));
    pixels.show();

  }
  Serial.printf("Aktualne natezenie swiatla: ");
  Serial.println(poziomMroku);
  delay(200);

}
