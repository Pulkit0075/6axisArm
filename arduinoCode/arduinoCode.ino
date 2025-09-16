#include <Servo.h>

// ----- Config -----
const long SERIAL_BAUD = 115200;

// Toggle this to stop echoing back to the ESP (Uno shares the same UART for PC + ESP)
#define ECHO_BACK_TO_ESP 1
const char* ECHO_PREFIX = "ECHO: ";

// Map your joints here
// Standard servos (angle):
Servo jointA; // e.g., base
Servo jointB; // e.g., shoulder
Servo jointC; // e.g., elbow
// Continuous servos (speed):
Servo cr1;    // e.g., wrist rotate
Servo cr2;
Servo cr3;

// Pins (change to your wiring)
const uint8_t PIN_A  = 3;
const uint8_t PIN_B  = 5;
const uint8_t PIN_C  = 6;
const uint8_t PIN_S1 = 9;
const uint8_t PIN_S2 = 10;
const uint8_t PIN_S3 = 11;

// Pulse ranges (tune to your servos)
const int US_MIN = 1000;
const int US_MAX = 2000;
const int US_NEUTRAL = 1500;

// Per-servo neutral trims for CR servos (µs)
int crTrim[3] = {0, 0, 0};

// Optional: ramping for angle moves
struct Ramp {
  int current = 90;
  int target = 90;
  int stepPerMs = 2; // deg per 10ms tick (below)
} rA, rB, rC;

String rxBuf;

void setAngle(Servo& s, Ramp& r, int deg) {
  deg = constrain(deg, 0, 180);
  r.target = deg;
}

void tickRamps() {
  // Called every 10ms: move a little towards target
  auto stepOne = [](Servo& s, Ramp& r){
    int d = r.target - r.current;
    if (d == 0) return;
    int step = (d > 0 ? 1 : -1) * max(1, abs(d)/8); // accelerate a bit
    r.current += step;
    r.current = constrain(r.current, 0, 180);
    s.write(r.current);
  };
  stepOne(jointA, rA);
  stepOne(jointB, rB);
  stepOne(jointC, rC);
}

void setSpeed(Servo& s, int idx, int pct) {
  pct = constrain(pct, -100, 100);
  if (abs(pct) < 3) pct = 0; // deadband
  int span = (US_MAX - US_MIN) / 2; // ~500 µs
  int us = US_NEUTRAL + crTrim[idx] + (pct * span) / 100;
  us = constrain(us, US_MIN, US_MAX);
  s.writeMicroseconds(us);
}

void applyCommand(const String& key, int value) {
  if (key == "A") setAngle(jointA, rA, value);
  else if (key == "B") setAngle(jointB, rB, value);
  else if (key == "C") setAngle(jointC, rC, value);
  else if (key == "S1") setSpeed(cr1, 0, value);
  else if (key == "S2") setSpeed(cr2, 1, value);
  else if (key == "S3") setSpeed(cr3, 2, value);
}

void parseLine(const String& line) {
  int c = line.indexOf(':');
  if (c < 0) return;
  String key = line.substring(0, c);
  int val = line.substring(c+1).toInt();
  applyCommand(key, val);
}

unsigned long lastRamp = 0;

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);
  Serial.println(F("Arduino ready — echoing incoming commands."));

  jointA.attach(PIN_A);
  jointB.attach(PIN_B);
  jointC.attach(PIN_C);
  cr1.attach(PIN_S1);
  cr2.attach(PIN_S2);
  cr3.attach(PIN_S3);

  // Safe defaults
  rA.current = rA.target = 90; jointA.write(90);
  rB.current = rB.target = 90; jointB.write(90);
  rC.current = rC.target = 90; jointC.write(90);
  setSpeed(cr1, 0, 0);
  setSpeed(cr2, 1, 0);
  setSpeed(cr3, 2, 0);
}

void loop() {
  // Read newline-terminated messages like "A:120\n", "S1:-40\n"
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (rxBuf.length()) {
        // ---- ECHO the full command line back out ----
#if ECHO_BACK_TO_ESP
        Serial.print(ECHO_PREFIX);
        Serial.println(rxBuf);
#endif
        // ---- Apply command to servos ----
        parseLine(rxBuf);
        rxBuf = "";
      }
    } else {
      rxBuf += ch;
      if (rxBuf.length() > 64) rxBuf = ""; // avoid overflow
    }
  }

  // Ramp the standard servos every ~10 ms
  unsigned long now = millis();
  if (now - lastRamp >= 10) {
    lastRamp = now;
    tickRamps();
  }
}
