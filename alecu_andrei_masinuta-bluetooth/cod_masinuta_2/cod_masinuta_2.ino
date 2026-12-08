/*
  4WD BLE car: Arduino Uno + L298N + UART BLE module (HM-10 or similar)

  Commands:
    F forward      B backward     L spin left    R spin right
    G fwd-left     I fwd-right    H back-left    J back-right
    S stop         0-9 speed      q full speed
*/

#include <SoftwareSerial.h>

// L298N pins
const byte ENA = 5;   // left speed (PWM)
const byte IN1 = 8;
const byte IN2 = 7;
const byte IN3 = 9;
const byte IN4 = 10;
const byte ENB = 6;   // right speed (PWM)

// BLE: Arduino RX = 2 (to module TXD), Arduino TX = 3 (to module RXD)
SoftwareSerial ble(2, 3);

int speedValue = 180;                       // 0-255
char currentMove = 'S';
const unsigned long COMMAND_TIMEOUT_MS = 0; // e.g. 500 to auto-stop, 0 = off
unsigned long lastCommand = 0;

// value: -255 (full reverse) to 255 (full forward)
void setSide(byte en, byte inA, byte inB, int value) {
  digitalWrite(inA, value > 0 ? HIGH : LOW);
  digitalWrite(inB, value < 0 ? HIGH : LOW);
  analogWrite(en, constrain(abs(value), 0, 255));
}

void drive(int left, int right) {
  setSide(ENA, IN1, IN2, right);  // channel A = right wheels
  setSide(ENB, IN3, IN4, left);   // channel B = left wheels
}

void applyMove() {
  int s = speedValue;
  int slow = s / 2;

  switch (currentMove) {
    case 'F': drive( s,  s);       break;
    case 'B': drive(-s, -s);       break;
    case 'L': drive(-s,  s);       break;
    case 'R': drive( s, -s);       break;
    case 'G': drive( slow,  s);    break;
    case 'I': drive( s,  slow);    break;
    case 'H': drive(-slow, -s);    break;
    case 'J': drive(-s, -slow);    break;
    default:  drive(0, 0);         break;
  }
}

void handleCommand(char c) {
  if (c >= '0' && c <= '9') {
    speedValue = map(c - '0', 0, 9, 80, 255);
  } else if (c == 'q') {
    speedValue = 255;
  } else if (strchr("FBLRGIHJS", c) && c != '\0') {
    currentMove = c;
  } else {
    return;               // ignore newlines and unknown characters
  }
  lastCommand = millis();
  applyMove();
  Serial.print(F("Command: "));
  Serial.println(c);
}

void setup() {
  const byte pins[] = {ENA, IN1, IN2, IN3, IN4, ENB};
  for (byte p : pins) pinMode(p, OUTPUT);
  drive(0, 0);

  Serial.begin(9600);     // USB, for testing
  ble.begin(9600);        // HM-10 default baud rate
  Serial.println(F("Car ready"));
}

void loop() {
  if (ble.available())    handleCommand(ble.read());
  if (Serial.available()) handleCommand(Serial.read());

  if (COMMAND_TIMEOUT_MS > 0 && currentMove != 'S' &&
      millis() - lastCommand > COMMAND_TIMEOUT_MS) {
    currentMove = 'S';
    applyMove();
  }
}