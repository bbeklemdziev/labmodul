/*
  LM_UNO_Test.ino – testovací program pre LABmodul UNO (model LM-UNO-R2)
  Výrobca: RB-Research s.r.o. – https://bbeklemdziev.github.io/labmodul/
  Doska:   Arduino UNO R3
  Knižnica: LiquidCrystal I2C (Frank de Brabander) – Nástroje > Spravovať knižnice

  Funkcie (podľa návodu na použitie, str. 15):
    SW1–SW6   -> LED D1–D6
    SW8       -> MOTOR, otáčky podľa potenciometra RV2 (PWM na D3)
    SW9–SW11  -> bzučiak BZ1 500 / 1000 / 1500 Hz (prepojka J1 musí byť nasadená)
    SW13–SW15 -> reproduktor (SPEAKER) 440 / 880 / 1320 Hz
  Displej: 1. riadok "LABmodul P:xxxx" (hodnota potenciometra 0–1023)
           2. riadok "Tlacidlo: n"     (číslo stlačeného tlačidla SWn, 1–16)

  POZOR: pin D1 (TX) je 3. riadok klávesnice – v programe nepoužívajte Serial.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x20, 16, 2);

const int LED[6]    = {A0, A1, A2, 13, 12, 5};   // LED D1–D6, svietia pri LOW
const int RIADOK[4] = {4, 2, 1, 5};              // riadky klávesnice (výstupy)
const int STLPEC[4] = {10, 9, 8, 7};             // stĺpce klávesnice (vstupy)
const int PIN_MOTOR = 3;
const int PIN_REPRO = 6;
const int PIN_BZUC  = 11;
const int PIN_POT   = A3;

bool led6Zapnuta = false;   // D5 je spoločný pre LED 6 a 4. riadok klávesnice
int  aktivnyTon  = 0;       // aktuálne hrajúci tón (Hz) – aby sa tone() nevolal stále dookola
int  tonPin      = -1;

// Vráti číslo stlačeného tlačidla 1–16 alebo 0, ak nie je stlačené žiadne.
int citajKlavesnicu() {
  int vysledok = 0;
  for (int r = 0; r < 4; r++) {
    for (int k = 0; k < 4; k++) digitalWrite(RIADOK[k], HIGH);
    digitalWrite(RIADOK[r], LOW);
    delayMicroseconds(5);
    for (int s = 0; s < 4 && vysledok == 0; s++) {
      if (digitalRead(STLPEC[s]) == LOW) vysledok = s * 4 + r + 1;
    }
  }
  for (int k = 0; k < 4; k++) digitalWrite(RIADOK[k], HIGH);
  digitalWrite(LED[5], led6Zapnuta ? LOW : HIGH);   // obnov stav LED 6 na D5
  return vysledok;
}

void hraj(int pin, int frekvencia) {
  if (pin == tonPin && frekvencia == aktivnyTon) return;
  noTone(PIN_BZUC);
  noTone(PIN_REPRO);
  if (frekvencia > 0) tone(pin, frekvencia);
  tonPin = pin;
  aktivnyTon = frekvencia;
}

void setup() {
  lcd.init();
  lcd.backlight();

  for (int i = 0; i < 6; i++) { pinMode(LED[i], OUTPUT); digitalWrite(LED[i], HIGH); }
  for (int r = 0; r < 4; r++) { pinMode(RIADOK[r], OUTPUT); digitalWrite(RIADOK[r], HIGH); }
  for (int s = 0; s < 4; s++) pinMode(STLPEC[s], INPUT_PULLUP);

  pinMode(PIN_MOTOR, OUTPUT); digitalWrite(PIN_MOTOR, LOW);
  pinMode(PIN_REPRO, OUTPUT);
  pinMode(PIN_BZUC, OUTPUT);
  pinMode(PIN_POT, INPUT);

  lcd.setCursor(0, 0); lcd.print("LABmodul UNO");
  lcd.setCursor(0, 1); lcd.print("RB-Research");
  delay(1500);
  lcd.clear();
}

void loop() {
  int pot = analogRead(PIN_POT);
  int t = citajKlavesnicu();

  // LED 1–6
  for (int i = 0; i < 6; i++) {
    bool zap = (t == i + 1);
    if (i == 5) led6Zapnuta = zap;
    digitalWrite(LED[i], zap ? LOW : HIGH);
  }

  // zvuk
  switch (t) {
    case 9:  hraj(PIN_BZUC, 500);   break;
    case 10: hraj(PIN_BZUC, 1000);  break;
    case 11: hraj(PIN_BZUC, 1500);  break;
    case 13: hraj(PIN_REPRO, 440);  break;
    case 14: hraj(PIN_REPRO, 880);  break;
    case 15: hraj(PIN_REPRO, 1320); break;
    default: hraj(-1, 0);           break;
  }

  // motor – PWM na D3 funguje, iba keď nehrá tone()
  if (t == 8) analogWrite(PIN_MOTOR, pot / 4);
  else        digitalWrite(PIN_MOTOR, LOW);

  // displej
  char r1[17], r2[17];
  snprintf(r1, sizeof(r1), "LABmodul P:%04d", pot);
  if (t) snprintf(r2, sizeof(r2), "Tlacidlo: %-2d    ", t);
  else   snprintf(r2, sizeof(r2), "Tlacidlo: --    ");
  lcd.setCursor(0, 0); lcd.print(r1);
  lcd.setCursor(0, 1); lcd.print(r2);

  delay(50);
}
