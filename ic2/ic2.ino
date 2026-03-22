#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pines del motor
const int dirPin = 3;
const int stepPin = 2;

// Pines botones
const int botonSubir = 8;
const int botonBajar = 9;

// Pines sensores y actuadores
const int termistorPin = A0;
const int potPin = A1;
const int hotendPin = 1; // D1
const int fanPin = 7;    // D7

// Variables motor
int delayTime = 500; // Microsegundos entre flanco alto y bajo (velocidad)
const int delayMin = 100;
const int delayMax = 2000;

unsigned long lastStepTime = 0;
bool stepState = false;

// Variables temperatura
float tempActual = 0;
float tempObjetivo = 0;
int pwmHotend = 0;

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Motor NEMA");

  Serial.begin(9600);

  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  digitalWrite(dirPin, HIGH); // Sentido de giro

  pinMode(botonSubir, INPUT_PULLUP);
  pinMode(botonBajar, INPUT_PULLUP);

  pinMode(hotendPin, OUTPUT);
  pinMode(fanPin, OUTPUT);
}

void loop() {
  // --- Botones para ajustar velocidad ---
  if (digitalRead(botonSubir) == LOW) {
    delayTime -= 100;
    if (delayTime < delayMin) delayTime = delayMin;
  }
  if (digitalRead(botonBajar) == LOW) {
    delayTime += 100;
    if (delayTime > delayMax) delayTime = delayMax;
  }

  // --- Motor paso a paso con temporizador ---
  unsigned long currentMicros = micros();
  if (currentMicros - lastStepTime >= delayTime) {
    lastStepTime = currentMicros;
    stepState = !stepState;
    digitalWrite(stepPin, stepState);
  }

  int velocidad = 1000000 / (2 * delayTime); // pasos por segundo

  // --- Leer temperatura desde termistor ---
  int raw = analogRead(termistorPin);
  float voltage = raw * 5.0 / 1023.0;
  tempActual = map(raw, 1023, 0, 20, 250); // Invertido: más resistencia = menos temp

  // --- Leer temperatura objetivo desde potenciómetro ---
  int potValue = analogRead(potPin);
  tempObjetivo = map(potValue, 0, 1023, 30, 250);

  // --- Control proporcional simple del hotend ---
  int error = tempObjetivo - tempActual;
  pwmHotend = constrain(error * 5, 0, 255); // Ganancia ajustable
  analogWrite(hotendPin, pwmHotend);

  // --- Control ventilador ---
  if (tempActual > 50) {
    digitalWrite(fanPin, HIGH);
  } else {
    digitalWrite(fanPin, LOW);
  }

  // --- LCD ---
  lcd.setCursor(0, 1);
  lcd.print("V:");
  lcd.print(velocidad);
  lcd.print(" T:");
  lcd.print((int)tempActual);
  lcd.print("C ");

  // --- Serial monitor ---
  Serial.print("Vel: ");
  Serial.print(velocidad);
  Serial.print(" paso/s - T real: ");
  Serial.print(tempActual);
  Serial.print(" C | Obj: ");
  Serial.print(tempObjetivo);
  Serial.print(" C | PWM: ");
  Serial.println(pwmHotend);
}
