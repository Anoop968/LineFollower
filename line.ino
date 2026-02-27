#include <SoftwareSerial.h>

// --- BLUETOOTH CONFIG ---
// Connect BT TX to Nano D12, BT RX to Nano D13
SoftwareSerial BTSerial(12, 13); 

// --- PIN CONFIGURATION ---
const int sensorPins[] = {2, 3, 4, A0, A1, A2, A3, A4}; 
const int motorL_PWM = 10;
const int motorL_DIR = 11;
const int motorR_PWM = 5;
const int motorR_DIR = 6;

// --- PID CONSTANTS (Now adjustable via Bluetooth) ---
float Kp = 0.15;  
float Kd = 1.5;   
float Ki = 0.00;  

// --- CONTROL VARIABLES ---
int baseSpeed = 150;     
int lastError = 0;
float integral = 0;
int lastPosition = 3500;

void setup() {
  Serial.begin(115200);
  BTSerial.begin(9600); // Most HC-05/06 use 9600 by default
  
  for (int i = 0; i < 8; i++) {
    pinMode(sensorPins[i], INPUT);
  }

  pinMode(motorL_PWM, OUTPUT);
  pinMode(motorL_DIR, OUTPUT);
  pinMode(motorR_PWM, OUTPUT);
  pinMode(motorR_DIR, OUTPUT);

  BTSerial.println("Bluetooth Tuning Ready!");
  BTSerial.println("Commands: p0.2, d1.5, s180");
  delay(2000);
}

void loop() {
  // Check for incoming Bluetooth commands
  updatePIDConstants();

  int position = getPosition();
  
  if (position == -1) {
    if (lastPosition < 3500) driveMotors(-100, 100); 
    else driveMotors(100, -100);                    
    return;
  }

  int error = 3500 - position;
  
  float P = error;
  integral += error;
  float D = error - lastError;
  
  int motorSpeed = (Kp * P) + (Ki * integral) + (Kd * D);
  lastError = error;
  lastPosition = position;

  driveMotors(baseSpeed + motorSpeed, baseSpeed - motorSpeed);
}

// New function to handle Bluetooth commands
void updatePIDConstants() {
  if (BTSerial.available()) {
    char key = BTSerial.read();       // Read first letter (p, i, d, or s)
    float value = BTSerial.parseFloat(); // Read the number after the letter

    switch (key) {
      case 'p': Kp = value; break;
      case 'i': Ki = value; break;
      case 'd': Kd = value; break;
      case 's': baseSpeed = (int)value; break;
    }

    // Send confirmation back to your phone
    BTSerial.print("SET -> P:"); BTSerial.print(Kp);
    BTSerial.print(" D:"); BTSerial.print(Kd);
    BTSerial.print(" Speed:"); BTSerial.println(baseSpeed);
  }
}

int getPosition() {
  long weightedSum = 0;
  int activeSensors = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(sensorPins[i]) == 1) { // Change to 0 if your sensor is inverted
      weightedSum += (long)i * 1000;
      activeSensors++;
    }
  }
  if (activeSensors == 0) return -1; 
  return weightedSum / activeSensors;
}

void driveMotors(int left, int right) {
  left = constrain(left, -255, 255);
  right = constrain(right, -255, 255);

  if (left >= 0) {
    analogWrite(motorL_PWM, left);
    digitalWrite(motorL_DIR, LOW);
  } else {
    analogWrite(motorL_PWM, 255 + left);
    digitalWrite(motorL_DIR, HIGH);
  }

  if (right >= 0) {
    analogWrite(motorR_PWM, right);
    digitalWrite(motorR_DIR, LOW);
  } else {
    analogWrite(motorR_PWM, 255 + right);
    digitalWrite(motorR_DIR, HIGH);
  }
}
