// Drive System

#include <SoftwareSerial.h>
#include <Wire.h>

// ============================================================
// Bluetooth Pins
// ============================================================

#define BT_RX A8  // Bluetooth TX
#define BT_TX A9  // Bluetooth RX


// ============================================================
// Motor 1 Pins
// ============================================================

#define EN1_C1 4
#define EN1_C2 5
#define EN1_ENA 6
#define EN1_IN1 7
#define EN1_IN2 8


// ============================================================
// Motor 2 Pins
// ============================================================

#define EN2_C1 12
#define EN2_C2 13
#define EN2_ENB 11
#define EN2_IN3 9
#define EN2_IN4 10


// ============================================================
// TT Motor Pins
// ============================================================

#define TT_IN1 17
#define TT_IN2 16
#define TT_IN3 15
#define TT_IN4 14


// ============================================================
// Variables
// ============================================================

int pos = 0;
char motorstatus = '0';

SoftwareSerial BT(BT_RX, BT_TX);


// ============================================================
// Setup
// ============================================================

void setup() {

    Serial.begin(9600);
    BT.begin(9600);

    // TT Motors
    pinMode(TT_IN1, OUTPUT);
    pinMode(TT_IN2, OUTPUT);
    pinMode(TT_IN3, OUTPUT);
    pinMode(TT_IN4, OUTPUT);


    // Motor 1
    pinMode(EN1_C1, INPUT);
    pinMode(EN1_C2, INPUT);
    pinMode(EN1_ENA, OUTPUT);
    pinMode(EN1_IN1, OUTPUT);
    pinMode(EN1_IN2, OUTPUT);


    // Motor 2
    pinMode(EN2_C1, INPUT);
    pinMode(EN2_C2, INPUT);
    pinMode(EN2_ENB, OUTPUT);
    pinMode(EN2_IN3, OUTPUT);
    pinMode(EN2_IN4, OUTPUT);


    // Encoder Interrupts
    attachInterrupt(
        digitalPinToInterrupt(EN1_C1),
        readEncoder,
        RISING
    );

    attachInterrupt(
        digitalPinToInterrupt(EN2_C1),
        readEncoder,
        RISING
    );

    Serial.println("Start");
}


// ============================================================
// Main Loop
// ============================================================

void loop() {

    // Bluetooth Command Reception
    if (BT.available()) {

        motorstatus = BT.read();
        Serial.println(motorstatus);
    }


    // Motor Control
    switch (motorstatus) {

        // Forward
        case 'F':

            setMotor(1, 180, EN1_ENA, EN1_IN1, EN1_IN2);
            setMotor(1, 180, EN2_ENB, EN2_IN3, EN2_IN4);

            digitalWrite(TT_IN1, HIGH);
            digitalWrite(TT_IN2, LOW);
            digitalWrite(TT_IN3, HIGH);
            digitalWrite(TT_IN4, LOW);

            Serial.println(motorstatus);
            break;


        // Backward
        case 'B':

            setMotor(-1, 180, EN1_ENA, EN1_IN1, EN1_IN2);
            setMotor(-1, 180, EN2_ENB, EN2_IN3, EN2_IN4);

            digitalWrite(TT_IN1, LOW);
            digitalWrite(TT_IN2, HIGH);
            digitalWrite(TT_IN3, LOW);
            digitalWrite(TT_IN4, HIGH);

            Serial.println(motorstatus);
            break;


        // Turn Right
        case 'R':

            setMotor(1, 180, EN1_ENA, EN1_IN1, EN1_IN2);
            setMotor(-1, 180, EN2_ENB, EN2_IN3, EN2_IN4);

            digitalWrite(TT_IN1, LOW);
            digitalWrite(TT_IN2, HIGH);
            digitalWrite(TT_IN3, HIGH);
            digitalWrite(TT_IN4, LOW);

            Serial.println(motorstatus);
            break;


        // Turn Left
        case 'L':

            setMotor(-1, 180, EN1_ENA, EN1_IN1, EN1_IN2);
            setMotor(1, 180, EN2_ENB, EN2_IN3, EN2_IN4);

            digitalWrite(TT_IN1, HIGH);
            digitalWrite(TT_IN2, LOW);
            digitalWrite(TT_IN3, LOW);
            digitalWrite(TT_IN4, HIGH);

            Serial.println(motorstatus);
            break;


        // Stop
        case '0':

            setMotor(-1, 0, EN1_ENA, EN1_IN1, EN1_IN2);
            setMotor(-1, 0, EN2_ENB, EN2_IN3, EN2_IN4);

            digitalWrite(TT_IN1, LOW);
            digitalWrite(TT_IN2, LOW);
            digitalWrite(TT_IN3, LOW);
            digitalWrite(TT_IN4, LOW);

            Serial.println(motorstatus);
            break;
            break;
    }
}


// ============================================================
// Motor Control Function
// ============================================================

void setMotor(int dir, int pwmVal, int pwm, int in1, int in2) {

    analogWrite(pwm, pwmVal);

    if (dir == 1) {

        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);

    } else if (dir == -1) {

        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);

    } else {

        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
    }
}


// ============================================================
// Encoder Reading Function
// ============================================================

void readEncoder() {

    int b = digitalRead(EN1_C2);

    if (b > 0) {

        pos++;

    } else {

        pos--;
    }
}
