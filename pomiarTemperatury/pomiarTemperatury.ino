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
unsigned long ostatniObrot = 0;

void setup() {
  Serial.begin(9600);
  sensors.begin();
  
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_ncenB08_tr);
  display.drawStr(0, 40, "Dane z dzisiaj");
  display.sendBuffer();

  pinMode(lewySkraj, INPUT);
  pinMode(prawySkraj, INPUT);
  prevPrawySkraj = digitalRead(prawySkraj);
  attachInterrupt(digitalPinToInterrupt(prawySkraj), obrot, CHANGE);
  delay(3000);

}

void loop() {
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  char temperatura[20];
  sprintf(temperatura, "%.2f °C", tempC);

  if (tryb_pracy == 2 && millis() - ostatniObrot > 1000) {
      tryb_pracy = 1;
    }
  switch(tryb_pracy){
    case 1:
      sprintf(temperatura, "%.2f °C", tempC);

      display.clearBuffer();
      display.setFont(u8g2_font_adventurer_tr);
      display.drawStr(0, 20, "Temp teraz: ");
      display.drawStr(0, 40, temperatura);
      display.sendBuffer();

      delay(3000);

      char temperaturaZadanaC[20];
      sprintf(temperaturaZadanaC, "%d °C", temperaturaZadana);

      display.clearBuffer();
      display.setFont(u8g2_font_adventurer_tr);
      display.drawStr(0, 20, "Temp zadana: ");
      display.drawStr(0, 40, temperaturaZadanaC);
      display.sendBuffer();

      delay(3000);
      break;
    case 2:
      char temperaturaZadanaC2[20];
      sprintf(temperaturaZadanaC2, "%d C", temperaturaZadana);

      display.clearBuffer();
      display.setFont(u8g2_font_adventurer_tr);
      display.drawStr(0, 20, "Temp zadana:");
      display.drawStr(0, 40, temperaturaZadanaC2);
      display.sendBuffer();

      break;
  }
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
