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
const int greenLED = 7;
const int redLED = 8;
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
    //togle LED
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
  // delay(1500);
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