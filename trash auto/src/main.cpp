#include <Arduino.h>
#include <motordriver.h>
#define DEBUG true
uint8_t thresh = 6;
#define NSAMPLES 30
HBridgePinSet pinset;
HBridgeMotor motor;  
const int isensePin = A0;
const int openPin = 1;
const int closePin = 0;
const int greenLED = 8;
const int redLED = 7;
void calibrateLid();
void runLid(bool open, bool debug = false);

bool openFlag = false;
bool closeFlag = false;

void openLid(){
  if(!openFlag) openFlag = true;
}
void closeLid(){
  if(!closeFlag) closeFlag = true;
}

void setup() {
  pinset.q1pin = 6;
  pinset.q2pin = 9;
  pinset.q3pin = 5;
  pinset.q4pin = 10;
 
  motor = HBridgeMotor(pinset);
  motor.begin();
  pinMode(LED_BUILTIN_TX,INPUT);
  pinMode(LED_BUILTIN_RX,INPUT);
  pinMode(openPin, INPUT_PULLUP);
  pinMode(closePin,INPUT);
  pinMode(redLED, OUTPUT);
  pinMode(greenLED,OUTPUT);
  attachInterrupt(digitalPinToInterrupt(openPin),openLid,FALLING);
  attachInterrupt(digitalPinToInterrupt(closePin),closeLid,FALLING);

  //set up reference voltage to be 2.5V
  analogReference(INTERNAL);
  //calibrate the can if needed
  // calibrateLid();

}
bool statusLEDSTate = true;
void loop() {
  if(openFlag){
    noInterrupts();
    openFlag = false;
    runLid(true);
    interrupts();

    unsigned long starttime = millis();
    unsigned long currenttime = starttime;
    unsigned long lightstart = currenttime;
    unsigned long lightinterval = 500;
    unsigned long interval = 5000;

    while (currenttime-starttime<interval){
      if(openFlag){
        interval+=5000;
        digitalWrite(greenLED, true);
        lightstart = millis();
        openFlag = false;
      }      
      if(currenttime-lightstart < lightinterval){
        currenttime = millis();
      }
      else{
        digitalWrite(greenLED, false);
      }
      if(closeFlag){
        break;
      }
      currenttime=millis();
    }
    runLid(false);
    //while less than x seconds have passed
      //wait a little bit
      //if the open flag was set true again, 
      //add 5 seconds to x
    //close lid
  }
  else if(closeFlag){
    noInterrupts();
    closeFlag = false;
    runLid(false);
    interrupts();
  }

}




// put function definitions here:99
void runLid(bool open, bool debug){
  uint8_t iSense[NSAMPLES] = {0}; 
  uint16_t iSenseAvg = 0;
  uint8_t LEDOn = 0;
  int LEDpin;
  if(open){
    #if DEBUG
    Serial.println("going forward");
    #endif
    LEDpin = greenLED;
    motor.forward();
  }
  else{
    #if DEBUG
      Serial.println("going reverse");
    #endif
    LEDpin = redLED;
    motor.reverse();
  }

  int timeout = 0;
  while(iSenseAvg < thresh && timeout < 1000){
    //toggle LED
    if(LEDOn % 20 == 0){
      digitalWrite(LEDpin,true);
    }
    else{
      digitalWrite(LEDpin,false);
    }
    iSenseAvg = 0;
    for(int i = NSAMPLES-1;i>0;i--){
        iSense[i] = iSense[i-1];
        iSenseAvg+=iSense[i+1];
    }
    iSense[0] = analogRead(isensePin);
    iSenseAvg+=iSense[0];
    iSenseAvg/=NSAMPLES;
    #if DEBUG
      Serial.println(iSenseAvg);
    #endif
    delay(10);
    timeout++;
  }
  motor.brake();
  digitalWrite(redLED,false);
  digitalWrite(greenLED,false);
  // motor.stop();
}


void calibrateLid(){
  #define THRESH_MAX 30
  for(thresh=0;thresh<THRESH_MAX;thresh++){
    Serial.print(thresh);
    Serial.println(" press key to increment threshold");
    while(!Serial.available()){
      //wait forever here 
      delay(100);
    }
    char dumpBuffer[20];
    Serial.readBytes(dumpBuffer,20);//dump the serial buffer
    #define THRESH_MAX 30
    Serial.println("FORWARD");
    runLid(true,true);
    delay(500);
    Serial.println("REVERSE");
    runLid(false,true);   
  }
}