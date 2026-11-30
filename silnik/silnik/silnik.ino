const int predkoscSilnika1 = 25;
const int predkoscSilnika2 = 26;
const int lewySilnik = 22;
const int prawySilnik = 21;

void setup() {
  pinMode(predkoscSilnika1,OUTPUT);
  pinMode(lewySilnik,OUTPUT);
  pinMode(prawySilnik, OUTPUT);

}

void loop() {
  digitalWrite(lewySilnik, HIGH);
  digitalWrite(prawySilnik, LOW);
  analogWrite(predkoscSilnika1,90);
  analogWrite(predkoscSilnika2,90);

}
