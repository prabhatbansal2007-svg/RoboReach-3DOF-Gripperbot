#include <ESP32Servo.h>

Servo clawServo;
Servo elbowServo;
Servo wristServo;
Servo shoulderServo;

// ---------- FlySky Receiver Input Pins ----------
const int CLAW_RX_PIN     = 16; // GPIO 16 (RX2) -> 2-Pos Switch for Claw
const int ELBOW_RX_PIN    = 17; // GPIO 17 (TX2) -> Stick/Knob for Elbow
const int WRIST_RX_PIN    = 32; // GPIO 32       -> Stick/Knob for Wrist
const int SHOULDER_RX_PIN = 33; // GPIO 33       -> 3-Pos Switch (SwC) for Shoulder

// ---------- Servo Output Pins (Safe GPIOs, avoiding strapping Pin 12) ----------
const int CLAW_SERVO_PIN     = 13;
const int ELBOW_SERVO_PIN    = 14;
const int WRIST_SERVO_PIN    = 18;
const int SHOULDER_SERVO_PIN = 19;

// ---------- Claw Settings (Switch: 0 <-> 90) ----------
const int CLAW_POS_1    = 0;
const int CLAW_POS_2    = 90;
const int CLAW_STEP     = 3;
const int CLAW_INTERVAL = 12;

int clawCurrent = CLAW_POS_1;
int clawTarget  = CLAW_POS_1;
unsigned long lastClawMove = 0;

// ---------- Elbow Settings (Slow Proportional Hold: 0 - 180) ----------
const int ELBOW_MIN      = 0;
const int ELBOW_MAX      = 180;
const int ELBOW_START    = 90;
const int ELBOW_STEP     = 1;
const int ELBOW_INTERVAL = 15;
const int ELBOW_DEADBAND = 3;

int elbowCurrent = ELBOW_START;
int elbowTarget  = ELBOW_START;
unsigned long lastElbowMove = 0;

// ---------- Wrist Settings (Fast Proportional Hold: 0 - 180) ----------
const int WRIST_MIN      = 0;
const int WRIST_MAX      = 180;
const int WRIST_START    = 90;
const int WRIST_STEP     = 2;
const int WRIST_INTERVAL = 10;
const int WRIST_DEADBAND = 3;

int wristCurrent = WRIST_START;
int wristTarget  = WRIST_START;
unsigned long lastWristMove = 0;

// ---------- Shoulder Settings (3-Position Switch: 0 - 45 - 90) ----------
const int SHOULDER_POS_1    = 0;
const int SHOULDER_POS_2    = 45;
const int SHOULDER_POS_3    = 90;
const int SHOULDER_STEP     = 1;  // Slow, smooth step for heavy shoulder load
const int SHOULDER_INTERVAL = 15; // 15ms per degree

int shoulderCurrent = SHOULDER_POS_2; // Boots safely at 45 deg
int shoulderTarget  = SHOULDER_POS_2;
unsigned long lastShoulderMove = 0;

// ---------- Non-Blocking Interrupt Variables ----------
volatile unsigned long clawRiseTime     = 0;
volatile unsigned long clawPulse        = 1500;

volatile unsigned long elbowRiseTime    = 0;
volatile unsigned long elbowPulse       = 1500;

volatile unsigned long wristRiseTime    = 0;
volatile unsigned long wristPulse       = 1500;

volatile unsigned long shoulderRiseTime = 0;
volatile unsigned long shoulderPulse    = 1500;

void IRAM_ATTR onClawChange() {
  unsigned long now = micros();
  if (digitalRead(CLAW_RX_PIN) == HIGH) {
    clawRiseTime = now;
  } else {
    unsigned long width = now - clawRiseTime;
    if (width >= 900 && width <= 2100) clawPulse = width;
  }
}

void IRAM_ATTR onElbowChange() {
  unsigned long now = micros();
  if (digitalRead(ELBOW_RX_PIN) == HIGH) {
    elbowRiseTime = now;
  } else {
    unsigned long width = now - elbowRiseTime;
    if (width >= 900 && width <= 2100) elbowPulse = width;
  }
}

void IRAM_ATTR onWristChange() {
  unsigned long now = micros();
  if (digitalRead(WRIST_RX_PIN) == HIGH) {
    wristRiseTime = now;
  } else {
    unsigned long width = now - wristRiseTime;
    if (width >= 900 && width <= 2100) wristPulse = width;
  }
}

void IRAM_ATTR onShoulderChange() {
  unsigned long now = micros();
  if (digitalRead(SHOULDER_RX_PIN) == HIGH) {
    shoulderRiseTime = now;
  } else {
    unsigned long width = now - shoulderRiseTime;
    if (width >= 900 && width <= 2100) shoulderPulse = width;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(CLAW_RX_PIN, INPUT);
  pinMode(ELBOW_RX_PIN, INPUT);
  pinMode(WRIST_RX_PIN, INPUT);
  pinMode(SHOULDER_RX_PIN, INPUT);

  attachInterrupt(digitalPinToInterrupt(CLAW_RX_PIN), onClawChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ELBOW_RX_PIN), onElbowChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(WRIST_RX_PIN), onWristChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(SHOULDER_RX_PIN), onShoulderChange, CHANGE);

  // Pre-load safe starting angles BEFORE attach() to prevent startup surge
  clawServo.setPeriodHertz(50);
  elbowServo.setPeriodHertz(50);
  wristServo.setPeriodHertz(50);
  shoulderServo.setPeriodHertz(50);

  clawServo.write(clawCurrent);
  elbowServo.write(elbowCurrent);
  wristServo.write(wristCurrent);
  shoulderServo.write(shoulderCurrent);

  clawServo.attach(CLAW_SERVO_PIN, 500, 2400);
  elbowServo.attach(ELBOW_SERVO_PIN, 500, 2400);
  wristServo.attach(WRIST_SERVO_PIN, 500, 2400);
  shoulderServo.attach(SHOULDER_SERVO_PIN, 500, 2400);

  Serial.println("4-Servo Arm Ready: Claw(13), Elbow(14), Wrist(18), Shoulder(19)");
}

void loop() {
  unsigned long now = millis();

  noInterrupts();
  unsigned long currentClawPwm     = clawPulse;
  unsigned long currentElbowPwm    = elbowPulse;
  unsigned long currentWristPwm    = wristPulse;
  unsigned long currentShoulderPwm = shoulderPulse;
  interrupts();

  // 1. Update Claw Target (0 <-> 90)
  if (currentClawPwm < 1300) {
    clawTarget = CLAW_POS_1;
  } else if (currentClawPwm > 1700) {
    clawTarget = CLAW_POS_2;
  }

  // 2. Smooth & Map Elbow Target (0 - 180)
  static int avgElbowPwm = 1500;
  avgElbowPwm = (avgElbowPwm * 2 + currentElbowPwm) / 3;
  int mappedElbow = map(constrain(avgElbowPwm, 1000, 2000), 1000, 2000, ELBOW_MIN, ELBOW_MAX);
  if (abs(mappedElbow - elbowTarget) >= ELBOW_DEADBAND) {
    elbowTarget = mappedElbow;
  }

  // 3. Smooth & Map Wrist Target (0 - 180)
  static int avgWristPwm = 1500;
  avgWristPwm = (avgWristPwm * 2 + currentWristPwm) / 3;
  int mappedWrist = map(constrain(avgWristPwm, 1000, 2000), 1000, 2000, WRIST_MIN, WRIST_MAX);
  if (abs(mappedWrist - wristTarget) >= WRIST_DEADBAND) {
    wristTarget = mappedWrist;
  }

  // 4. Update Shoulder Target (3-Position Switch: 0 / 45 / 90)
  if (currentShoulderPwm < 1300) {
    shoulderTarget = SHOULDER_POS_1; // 0 deg
  } else if (currentShoulderPwm <= 1700) {
    shoulderTarget = SHOULDER_POS_2; // 45 deg (middle)
  } else {
    shoulderTarget = SHOULDER_POS_3; // 90 deg
  }

  // 5. Move Claw
  if (now - lastClawMove >= CLAW_INTERVAL) {
    lastClawMove = now;
    if (clawCurrent < clawTarget) {
      clawCurrent = min(clawCurrent + CLAW_STEP, clawTarget);
      clawServo.write(clawCurrent);
    } else if (clawCurrent > clawTarget) {
      clawCurrent = max(clawCurrent - CLAW_STEP, clawTarget);
      clawServo.write(clawCurrent);
    }
  }

  // 6. Move Elbow
  if (now - lastElbowMove >= ELBOW_INTERVAL) {
    lastElbowMove = now;
    if (elbowCurrent < elbowTarget) {
      elbowCurrent = min(elbowCurrent + ELBOW_STEP, elbowTarget);
      elbowServo.write(elbowCurrent);
    } else if (elbowCurrent > elbowTarget) {
      elbowCurrent = max(elbowCurrent - ELBOW_STEP, elbowTarget);
      elbowServo.write(elbowCurrent);
    }
  }

  // 7. Move Wrist
  if (now - lastWristMove >= WRIST_INTERVAL) {
    lastWristMove = now;
    if (wristCurrent < wristTarget) {
      wristCurrent = min(wristCurrent + WRIST_STEP, wristTarget);
      wristServo.write(wristCurrent);
    } else if (wristCurrent > wristTarget) {
      wristCurrent = max(wristCurrent - WRIST_STEP, wristTarget);
      wristServo.write(wristCurrent);
    }
  }

  // 8. Move Shoulder
  if (now - lastShoulderMove >= SHOULDER_INTERVAL) {
    lastShoulderMove = now;
    if (shoulderCurrent < shoulderTarget) {
      shoulderCurrent = min(shoulderCurrent + SHOULDER_STEP, shoulderTarget);
      shoulderServo.write(shoulderCurrent);
    } else if (shoulderCurrent > shoulderTarget) {
      shoulderCurrent = max(shoulderCurrent - SHOULDER_STEP, shoulderTarget);
      shoulderServo.write(shoulderCurrent);
    }
  }
}
