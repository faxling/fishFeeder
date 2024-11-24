#include "Stepper.h"
#include <Arduino.h>


Stepper s = Stepper(2048, 8, 10, 9, 11);

enum STATE { AUTOINIT,
             MANSETT_INIT,
             MANSETT_INTERVALL,
             MANSETT_INTERVALL_DO,
             MANSETT_OFFSET,
             MANSETT_OFFSET_DO,
             FEEDING };

volatile STATE eSTATE = AUTOINIT;
volatile unsigned long nIntervalDays = 1;
volatile unsigned long nOffsetHours = 0;
volatile unsigned long nSecCounter = 0;
volatile unsigned int nLastValCount = 0;
volatile int nFlashGreen = 0;
volatile int nFlashBlue = 0;
volatile int nFlashRed = 0;
volatile int nFlashGreenCountx2 = 0;
volatile int nFlashBlueCountx2 = 0;
const unsigned int FLASH_TIME_MS = 500;
const unsigned int FAST_FLASH_TIME_MS = 200;
unsigned long nSecADay;
int doStep = 0;
void whiteButton() {

  int nLRD = digitalRead(2);
  if ((nLRD == LOW) && (nLastValCount > 25)) {
    nLastValCount = 0;
    switch (eSTATE) {
      case AUTOINIT:
        digitalWrite(6, LOW);
      case FEEDING:
      case MANSETT_INIT:
        nIntervalDays = 1;
        nOffsetHours = 0;
        nSecCounter = 0;
        nFlashGreen = 1;
        eSTATE = MANSETT_INTERVALL;
        Serial.print("INIT 1 0");
        break;
      case MANSETT_INTERVALL:
        nSecCounter = 0;
        ++nIntervalDays;
        Serial.print("Interval ");
        Serial.println(nIntervalDays);
        nFlashGreen = 1;
        break;
      case MANSETT_OFFSET:
        nSecCounter = 0;
        ++nOffsetHours;
        Serial.print("Offset ");
        Serial.println(nOffsetHours);
        nFlashBlue = 1;
        break;
    };
  }
}

void yellowButton() {
  if (eSTATE != FEEDING)
    return;

  if (digitalRead(3) == HIGH) {
    doStep = 0;
    digitalWrite(7, LOW);
  } else
    doStep = 1;
}

/*
ISR(TIMER1_OVF_vect) {
  TCNT1 = 3036;  // Timer Preloading
  ++nSecCounter;
}
*/

// 1 sec 3 036
void setup() {
  // The prescaler is a 3-bit value stored in the three least significant bits of the Timer/Counter register
  Serial.begin(9600);
  // 5 is drift for the device
  nSecADay = (unsigned long)24 * (unsigned long)(3600 + 5);

  pinMode(3, INPUT_PULLUP);  // tryckknapp framkörning till 'Startläge'
  pinMode(2, INPUT_PULLUP);  // Nollställa timer
  // "if digitalRead(4) == LOW" {någon har jordat pinne 4}
  //  pinMode(8, INPUT_PULLUP);  // Nollställa timer
  pinMode(5, OUTPUT);  // Grön diod
  pinMode(6, OUTPUT);  // Blå diod
  pinMode(7, OUTPUT);  // Röd diod (

  attachInterrupt(digitalPinToInterrupt(2), whiteButton, CHANGE);
  attachInterrupt(digitalPinToInterrupt(3), yellowButton, CHANGE);

  //  attachInterrupt(digitalPinToInterrupt(3), runStep0, HIGH);
  TCCR1A = 0;           // Init Timer1
  TCCR1B = 0;           // Init Timer1
  TCCR1B |= B00000100;  // Prescalar = 256
  TCNT1 = 3036;         // Timer Preloading
  TIMSK1 |= B00000001;  // Enable Timer Overflow Interrupt

  s.setSpeed(2);
  digitalWrite(6, HIGH);
}



void loop() {
  // put your main code here, to run repeatedly:

  if (doStep == 1) {
    digitalWrite(7, HIGH);
    s.step(1);
    return;
  }

  if (nFlashGreen) {
    nFlashGreen = 0;
    digitalWrite(5, HIGH);
    delay(FAST_FLASH_TIME_MS);
    digitalWrite(5, LOW);
    return;
  }

  if (nFlashBlue) {
    nFlashBlue = 0;
    digitalWrite(6, HIGH);
    delay(FAST_FLASH_TIME_MS);
    digitalWrite(6, LOW);
    return;
  }

  if (nFlashRed) {
    nFlashRed = 0;
    delay(FLASH_TIME_MS);
    digitalWrite(7, HIGH);
    delay(FAST_FLASH_TIME_MS);
    digitalWrite(7, LOW);
    return;
  }

  if (nFlashGreenCountx2 > 0) {
    --nFlashGreenCountx2;
    delay(FLASH_TIME_MS);
    digitalWrite(5, nFlashGreenCountx2 % 2);
    return;
  }

  if (nFlashBlueCountx2 > 0) {
    --nFlashBlueCountx2;
    delay(FLASH_TIME_MS);
    digitalWrite(6, nFlashBlueCountx2 % 2);
    return;
  }

  switch (eSTATE) {

    case AUTOINIT:
      if (nSecCounter > 5) {
        digitalWrite(6, LOW);
        eSTATE = FEEDING;
        nFlashRed = 1;
        nSecCounter = 0;
        Serial.println("Default FEED offset 0 intervall 1 day");
      }
      break;

    case FEEDING:

      if (nSecCounter >= (nSecADay * nIntervalDays)) {
        nSecCounter = 0;
        digitalWrite(7, HIGH);
        Serial.println("Feed");
        s.step(256);
        digitalWrite(7, LOW);
      }

      break;
    case MANSETT_INTERVALL:
      if (nSecCounter > 3) {
        nFlashGreenCountx2 = nIntervalDays * 2;
        eSTATE = MANSETT_INTERVALL_DO;
        Serial.print("Set Interval ");
        Serial.println(nIntervalDays);
      }

      break;
    case MANSETT_INTERVALL_DO:
      nSecCounter = 0;
      eSTATE = MANSETT_OFFSET;
      break;

    case MANSETT_OFFSET:
      if (nSecCounter > 3) {
        nFlashBlueCountx2 = nOffsetHours * 2;
        eSTATE = MANSETT_OFFSET_DO;
      }
      break;

    case MANSETT_OFFSET_DO:
      Serial.print("Set Offset ");
      Serial.println(nOffsetHours);
      if (nOffsetHours > 0) {
        nSecCounter = (24 * nIntervalDays - nOffsetHours) * 3600;

        if (nSecCounter <= 0)
          nSecCounter = nSecADay * nIntervalDays;
      }
      eSTATE = FEEDING;
      nFlashRed = 1;
      break;
  }

  delay(10);

  ++nLastValCount;
}
