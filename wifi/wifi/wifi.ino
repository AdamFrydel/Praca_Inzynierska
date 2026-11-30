#include <WiFi.h>
#include <PubSubClient.h>

unsigned long ostatniaWiadomosc = 0;

const char* ssid = "315a"; //ZMIENIC na swoje
const char* password = "kameleon1234"; //ZMIENIC na swoje 
const char* mqtt_server = "192.168.1.100"; //ZMIENIC na swoje
const char* deviceName = "ESP32"; //poki co nie trzeba zmieniac 
//ale przy wiekszej ilosci urzaden kazde musi miec swoja nazwe


// node'y do odbierania wiadomości
const char* alarmOut = "esp32/alarmOut";
const char* temperaturaOut = "esp32/temperaturaOut";
const char* oswietlenieOut = "esp32/oswietlenieOut";
const char* przyciskOswietlenieOut = "esp32/przyciskOswietlenieOut";

// node'y do wysyłania wiadomości
const char* temperaturaIn = "esp32/temperaturaIn";
const char* oswietlenieIn = "esp32/oswietlenieIn";
const int ledPin = 33; //numer pinu diody, ZMIENIC JESLI TRZEBA 

WiFiClient espClient;
PubSubClient client(espClient);

void reconnect()
{
  while(!client.connect(deviceName)){
    Serial.println("Brak polaczenia");
    delay(1000);
  }
  Serial.println("Polaczono z serwerem !");
  client.subscribe(alarmOut);

}

void odbiorWiadomosci(char* temat, byte* zawartosc, unsigned int dlugosc)
{
  String pomoc;
  Serial.println("Odebrano wiadomosc:");
  Serial.print("\tTemat: ");
  Serial.println(temat);
  Serial.print("\tTresc: \"");
  for(int i=0; i<dlugosc; i++) 
  {
    Serial.print((char)zawartosc[i]);
    pomoc += (char)zawartosc[i];
  }
  Serial.println("\"");

  if (strcmp(temat, alarmOut) == 0)
  {
    if(pomoc == "1")
    {
     
      digitalWrite(ledPin, HIGH);
      Serial.println("LED1: ON"); 
    }
    else if(pomoc == "0")
    {
      digitalWrite(ledPin, LOW);
      Serial.println("LED1: OFF");
    }
    else
      Serial.println("Nieznana komenda, nie wiem co mam z tym zrobic");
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

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  ustawienieWifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(odbiorWiadomosci);
}
void loop()
{
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();

  // co 5 sekund wysylaj temperature 27
  unsigned long teraz = millis();
  if (teraz - ostatniaWiadomosc > 5000)
  {
    ostatniaWiadomosc = teraz;
    client.publish(temperaturaIn, "27");
    Serial.println("Wyslano temperature: 27");
  }
}