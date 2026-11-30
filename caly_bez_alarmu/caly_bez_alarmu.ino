/////////////////////////////////////////////////////////
// OSWIETLENIE
// do wyświetlania led
#include <Adafruit_NeoPixel.h>
#ifdef __AVR__
  #include <avr/power.h>
#endif
const int PIN = 32;
const int NUMPIXELS = 8;
Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

// do pomiaru światła
const int fotoRez = 13;
float pomiarSwiat;

// sterowanie roletami
const int predkoscSilnika1 = 25;
const int predkoscSilnika2 = 26;
const int lewySilnik = 15;
const int prawySilnik = 19;

int poziom_akt_rolety = 0;
int poziom_zad_rolety = 0;

unsigned long czas_startu_ruchu = 0;
unsigned long czas_ile_podnoszenia = 0;

int kierunekRolety = 0;
int poziom_docelowy_ruchu = 0;
const int PODNOSZENIE = 200;

/////////////////////////////////////////////////////////
//TEMPERATURA
// odczyt temperatury
#include <OneWire.h>
#include <DallasTemperature.h>
const int odczytTemp = 4;
OneWire oneWire(odczytTemp);
DallasTemperature sensors(&oneWire);


// wyswietlanie temperatury na wyświetlaczu Oled
#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI display(
  U8G2_R0,
  5,   // CS
  16,  // DC
  17   // RESET
);


//odczyty z enkodera
const int prawySkraj = 34;
const int lewySkraj = 35;
volatile int prevPrawySkraj;
volatile int prawyWartosc;
volatile int temperaturaZadana = 0;

volatile int tryb_pracy = 1;
unsigned long ostatniObrot = millis();
unsigned long poczatekEkranu = millis();
unsigned long czas1_Ekranu = millis();

bool pierwszyObrot = 0;
//////////////////////////////////////////////////////
// CISNIENIE, WYSOKOSC ORAZ WILGOTNOSC
#include <DHT.h>
#include <Wire.h>
#include <LPS.h>
const int czujnik_wilg = 27;
unsigned long czasWilgStart = 0;
int wilgotnosc = 0;
DHT dht;
LPS ps; 

float cisnienie;
float wysokosc;
//////////////////////////////////////////
// OBSŁUGA ALARMU
#include "Gesture.h"
pag7660 Gesture(GESTURE_THUMB_MODE); 
const int buzzer = 33;
const int pirPin = 14;
bool ruch = 0;

//////////////////////////////////////////
void setup() {
  Serial.begin(9600);
  sensors.begin();
  
  // Rozpoczęcie pracy fotorezystora
  pinMode(fotoRez, INPUT);

  // Rozpoczęcie pracy listwy LED
  #if defined(__AVR_ATtiny85__) && (F_CPU == 16000000)
    clock_prescale_set(clock_div_1);
  #endif

  pixels.begin();  

  // Rozpoczęcie wyświetlania OLED
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_adventurer_tr);
  display.drawStr(0, 40, "Dane z dzisiaj");
  display.sendBuffer();
  delay(3000);

// Rozpoczęcie pracy enkodera + przerwania
  pinMode(lewySkraj, INPUT);
  pinMode(prawySkraj, INPUT);
  prevPrawySkraj = digitalRead(prawySkraj);
  attachInterrupt(digitalPinToInterrupt(prawySkraj), obrot, CHANGE);
  

// Rozpoczęcie pracy rolet
  pinMode(predkoscSilnika1,OUTPUT);
  pinMode(predkoscSilnika2,OUTPUT);
  pinMode(lewySilnik,OUTPUT);
  pinMode(prawySilnik, OUTPUT);


// Rozpoczęcie pracy czujnika wilgotności
  dht.setup(27); 
  Wire.begin();

// Warunek na odnajdywanie czujnika PS (wysokość i ciśnienie)
  if (!ps.init())
  {
    Serial.println("czujnik wysokosci i cisnienia nie odnaleziony");
    while (1);
  }

    ps.enableDefault();
  
  // Rozpoczęcie pracy alarmu
    pinMode(buzzer, OUTPUT);
    pinMode(pirPin, INPUT);
    attachInterrupt(digitalPinToInterrupt(pirPin), alarm, HIGH);
    while(!Serial) {
        delay(100);
    }
    if(Gesture.init()) {
        Serial.println("Czujnik gestów sprawny");
    } else {
        Serial.println("Czujnik gestów niesprawny");
    }
}



////////////////////////////////////////////////
void loop() {
////////////////////////////////////////////
//CZESC OSWIETLENIOWA W PETLI  
  // pobieranie Natężenia światła
  // Część odpowiadająca za listwę LED
  pomiarSwiat = analogRead(fotoRez);
   pixels.clear();
  
  if(pomiarSwiat > 300 && pomiarSwiat < 400){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.show();

    poziom_zad_rolety = 1;

  }else if(pomiarSwiat > 500 && pomiarSwiat < 600){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.show();

    poziom_zad_rolety = 2;

  }else if(pomiarSwiat > 600 && pomiarSwiat < 700){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.show();

    poziom_zad_rolety = 3;

  }else if(pomiarSwiat > 700 && pomiarSwiat < 800){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.show();

    poziom_zad_rolety = 4;

  }else if(pomiarSwiat > 800 && pomiarSwiat < 900){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.show();

    poziom_zad_rolety = 5;


  }else if(pomiarSwiat > 900 && pomiarSwiat < 1000){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.show();

    poziom_zad_rolety = 6;

  }else if(pomiarSwiat > 1000 && pomiarSwiat < 1100){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.setPixelColor(6, pixels.Color(150, 0, 0));
    pixels.show();

    poziom_zad_rolety = 7;

  }else if(pomiarSwiat > 1100 ){
    pixels.setPixelColor(0, pixels.Color(150, 150, 150));
    pixels.setPixelColor(1, pixels.Color(150, 150, 150));
    pixels.setPixelColor(2, pixels.Color(0, 150, 0));
    pixels.setPixelColor(3, pixels.Color(0, 150, 0));
    pixels.setPixelColor(4, pixels.Color(150, 150, 0));
    pixels.setPixelColor(5, pixels.Color(150, 150, 0));
    pixels.setPixelColor(6, pixels.Color(150, 0, 0));
    pixels.setPixelColor(7, pixels.Color(150, 0, 0));
    pixels.show();

    poziom_zad_rolety = 8;

  }else {
    pixels.clear();
    pixels.show();

    poziom_zad_rolety = 0;
  }

// Obsługa rolet kiedy stoją
  if(kierunekRolety == 0 && poziom_akt_rolety != poziom_zad_rolety){
    poziom_docelowy_ruchu = poziom_zad_rolety;
    czas_ile_podnoszenia = PODNOSZENIE * abs(poziom_docelowy_ruchu - poziom_akt_rolety);
    czas_startu_ruchu = millis();
    if (poziom_akt_rolety > poziom_docelowy_ruchu) {
      kierunekRolety = -1;  
    } else {
      kierunekRolety = 1;   
    }
  }


// obsługa rolet jeśli się poruszają
  if (kierunekRolety != 0 && millis() - czas_startu_ruchu < czas_ile_podnoszenia) {

      if (kierunekRolety == -1) {
        digitalWrite(lewySilnik, HIGH);
        digitalWrite(prawySilnik, LOW);
      } else {
        digitalWrite(lewySilnik, LOW);
        digitalWrite(prawySilnik, HIGH);
      }

      analogWrite(predkoscSilnika1, 100);
      analogWrite(predkoscSilnika2, 100);

    } else {
      digitalWrite(lewySilnik, LOW);
      digitalWrite(prawySilnik, LOW);

      analogWrite(predkoscSilnika1, 0);
      analogWrite(predkoscSilnika2, 0);

      if (kierunekRolety != 0) {
        poziom_akt_rolety = poziom_docelowy_ruchu;
        kierunekRolety = 0;
      }
    }
  

/////////////////////////////////////////////
// CZESC TEMPERATUROWA W PETLI

  // pobieranie temperatury
  sensors.requestTemperatures();
  int temperatura = sensors.getTempCByIndex(0);

  // sprawdzenie czy wykonano pierwszy obrót
  if(pierwszyObrot == 0){
    temperaturaZadana = temperatura;
  }

  

  // Tryby pracy 
  // 1 - wyświetlanie na okrągło dwóch ekranów 
  // 2 - wyświetlanie ekranu z temperaturą docelową
  if (tryb_pracy == 2 && millis() - ostatniObrot > 1000) {
      tryb_pracy = 1;
    }
  switch(tryb_pracy){
    case 1:
      if(millis() - poczatekEkranu > 0 && millis() - poczatekEkranu < 3000){

        char temperaturaC[20];
        sprintf(temperaturaC, "%d °C", temperatura);

        char temperaturaZadanaC[20];
        sprintf(temperaturaZadanaC, "%d °C", temperaturaZadana);

        display.clearBuffer();
        display.setFont(u8g2_font_adventurer_tr);
        display.drawStr(0, 20, "Temp: ");
        display.drawStr(80, 20, temperaturaC);
        
        display.drawStr(0, 40, "Temp zad: ");
        display.drawStr(80, 40, temperaturaZadanaC);
        display.sendBuffer();
      }

      if(millis() - poczatekEkranu > 3000 && millis() - poczatekEkranu < 6000 ){

        char wilgotnoscC[20];
        sprintf(wilgotnoscC, "%d %RH", wilgotnosc);

        char cisnienieC[20];
        sprintf(cisnienieC, "%.2f hPa", cisnienie);

        char wysokoscC[20];
        sprintf(wysokoscC, "%.2f m", wysokosc);

        display.clearBuffer();
        display.setFont(u8g2_font_adventurer_tr);
        display.drawStr(0, 20, "Wilg: ");
        display.drawStr(40, 20, wilgotnoscC);

        display.drawStr(0, 40, "Cisn: ");
        display.drawStr(40, 40, cisnienieC);

        display.drawStr(0, 60, "Wys: ");
        display.drawStr(40, 60, wysokoscC);
        display.sendBuffer();
      }
      if(millis() - poczatekEkranu > 6000 ){
        poczatekEkranu = millis();
      }
      break;
    case 2:
      pierwszyObrot = 1;
      char temperaturaZadanaC2[20];
      sprintf(temperaturaZadanaC2, "%d C", temperaturaZadana);

      display.clearBuffer();
      display.setFont(u8g2_font_adventurer_tr);
      display.drawStr(0, 20, "Temp zadana:");
      display.drawStr(0, 40, temperaturaZadanaC2);
      display.sendBuffer();

      break;
  }
//////////////////////////////////////////
// CZEŚĆ WILGOTNOŚĆ, WYSOKOŚĆ, CIŚNIENIE W PĘTLI
  // pomiary wilgotnosci


  if(millis() - czasWilgStart > dht.getMinimumSamplingPeriod() ){
    czasWilgStart = millis();
    wilgotnosc = dht.getHumidity();
  }

// pomiary ciśnienia i wysokości
  cisnienie = ps.readPressureMillibars();
  wysokosc = ps.pressureToAltitudeMeters(cisnienie);

}


void obrot(){
prawyWartosc = digitalRead(prawySkraj);
if(prawyWartosc != prevPrawySkraj){
  if(digitalRead(lewySkraj) != prawyWartosc && temperaturaZadana < 35){
    temperaturaZadana ++;
  }else if( digitalRead(lewySkraj) == prawyWartosc && temperaturaZadana > 0){
    temperaturaZadana --;
  }
  prevPrawySkraj = prawyWartosc;

  tryb_pracy = 2;
  ostatniObrot = millis();
}
}
