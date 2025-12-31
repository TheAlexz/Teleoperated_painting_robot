/*
 * Mechatronic System Control Firmware
 * 
 * Description:
 * This firmware controls a multi-actuator robot via Bluetooth commands.
 * The system includes:
 * - 2 DC Motors (Differential Drive) controlled via H-Bridge.
 * - 1 Servo Motor for manipulator/mechanism actuation.
 * - 1 Stepper Motor (Bipolar) driven by A4988/DRV8825 driver (Step/Dir).
 * - 2 Stepper Motors (Unipolar) driven by ULN2003 (4-wire sequence).
 * 
 * Communication Protocol:
 * Commands are sent via Bluetooth (SoftwareSerial) as strings ending with '%'.
 * Parsed commands control PWM, direction, and specific actuator states.
 */

#include <SoftwareSerial.h>
#include <Servo.h>

// --- Actuator Objects ---
Servo myservo;
SoftwareSerial btreceiver(0, 1); // RX, TX

// --- Communication Variables ---
// String s = "Sizq0"; // Debug string
String s;
int length_PWMizq;
int length_PWMder;
String PWMizq_str;
String PWMder_str;

// --- Command State Variables ---
char sub_TranslUp;      // Command for Translation Mechanism (Stepper 1)
char sub_PrimerSlab;    // Command for Slab Mechanism 1 (Stepper 2)
char sub_SegundoSlab;   // Command for Slab Mechanism 2 (Stepper 3)
char sub_Servo = '0';   // Command for Servo Motor

// --- Servo Variables ---
int val = 80;           // Initial servo position
int Prueba = 1;

// --- Stepper Motor Variables ---
int Transl;

// A4988/DRV8825 Driver Pins (Bipolar Stepper)
int dirPin = 2;
int stepPin = 3;

// Loop counters for stepper sequences
int i = 0;
int j = 0;

#define stepsPerRevolution 200

// --- Unipolar Stepper 1 Pins (PrimerSlab) ---
#define IN11 A0
#define IN12 A1
#define IN13 A2
#define IN14 A3

// --- Unipolar Stepper 2 Pins (SegundoSlab) ---
#define IN21 A4
#define IN22 A5
#define IN23 12
#define IN24 13

// --- Stepper Sequence Arrays (Half-step / Wave drive) ---
// Sequence for PrimerSlab
int paso[4][4] = {
  {255, 255, 0, 0},
  {0, 255, 255, 0},
  {0, 0, 255, 255},
  {255, 0, 0, 255},
};

// Sequence for SegundoSlab
int paso2[4][4] = {
  {255, 255, 0, 0},
  {0, 255, 1, 0},
  {0, 0, 1, 1},
  {255, 0, 0, 1},
};

// --- DC Motor Control Variables ---
int PWMizq = 0;   // PWM value for Left Motor
int PWMder = 0;   // PWM value for Right Motor
int sent_izq = 0; // Direction for Left Motor (0: Forward, 1: Reverse)
int sent_der = 0; // Direction for Right Motor (0: Forward, 1: Reverse)

// --- H-Bridge Pins ---
// Motor A (Right)
int PWMA = 9;
int AI2 = 10;
int AI1 = 8;

// Motor B (Left)
int BI1 = 7;
int BI2 = 6;
int PWMB = 5;

void setup()
{
  // --- Sensor Configuration (Commented Out) ---
  // qtr.setTypeAnalog();
  // qtr.setSensorPins((const uint8_t[]){A7, A6, A5, A4, A3, A2, A1, A0}, SensorCount);
  // qtr.setEmitterPin(12);

  // --- Communication Initialization ---
  btreceiver.begin(9600);
  Serial.begin(9600);

  // --- Actuator Initialization ---
  myservo.attach(11);

  // --- Pin Configuration ---
  // DC Motors
  pinMode(PWMA, OUTPUT);
  pinMode(AI2, OUTPUT);
  pinMode(AI1, OUTPUT);
  pinMode(BI1, OUTPUT);
  pinMode(BI2, OUTPUT);
  pinMode(PWMB, OUTPUT);

  // Stepper Driver (A4988)
  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);

  // Unipolar Stepper 1
  pinMode(IN11, OUTPUT);
  pinMode(IN12, OUTPUT);
  pinMode(IN13, OUTPUT);
  pinMode(IN14, OUTPUT);

  // Unipolar Stepper 2
  pinMode(IN21, OUTPUT);
  pinMode(IN22, OUTPUT);
  pinMode(IN23, OUTPUT);
  pinMode(IN24, OUTPUT);

  // pinMode(arrancador, INPUT);
  // delay(500);
}

void loop()
{
  // --- Bluetooth Command Reception ---
  if (btreceiver.available()) {
    s = btreceiver.readStringUntil('%');
    Serial.println(s);
  }

  // --- Command Parsing ---
  // Parse Left Motor PWM
  if (s[0] == 'P' and s[1] == 'W' and s[2] == 'M' and s[3] == 'i') {
    PWMizq_str = s;
    length_PWMizq = PWMizq_str.length();
    String sub_PWMizq = PWMizq_str.substring(6, length_PWMizq);
    PWMizq = sub_PWMizq.toInt();
  }
  // Parse Right Motor PWM
  else if (s[0] == 'P' and s[1] == 'W' and s[2] == 'M' and s[3] == 'd') {
    PWMder_str = s;
    length_PWMder = PWMder_str.length();
    String sub_PWMder = PWMder_str.substring(6, length_PWMder);
    PWMder = sub_PWMder.toInt();
  }
  // Parse Left Motor Direction
  else if (s[0] == 'S' and s[1] == 'i' and s[2] == 'z' and s[3] == 'q') {
    String sent_izq_str = s.substring(4, 5);
    sent_izq = sent_izq_str.toInt();
  }
  // Parse Right Motor Direction
  else if (s[0] == 'S' and s[1] == 'd' and s[2] == 'e' and s[3] == 'r') {
    String sent_der_str = s.substring(4, 5);
    sent_der = sent_der_str.toInt();
  }
  // Parse Translation Mechanism Command
  else if (s[1] == 'r' and s[3] == 'T' and s[4] == 'r' and s[5] == 'a' and s[6] == 's') {
    sub_TranslUp = s[8];
  }
  // Parse PrimerSlab Command
  else if (s[3] == 'P' and s[4] == 'r') {
    sub_PrimerSlab = s[7];
  }
  // Parse SegundoSlab Command
  else if (s[3] == 'S' and s[4] == 'g' and s[5] == 'E' and s[6] == 's') {
    sub_SegundoSlab = s[7];
  }
  // Parse Servo Command
  else if (s[0] == 'S' and s[1] == 'e' and s[2] == 'r' and s[3] == 'v' and s[4] == 'o' and s[5] == 'm' and s[6] == 'o' and s[7] == 't' and (s[8] >= '0' and s[8] <= '1')) {
    sub_Servo = s[8];
  }

  // --- DC Motor Control Logic ---
  // Motor A (Right) Logic
  // Note: Logic inversion depends on wiring.
  // For A: A1 LOW, A2 HIGH is one direction.
  // For B: B1 LOW, B2 HIGH is one direction.

  // Left Motor Direction Control
  if (sent_izq == 0) { // Normal Direction
    // digitalWrite(PWMB, LOW);
    digitalWrite(AI1, HIGH);
    digitalWrite(AI2, LOW);
    // digitalWrite(LED_BUILTIN, HIGH); // Debug LED
  } else { // Reverse Direction
    // digitalWrite(PWMB, HIGH);
    digitalWrite(AI1, LOW);
    digitalWrite(AI2, HIGH);
    // digitalWrite(LED_BUILTIN, HIGH); // Debug LED
  }

  // Right Motor Direction Control
  if (sent_der == 0) { // Normal Direction
    digitalWrite(BI1, HIGH);
    digitalWrite(BI2, LOW);
  } else { // Reverse Direction
    digitalWrite(BI1, LOW);
    digitalWrite(BI2, HIGH);
  }
  // delay(50);

  // --- Translation Mechanism Control (Stepper Driver) ---
  if (sub_TranslUp == '1') { // Move Up/Forward
    digitalWrite(dirPin, LOW);
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(1000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(1000);
  } else if (sub_TranslUp == '2') { // Move Down/Backward
    digitalWrite(dirPin, HIGH);
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(1000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(1000);
  } else if (sub_TranslUp == '0') { // Stop
    digitalWrite(dirPin, LOW);
    digitalWrite(stepPin, LOW);
  }

  // --- PrimerSlab Mechanism Control (Unipolar Stepper 1) ---
  if (sub_PrimerSlab == '0') { // Forward Sequence
    for (i = 0; i < 4; i++) {
      analogWrite(IN11, paso[i][0]);
      analogWrite(IN12, paso[i][1]);
      analogWrite(IN13, paso[i][2]);
      analogWrite(IN14, paso[i][3]);
      delay(2);
    }
  } else if (sub_PrimerSlab == '2') { // Reverse Sequence
    for (i; i > -1; i--) {
      analogWrite(IN11, paso[i][0]);
      analogWrite(IN12, paso[i][1]);
      analogWrite(IN13, paso[i][2]);
      analogWrite(IN14, paso[i][3]);
      delay(2);
    }
    i = 3; // Reset index for next reverse loop
  } else if (sub_PrimerSlab == '1') { // Stop / Hold
    analogWrite(IN11, LOW);
    analogWrite(IN12, LOW);
    analogWrite(IN13, LOW);
    analogWrite(IN14, LOW);
    delay(2);
  }

  // --- SegundoSlab Mechanism Control (Unipolar Stepper 2) ---
  if (sub_SegundoSlab == '0') { // Forward Sequence
    for (j = 0; j < 4; j++) {
      analogWrite(IN21, paso2[j][0]);
      analogWrite(IN22, paso2[j][1]);
      digitalWrite(IN23, paso2[j][2]);
      digitalWrite(IN24, paso2[j][3]);
      delay(2);
    }
  } else if (sub_SegundoSlab == '2') { // Reverse Sequence
    for (j; j > -1; j--) {
      analogWrite(IN21, paso2[j][0]);
      analogWrite(IN22, paso2[j][1]);
      digitalWrite(IN23, paso2[j][2]);
      digitalWrite(IN24, paso2[j][3]);
      delay(2);
    }
    j = 3; // Reset index for next reverse loop
  } else if (sub_SegundoSlab == '1') { // Stop / Hold
    analogWrite(IN21, LOW);
    analogWrite(IN22, LOW);
    digitalWrite(IN23, LOW);
    digitalWrite(IN24, LOW);
    delay(2);
  }

  // --- Servo Motor Control ---
  if (sub_Servo == '1') {
    val = 120;
    myservo.write(val);
    // delay(1000);

    // if(Prueba == 1){
    //     digitalWrite(LED_BUILTIN, HIGH);
    //     val = map(val, 0, 1023, 0, 180);
    //     myservo.write(val);
    //     delay(1000);
    // }
    // Prueba = 0;
  } else if (sub_Servo == '0') {
    val = 80;
    myservo.write(val);
    // delay(1000);
    // if(Prueba == 0){
    //     
    //     myservo.write(0);
    //     delay(1000);
    // }
    // Prueba = 1;
  }
  
  // Update Actuators
  myservo.write(val);
  analogWrite(PWMA, PWMder);
  analogWrite(PWMB, PWMizq);
}
