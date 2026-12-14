/*
 * Upper Module
 * - Ball suction fan
 * - Lead screw lift (stepper motor)
 * - Dual flywheel shooter
 * - Winch (TT motor)
 */

#include <SoftwareSerial.h>

// ============================================================
// Stepper Motor Pins
// ============================================================

#define stepPin 10
#define dirPin 4

// ============================================================
// Fan Pins
// ============================================================

#define pwmPin 9
#define rpmPin 2

// ============================================================
// Shooter Pins (L298N #1)
// ============================================================

#define IN1 13
#define IN2 12
#define IN3 8
#define IN4 7

#define ENA 6
#define ENB 3

// ============================================================
// Upper TT Motor Pins (L298N #2)
// ============================================================

#define IN5 A2
#define IN6 A3
#define IN7 A4
#define IN8 A5

#define ENA2 11
#define ENB2 5

// Bluetooth Communication (RX, TX)
SoftwareSerial BT(A0, A1);


// ============================================================
// Function Prototypes
// ============================================================

void startFlywheel();
void stopFlywheel();


// ============================================================
// Stepper Motor Control
// ============================================================

int delayTime = 1200;

bool isRunning = false;
bool direction = true;


// ============================================================
// Fan Control
// ============================================================

volatile int pulseCount = 0;
unsigned long lastTime = 0;

int duty = 320;
int step = 5;

bool breathingUp = true;
bool fanEnable = false;


// ============================================================
// Shooter Control
// ============================================================

int speedA = 90;
int speedB = 90;

bool shooterState = false;


// ============================================================
// Upper TT Motor Control
// ============================================================

int speedA2 = 70;
int speedB2 = 30;

// bool shooterState2 = false;
// bool ttA_state = false;

int ttA_dir = 0;
bool ttB_state = false;


// ============================================================
// RPM Interrupt
// ============================================================

void countPulse() {
    pulseCount++;
}


// ============================================================
// Setup
// ============================================================

void setup() {

    Serial.begin(9600);

    // Stepper Motor
    pinMode(stepPin, OUTPUT);
    pinMode(dirPin, OUTPUT);


    // Fan
    pinMode(pwmPin, OUTPUT);
    pinMode(rpmPin, INPUT_PULLUP);

    attachInterrupt(
        digitalPinToInterrupt(rpmPin),
        countPulse,
        FALLING
    );


    // Bluetooth
    BT.begin(9600);


    // Shooter #1
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    pinMode(ENA, OUTPUT);
    pinMode(ENB, OUTPUT);

    stopFlywheel();


    // Upper TT Motors #2
    pinMode(IN5, OUTPUT);
    pinMode(IN6, OUTPUT);
    pinMode(IN7, OUTPUT);
    pinMode(IN8, OUTPUT);

    pinMode(ENA2, OUTPUT);
    pinMode(ENB2, OUTPUT);

    // stopTTmotor2();


    // 25 kHz PWM Configuration (Timer1)
    TCCR1A = 0;
    TCCR1B = 0;

    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);

    ICR1 = 640;
}


// ============================================================
// Main Loop
// ============================================================

void loop() {

    // --------------------------------------------------------
    // Bluetooth Control
    // --------------------------------------------------------

    if (BT.available()) {

        char cmd = BT.read();


        // Stepper Motor Control
        if (cmd == 'F') {

            direction = true;
            isRunning = true;
        }

        else if (cmd == 'B') {

            direction = false;
            isRunning = true;
        }

        else if (cmd == 'S') {

            isRunning = false;
        }


        // Fan Control
        else if (cmd == 'A') {

            fanEnable = true;
        }

        else if (cmd == 'P') {

            fanEnable = false;
            OCR1A = 0;

            shooterState = false;
            stopFlywheel();

            Serial.println("Shooter OFF");
        }


        // Shooter #1 ON/OFF
        else if (cmd == 'T') {

            shooterState = true;
            startFlywheel();

            Serial.println("Shooter ON");
        }


        // Upper TT Motor A Control
        // L: Clockwise / R: Counterclockwise

        else if (cmd == 'L') {

            ttA_dir = 1;

            digitalWrite(IN5, HIGH);
            digitalWrite(IN6, LOW);

            analogWrite(ENA2, speedA2);

            Serial.println("TT_A CW");
        }

        else if (cmd == 'R') {

            ttA_dir = -1;

            digitalWrite(IN5, LOW);
            digitalWrite(IN6, HIGH);

            analogWrite(ENA2, speedA2);

            Serial.println("TT_A CCW");
        }


        // Upper TT Motor B Control

        else if (cmd == 'C') {

            ttB_state = true;

            digitalWrite(IN7, HIGH);
            digitalWrite(IN8, LOW);

            analogWrite(ENB2, speedB2);

            Serial.println("TT_B ON");
        }


        // Stop Both Upper TT Motors

        else if (cmd == 'X') {

            ttA_dir = 0;
            ttB_state = false;

            digitalWrite(IN5, LOW);
            digitalWrite(IN6, LOW);
            digitalWrite(IN7, LOW);
            digitalWrite(IN8, LOW);

            analogWrite(ENA2, 0);
            analogWrite(ENB2, 0);

            Serial.println("TT_A and TT_B OFF");
        }
    }


    // --------------------------------------------------------
    // Stepper Motor Control
    // --------------------------------------------------------

    if (isRunning) {

        digitalWrite(dirPin, direction ? HIGH : LOW);

        digitalWrite(stepPin, HIGH);
        delayMicroseconds(delayTime);

        digitalWrite(stepPin, LOW);
        delayMicroseconds(delayTime);
    }


    // --------------------------------------------------------
    // Fan Breathing Control
    // --------------------------------------------------------

    if (fanEnable) {

        if (breathingUp) {

            duty += step;

            if (duty >= 576) {
                breathingUp = false;
            }

        } else {

            duty -= step;

            if (duty <= 64) {
                breathingUp = true;
            }
        }

        OCR1A = duty;
    }


    // --------------------------------------------------------
    // RPM Calculation and System Status
    // --------------------------------------------------------

    if (millis() - lastTime >= 1000) {

        noInterrupts();

        int count = pulseCount;
        pulseCount = 0;

        interrupts();

        int rpm = (count / 2) * 60;


        // Stepper Status
        Serial.print("Stepper: ");
        Serial.print(isRunning ? "RUN" : "STOP");


        // Fan PWM Status
        Serial.print(" | Fan PWM: ");
        Serial.print(map(duty, 0, 640, 0, 100));
        Serial.print("%");


        // Fan RPM Status
        Serial.print(" | Fan RPM: ");
        Serial.print(rpm);


        // Shooter Status
        Serial.print(" | Shooter1: ");
        Serial.print(shooterState ? "ON" : "OFF");


        // TT Motor A Status
        Serial.print(" | TT_A: ");

        if (ttA_dir == 1) {

            Serial.print("CW");

        } else if (ttA_dir == -1) {

            Serial.print("CCW");

        } else {

            Serial.print("STOP");
        }


        // TT Motor B Status
        Serial.print(" | TT_B: ");
        Serial.print(ttB_state ? "ON" : "OFF");


        lastTime = millis();
    }
}


// ============================================================
// Shooter #1 Functions
// ============================================================

void startFlywheel() {

    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);

    analogWrite(ENA, speedA);
    analogWrite(ENB, speedB);
}


void stopFlywheel() {

    analogWrite(ENA, 0);
    analogWrite(ENB, 0);
}


// ============================================================
// Upper TT Motors #2 Functions
// ============================================================

// void startTTmotor2() {

//     digitalWrite(IN5, HIGH);
//     digitalWrite(IN6, LOW);

//     digitalWrite(IN7, HIGH);
//     digitalWrite(IN8, LOW);

//     analogWrite(ENA2, speedA2);
//     analogWrite(ENB2, speedB2);
// }


// void stopTTmotor2() {

//     digitalWrite(IN5, LOW);
//     digitalWrite(IN6, LOW);

//     digitalWrite(IN7, LOW);
//     digitalWrite(IN8, LOW);

//     analogWrite(ENA2, 0);
//     analogWrite(ENB2, 0);
// }

