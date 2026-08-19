#include "BluetoothSerial.h"

BluetoothSerial SerialBT;
String cmd;

// Motor pins
#define IN1 26
#define IN2 27
#define IN3 14
#define IN4 12
#define ENA 25
#define ENB 33

// Ultrasonic sensor pins
#define TRIG_PIN 5
#define ECHO_PIN 18

// Buzzer pin
#define BUZZER_PIN 19

// Motor speed (0–255)
int motorSpeed = 100;

// Turn durations (in milliseconds)
const int SHORT_TURN_TIME = 400;   // ~45–90° turn
const int UTURN_TIME      = 1200;  // ~180° turn
const int BACKUP_TIME     = 400;   // short reverse when obstacle

// Obstacle avoidance settings
const int SAFE_DISTANCE   = 25;    // cm — stop & beep if closer
bool autoAvoidMode = false;

// Motor state tracking
bool motorsRunning = false;

// Buzzer settings
const int BEEP_DURATION   = 200;   // short single beep

void setup() {
  Serial.begin(9600);
  SerialBT.begin("VoiceControlledRobo");

  // Motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Ultrasonic pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  stopRobot();
  Serial.println("Robot ready. Commands: forward, back, left, right, u turn, stop, avoid/auto, manual, beep");
  beepPattern(3);  // startup confirmation
}

void loop() {
  if (SerialBT.available()) {
    cmd = SerialBT.readString();
    cmd.trim();
    cmd.toLowerCase();

    Serial.print("Received: ");
    Serial.println(cmd);

    beepPattern(1);  // command feedback

    if (cmd.indexOf("forward") != -1) {
      forward();
    }
    else if (cmd.indexOf("back") != -1 || cmd.indexOf("backward") != -1) {
      backward();
    }
    else if (cmd.indexOf("left") != -1) {
      left();
      delay(SHORT_TURN_TIME);
      stopRobot();
    }
    else if (cmd.indexOf("right") != -1) {
      right();
      delay(SHORT_TURN_TIME);
      stopRobot();
    }
    else if (cmd.indexOf("u turn") != -1 || cmd.indexOf("uturn") != -1) {
      uTurn();
    }
    else if (cmd.indexOf("stop") != -1) {
      stopRobot();
    }
    else if (cmd.indexOf("avoid") != -1 || cmd.indexOf("auto") != -1) {
      autoAvoidMode = true;
      Serial.println("Auto obstacle avoidance ENABLED");
      forward();
    }
    else if (cmd.indexOf("manual") != -1) {
      autoAvoidMode = false;
      Serial.println("Manual mode ENABLED");
      stopRobot();
    }
    else if (cmd.indexOf("beep") != -1) {
      beepPattern(5);
      Serial.println("Buzzer test!");
    }
  }

  // Obstacle detection — only when actually moving FORWARD
  if (isMovingForward()) {
    int distance = getDistance();

    if (distance > 0 && distance < SAFE_DISTANCE) {
      Serial.print("OBSTACLE DETECTED at ");
      Serial.print(distance);
      Serial.println(" cm → STOPPING & BEEPING!");

      stopRobot();           // Immediate stop
      beep(1000);            // 1-second warning beep

      delay(400);            // brief pause after beep

      // Auto-avoidance only if in auto mode
      if (autoAvoidMode) {
        backward();
        delay(BACKUP_TIME);
        stopRobot();
        delay(200);
        left();              // ← change to right() if you prefer the other direction
        delay(SHORT_TURN_TIME * 1.5);
        stopRobot();

        // Optional: automatically continue forward after avoidance
        // forward();
      }
    }
  }
}

// ────────────────────────────────────────────────
//  DIRECTION CHECK HELPERS
// ────────────────────────────────────────────────

bool isMovingForward() {
  return motorsRunning &&
         digitalRead(IN1) == HIGH && digitalRead(IN2) == LOW &&
         digitalRead(IN3) == HIGH && digitalRead(IN4) == LOW;
}

bool isMovingBackward() {
  return motorsRunning &&
         digitalRead(IN1) == LOW  && digitalRead(IN2) == HIGH &&
         digitalRead(IN3) == LOW  && digitalRead(IN4) == HIGH;
}

bool isTurningLeft() {
  return motorsRunning &&
         digitalRead(IN1) == HIGH && digitalRead(IN2) == LOW &&
         digitalRead(IN3) == LOW  && digitalRead(IN4) == HIGH;
}

bool isTurningRight() {
  return motorsRunning &&
         digitalRead(IN1) == LOW  && digitalRead(IN2) == HIGH &&
         digitalRead(IN3) == HIGH && digitalRead(IN4) == LOW;
}

bool isStopped() {
  return !motorsRunning;
}

// ────────────────────────────────────────────────
//  ULTRASONIC
// ────────────────────────────────────────────────

int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  int distance = duration * 0.034 / 2;
  return distance;
}

// ────────────────────────────────────────────────
//  BUZZER
// ────────────────────────────────────────────────

void beep(int ms = BEEP_DURATION) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void beepPattern(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(80);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < times - 1) delay(100);
  }
}

void beep(long ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

// ────────────────────────────────────────────────
//  MOTOR FUNCTIONS
// ────────────────────────────────────────────────

void forward() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  motorsRunning = true;
}

void backward() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  motorsRunning = true;
}

void left() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  motorsRunning = true;
}

void right() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  motorsRunning = true;
}

void uTurn() {
  right();
  delay(UTURN_TIME);
  stopRobot();
}

void stopRobot() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  motorsRunning = false;
}