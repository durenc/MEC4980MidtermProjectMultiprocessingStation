#include <Arduino.h>
#include <P1AM.h>
#include "MotorEncoder.h"

enum MachineStates{
  Waiting,
  Kiln,
  Transfer,
  Turntable,
  Conveyor
};
MachineStates curState=Waiting;

const int modInput = 1;
const int modOutput = 2;
int modAnalog = 3;


//VaccuumPositions
int kilnPos=8;
int turntablePos=5;

//turntable positions
int SucPos1 = 1;
int ConveyorPos = 2;
int SawPos = 4;
int SucPos2 = 5;

//inputs
int ConveyorLightBarrier = 3;
int KilnLightBarrier=9;

int Compressor=10;

int VacuumValve=11;
int LoweringValve=12;
int KilnDoorValve=13;
int FeederValve=14;

MotorEncoder KilnMotor(modInput,modOutput,5,6,0,7,6,0);
MotorEncoder TurntableMotor(modInput,modOutput,2,1,0,SucPos2,SawPos,ConveyorPos);
MotorEncoder VacuumMotor(modInput,modOutput,8,7,0,kilnPos,turntablePos,0);
void setup() {
  delay(1000);
  Serial.begin(9600);
  delay(1000);
  //start up P1am modules!
  while(!P1.init()) {
    delay(10);
  }
  Serial.println('correct');
  KilnMotor.Home();
  TurntableMotor.Home();
  VacuumMotor.Home();
  Serial.println("Setup Complete");
}

bool KilnTriggered(){

  return !P1.readDiscrete(1,KilnLightBarrier);

}

bool ConveyorTriggered(){
  return !P1.readDiscrete(1,ConveyorLightBarrier);
}

void ToggleConveyor(bool s){
  P1.writeDiscrete(s, 2, 3);
}



void ToggleCompressor(bool s) {
  P1.writeDiscrete(s,modOutput,Compressor);
}
void ToggleValve(int s,int a){
  P1.writeDiscrete(s, modOutput, a);
}

void loop() {
  KilnTriggered();

  switch (curState){
  case Waiting:
  ToggleCompressor(true);
  ToggleValve(true,KilnDoorValve);
  delay(1000);
  //wait for light barrier to be tripped
  //after tripped, switch state and turn on conveyor
  if (KilnTriggered()) {
    curState= Kiln;
    ToggleCompressor(true);
    ToggleValve(true,KilnDoorValve);
  }
  break;
  case Kiln:
    //move feeder inside
    KilnMotor.Position2();
    ToggleValve(false,KilnDoorValve);
    delay(1000);
    P1.writeDiscrete(true,modOutput,9);
    delay(3000);
    P1.writeDiscrete(false,modOutput,9);
    ToggleValve(true,KilnDoorValve);
    KilnMotor.Home();
    curState=Transfer;
  break;
  case Transfer:
    ToggleValve(true,LoweringValve);
    ToggleValve(true,VacuumValve);
    TurntableMotor.Position2();
    VacuumMotor.Position2();

  break;

  case Turntable:

  break;  

  case Conveyor:


  break;
  
  default:
  break;
  }
  delay(10);
}

