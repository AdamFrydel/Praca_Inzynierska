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
const int fotoRez = 36;
float pomiarSwiat;
int poziom_oswietlenia = 0;
// sterowanie roletami
const int predkoscSilnika1 = 25;
const int predkoscSilnika2 = 26;
const int lewySilnik = 15;
const int prawySilnik = 19;

int poziom_akt_rolety = 0;
int poziom_zad_rolety = 0;

unsigned long czas_startu_ruchu = 0;
unsigned long czas_ile_podnoszenia = 0;
unsigned long czas_do_kolejnego_podniesienia = 0;

int kierunekRolety = 0;
int poziom_docelowy_ruchu = 0;
const int PODNOSZENIE = 200;
const int DO_NASTEPNEGO = 1000;


volatile int poziomOswZdalny = 0;
volatile int poziomZdalnyRolet = 0;
volatile bool oswietlenie_zdalne = 0;

/////////////////////////////////////////////////////////
//TEMPERATURA
// odczyt temperatury
#include <OneWire.h>
#include <DallasTemperature.h>
const int odczytTemp = 4;
OneWire oneWire(odczytTemp);
DallasTemperature sensors(&oneWire);

int temperatura = 0;
unsigned long czasTemp = 0;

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

// dostępne gesty deaktywujące alarm 
enum GestDeakt {
  G_KCIUK_GORA, G_KCIUK_DOL,
  G_PINCH, G_GRAB, G_TAP,
  G_1_PALEC, G_2_PALCE, G_3_PALCE, G_4_PALCE, G_5_PALCOW
};

pag7660* Gesture = nullptr;
volatile GestDeakt gestDeaktywujacy = G_KCIUK_GORA;   
volatile bool zmianaGestu = false;

const int buzzer = 33;
const int pirPin = 14;
bool ruch = 0;
volatile bool alarmAktywny = 0;
unsigned long alarm_czas = millis();
bool polaczenie_zdalne = 0;

// deklaracja funkcji przerwaniowych 
void IRAM_ATTR obrot();
void IRAM_ATTR obslugaAlarmu();

bool gestWymagaTrybuThumb(GestDeakt g) {
  return g == G_KCIUK_GORA || g == G_KCIUK_DOL;
}

void inicjujCzujnikGestow() {
  if (Gesture) { delete Gesture; Gesture = nullptr; }

  if (gestWymagaTrybuThumb(gestDeaktywujacy))
    Gesture = new pag7660(GESTURE_THUMB_MODE);
  else
    Gesture = new pag7660();

  if (Gesture->init()) Serial.println("Czujnik gestów sprawny");
  else                 Serial.println("Czujnik gestów niesprawny");
}

bool czyGestDeaktywujacy(const pag7660_gesture_t& r) {
  switch (gestDeaktywujacy) {
    // thumb mode
    case G_KCIUK_GORA: return r.thumb.up;
    case G_KCIUK_DOL:  return r.thumb.down;

    case G_TAP:   return r.type == 0 && r.cursor.type == 1 && r.cursor.select;
    case G_GRAB:  return r.type == 0 && r.cursor.type == 2 && r.cursor.select;
    case G_PINCH: return r.type == 0 && r.cursor.type == 3 && r.cursor.select;

    case G_1_PALEC:  return r.type == 1;
    case G_2_PALCE:  return r.type == 2;
    case G_3_PALCE:  return r.type == 3;
    case G_4_PALCE:  return r.type == 4;
    case G_5_PALCOW: return r.type == 5;
  }
  return false;
}

///////////////////////////////////////////////////////////////////////////////////
// WIFI + MQTT
#include <WiFi.h>
#include <PubSubClient.h>

unsigned long ostatniaWiadomosc = 0;

const char* ssid = "315a"; 
const char* password = "kameleon1234";  
const char* mqtt_server = "192.168.1.100";
const char* deviceName = "ESP32";

// node'y do odbierania wiadomości
const char* alarmOut = "esp32/alarmOut";
const char* temperaturaOut = "esp32/temperaturaOut";
const char* oswietlenieOut = "esp32/oswietlenieOut";
const char* przyciskOswietlenieOut = "esp32/przyciskOswietlenieOut";
const char* roletyOut = "esp32/roletyOut";
const char* gestyOut = "esp32/gestyOut";

// node'y do wysyłania wiadomości
const char* temperaturaIn = "esp32/temperaturaIn";
const char* oswietlenieIn = "esp32/oswietlenieIn";
const char* cisnienieIn = "esp32/cisnienieIn";
const char* wysokoscIn = "esp32/wysokoscIn";
const char* wilgotnoscIn = "esp32/wilgotnoscIn";


WiFiClient espClient;
PubSubClient client(espClient);

unsigned long ostatniaProbaMqtt = 0;

void reconnect()
{
  if (millis() - ostatniaProbaMqtt < 5000) return;
  ostatniaProbaMqtt = millis();

  if (client.connect(deviceName))
  {
    Serial.println("Polaczono z serwerem MQTT!");
    client.subscribe(alarmOut);
    client.subscribe(temperaturaOut);
    client.subscribe(oswietlenieOut);
    client.subscribe(przyciskOswietlenieOut);
    client.subscribe(roletyOut);
    client.subscribe(gestyOut);
  }
  else
  {
    Serial.print("Blad MQTT, rc=");
    Serial.println(client.state());
  }
}

void odbiorWiadomosci(char* temat, byte* zawartosc, unsigned int dlugosc)
{
  String pomoc;
  Serial.println("Odebrano wiadomosc:");
  Serial.print("\tTemat: ");
  Serial.println(temat);
  Serial.print("\tTresc: \"");
  for(unsigned int i=0; i<dlugosc; i++) 
  {
    Serial.print((char)zawartosc[i]);
    pomoc += (char)zawartosc[i];
  }
  Serial.println("\"");

  // odbieranie alarmu
  if (strcmp(temat, alarmOut) == 0)
  {
    if(pomoc == "1")
    {
      polaczenie_zdalne = 1;
      alarmAktywny = 1;
    }else if(pomoc == "0" && polaczenie_zdalne == 1){
      alarmAktywny = 0;
      polaczenie_zdalne = 0;
      digitalWrite(buzzer, LOW);
    }
  }
  // odbieranie temperatury zadanej
  else if (strcmp(temat, temperaturaOut) == 0)
    {
      int t = pomoc.toInt();
      temperaturaZadana = constrain(t, 0, 35);
      pierwszyObrot = 1;   
    }
  // odbieranie oswietlenia zadanego
  else if (strcmp(temat, oswietlenieOut) == 0)
    {
      int p = pomoc.toInt();
      poziomOswZdalny = constrain(p, 0, 8);
    }
  // odbieranie czy wlaczyc czy wylaczyc oswietlenie zadane
  else if (strcmp(temat, przyciskOswietlenieOut) == 0)
    {
      if(pomoc == "1")
      {
        oswietlenie_zdalne = 1;
        poziomZdalnyRolet = poziom_akt_rolety;
      }else if(pomoc == "0"){
        oswietlenie_zdalne = 0;
      }
    }
  else if (strcmp(temat, roletyOut) == 0)
  {
    int r = pomoc.toInt();
    poziomZdalnyRolet = constrain(r, 0, 8);
  }
  // odbieranie gestu deaktywującego alarm
  else if (strcmp(temat, gestyOut) == 0)
  {
    pomoc.trim();
    GestDeakt nowy = gestDeaktywujacy;
    bool ok = true;

    if      (pomoc == "kciuk w gore") nowy = G_KCIUK_GORA;
    else if (pomoc == "kciuk w dol")  nowy = G_KCIUK_DOL;
    else if (pomoc == "pinch")        nowy = G_PINCH;
    else if (pomoc == "grab")         nowy = G_GRAB;
    else if (pomoc == "tap")          nowy = G_TAP;
    else if (pomoc == "1 palec")      nowy = G_1_PALEC;
    else if (pomoc == "2 palce")      nowy = G_2_PALCE;
    else if (pomoc == "3 palce")      nowy = G_3_PALCE;
    else if (pomoc == "4 palce")      nowy = G_4_PALCE;
    else if (pomoc == "5 palcow")     nowy = G_5_PALCOW;
    else ok = false;

    if (ok && nowy != gestDeaktywujacy) {
      gestDeaktywujacy = nowy;
      zmianaGestu = true;      
    }
  }
}

void ustawienieWifi()
{
  delay(10);
  Serial.println();
  Serial.print("Laczenie z ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Polaczono z wifi");
}

//////////////////////////////////////////
void setup() {
  
  Serial.begin(9600);
  // Rozpoczęcie pracy wifi
  ustawienieWifi();
  client.setServer(mqtt_server, 1883);
  client.setSocketTimeout(2); 
  client.setCallback(odbiorWiadomosci);
  
  // Rozpoczęcie pomiarów temperatury
  sensors.begin();
  sensors.setWaitForConversion(false);
  sensors.requestTemperatures();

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
  dht.setup(czujnik_wilg); 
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
    attachInterrupt(digitalPinToInterrupt(pirPin), obslugaAlarmu, RISING);
    while(!Serial) {
        delay(100);
    }
    // inicjalizacja czujnika gestów w trybie zależnym od wybranego gestu
    inicjujCzujnikGestow();

  }



  ////////////////////////////////////////////////
  void loop() {
    // zmiana gestu deaktywującego (wymaga ponownej inicjalizacji czujnika)
    if (zmianaGestu) {
      zmianaGestu = false;
      inicjujCzujnikGestow();
    }

    // łączenie się ponowne z wifi
    if (!client.connected())
    {
      reconnect();
      }
    else{
      client.loop();  
      unsigned long teraz = millis();
      if (teraz - ostatniaWiadomosc > 5000)
      {
        // wysyłanie pomiarów temperatury
        ostatniaWiadomosc = teraz;
        char tempBufor[8];
        snprintf(tempBufor, sizeof(tempBufor), "%d", temperatura);
        client.publish(temperaturaIn, tempBufor);
        // wysyłanie poziomu oświetlenia
        char oswietBufor[8];
        snprintf(oswietBufor, sizeof(oswietBufor), "%d", poziom_oswietlenia);
        client.publish(oswietlenieIn, oswietBufor);

        // wysyłanie ciśnienia, wysokosci oraz wilgotności 
        char wilgBufor[16];
        snprintf(wilgBufor, sizeof(wilgBufor), "%d %%RH", wilgotnosc);
        client.publish(wilgotnoscIn, wilgBufor);

        char cisnBufor[20];
        snprintf(cisnBufor, sizeof(cisnBufor), "%.2f hPa", cisnienie);
        client.publish(cisnienieIn, cisnBufor);

        char wysBufor[20];
        snprintf(wysBufor, sizeof(wysBufor), "%.2f m", wysokosc);
        client.publish(wysokoscIn, wysBufor);
      }
    }
  // Tryb pracy bez alarmu 
  if(alarmAktywny == 0){
  ////////////////////////////////////////////
  //CZESC OSWIETLENIOWA W PETLI  
    // pobieranie Natężenia światła
    // Część odpowiadająca za listwę LED
    pomiarSwiat = analogRead(fotoRez);
    Serial.println(pomiarSwiat);
    pixels.clear();
    

    

    // dla Rolet jeżeli ilość światła jest zbyt wysoka
    if(oswietlenie_zdalne == 0){
      if(pomiarSwiat<50){
        pixels.show();

        poziom_zad_rolety = 0;
        poziom_oswietlenia = 0;

      }else if(pomiarSwiat < 200 ){
        pixels.show();

        poziom_zad_rolety = 3;
        poziom_oswietlenia = 0;

      }else if(pomiarSwiat < 400){
        pixels.show();

        poziom_zad_rolety = 6;
        poziom_oswietlenia = 0;

      }else if(pomiarSwiat<700){
        pixels.show();

        poziom_zad_rolety = 8;
        poziom_oswietlenia = 0;
      }
      // Rolety otwarte badamy poziomy oświetlenia
      else if(pomiarSwiat < 1100){
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 0;


      }else if(pomiarSwiat < 1300){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 1;

      }else if(pomiarSwiat < 1500){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 2;

      }else if(pomiarSwiat < 1700){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 3;

      }else if(pomiarSwiat < 1800){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 4;


      }else if(pomiarSwiat < 1900){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 5;



      }else if(pomiarSwiat < 2000){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.setPixelColor(5, pixels.Color(150, 150, 0));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 6;

      }else if(pomiarSwiat < 2100){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.setPixelColor(5, pixels.Color(150, 150, 0));
        pixels.setPixelColor(6, pixels.Color(150, 0, 0));
        pixels.show();
        poziom_zad_rolety = 8;
        poziom_oswietlenia = 7;


      }else {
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
        poziom_oswietlenia = 8;

      }
    }else if(oswietlenie_zdalne == 1){
      poziom_zad_rolety = poziomZdalnyRolet;
      if(poziomOswZdalny == 0){
        pixels.show();
        poziom_oswietlenia = poziomOswZdalny;

      }else if(poziomOswZdalny == 1){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.show();
        poziom_oswietlenia = 1;

      }else if(poziomOswZdalny == 2){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.show();
        poziom_oswietlenia = 2;

      }else if(poziomOswZdalny == 3){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.show();
        poziom_oswietlenia = 3;

      }else if(poziomOswZdalny == 4){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.show();
        poziom_oswietlenia = 4;

      }else if(poziomOswZdalny == 5){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.show();
        poziom_oswietlenia = 5;

      }else if(poziomOswZdalny == 6){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.setPixelColor(5, pixels.Color(150, 150, 0));
        pixels.show();
        poziom_oswietlenia = 6;

      }else if(poziomOswZdalny == 7){
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.setPixelColor(5, pixels.Color(150, 150, 0));
        pixels.setPixelColor(6, pixels.Color(150, 0, 0));
        pixels.show();
        poziom_oswietlenia = 7;

      }else{   
        pixels.setPixelColor(0, pixels.Color(150, 150, 150));
        pixels.setPixelColor(1, pixels.Color(150, 150, 150));
        pixels.setPixelColor(2, pixels.Color(0, 150, 0));
        pixels.setPixelColor(3, pixels.Color(0, 150, 0));
        pixels.setPixelColor(4, pixels.Color(150, 150, 0));
        pixels.setPixelColor(5, pixels.Color(150, 150, 0));
        pixels.setPixelColor(6, pixels.Color(150, 0, 0));
        pixels.setPixelColor(7, pixels.Color(150, 0, 0));
        pixels.show();
        poziom_oswietlenia = 8;
      }
    }

    // eliminacja wszystkich przeskoków oraz pracy "góra dół"
    if(millis() - czas_do_kolejnego_podniesienia > DO_NASTEPNEGO){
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
            digitalWrite(lewySilnik, LOW);
            digitalWrite(prawySilnik, HIGH);
          } else {
            digitalWrite(lewySilnik, HIGH);
            digitalWrite(prawySilnik, LOW);
          }

          analogWrite(predkoscSilnika1, 100);
          analogWrite(predkoscSilnika2, 100);

        } else {
          czas_do_kolejnego_podniesienia = millis();

          digitalWrite(lewySilnik, LOW);
          digitalWrite(prawySilnik, LOW);

          analogWrite(predkoscSilnika1, 0);
          analogWrite(predkoscSilnika2, 0);

          if (kierunekRolety != 0) {
            poziom_akt_rolety = poziom_docelowy_ruchu;
            kierunekRolety = 0;
          }
        }
    }

  /////////////////////////////////////////////
  // CZESC TEMPERATUROWA W PETLI

    // pobieranie temperatury
    if(millis() - czasTemp >= 1000){
    czasTemp = millis();
    float t = sensors.getTempCByIndex(0);     
    if(t != DEVICE_DISCONNECTED_C){            
      temperatura = (int)round(t);
    }
    sensors.requestTemperatures();              
  }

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
          sprintf(temperaturaC, "%d C", temperatura);

          char temperaturaZadanaC[20];
          sprintf(temperaturaZadanaC, "%d C", temperaturaZadana);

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
          sprintf(wilgotnoscC, "%d %%RH", wilgotnosc);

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

//////////////////////////////////////////////////    
  // Tryb pracy jeżeli został załączony alarm






  }else if(alarmAktywny == 1){
    ////////////////////////////////////////////
  //jeżeli jest alarm to wszystkie ledy migają na czerwono  
    if(millis() - alarm_czas < 1000){
    pixels.clear();
    pixels.setPixelColor(0, pixels.Color(150, 0, 0));
    pixels.setPixelColor(1, pixels.Color(150, 0, 0));
    pixels.setPixelColor(2, pixels.Color(150, 0, 0));
    pixels.setPixelColor(3, pixels.Color(150, 0, 0));
    pixels.setPixelColor(4, pixels.Color(150, 0, 0));
    pixels.setPixelColor(5, pixels.Color(150, 0, 0));
    pixels.setPixelColor(6, pixels.Color(150, 0, 0));
    pixels.setPixelColor(7, pixels.Color(150, 0, 0));
    pixels.show();

    display.clearBuffer();
    display.setFont(u8g2_font_adventurer_tr);
    display.drawStr(0, 40, "ALARM !!!");
    display.sendBuffer();
    digitalWrite(buzzer, HIGH);
    }else if(millis() - alarm_czas < 2000 ){
      pixels.clear();
      pixels.show();
      display.clearBuffer();
      display.sendBuffer();
      digitalWrite(buzzer, LOW);
    }else{
      alarm_czas = millis();

    }
    

      poziom_zad_rolety = 8;

  // OBSŁUGA ROLET W STANIE ALARMU BEZ ZMIAN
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

  // OBSŁUGA WYŁĄCZENIA ALARMU ZA POMOCĄ CZUJNIKA GESTÓW
    pag7660_gesture_t result;
    if (Gesture && Gesture->getResult(result)) {
      if (czyGestDeaktywujacy(result)){
        alarmAktywny = 0;
        polaczenie_zdalne = 0;
        digitalWrite(buzzer, LOW);
        pixels.clear();
        pixels.show();
        display.clearBuffer();
        display.sendBuffer();
      }   
    }

  }

}


void IRAM_ATTR obrot(){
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


void IRAM_ATTR obslugaAlarmu(){
    alarmAktywny = 1;

}
