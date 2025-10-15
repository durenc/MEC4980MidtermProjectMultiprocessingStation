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
MotorEncoder TurntableMotor(modInput,modOutput,1,2,0,SucPos1,SawPos,ConveyorPos);
MotorEncoder VacuumMotor(modInput,modOutput,8,7,0,kilnPos,turntablePos,0);
void setup() {
  delay(2000);
  Serial.begin(9600);
  delay(2000);
  //start up P1am modules!
  while(!P1.init()) {
    delay(10);
  }
  Serial.println("P1AM Initialised");
  P1.writeDiscrete(true,modOutput,Compressor);
  Serial.println("compressor on");
  KilnMotor.Home();
  TurntableMotor.Home();
  VacuumMotor.Home();
  Serial.println("motorsHomed");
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
    delay(1000);
    ToggleValve(true,VacuumValve);
    delay(1000);
    ToggleValve(false,LoweringValve);
    delay(100);
    TurntableMotor.Home();
    VacuumMotor.Position2();
    ToggleValve(true,LoweringValve);
    delay(1000);
    ToggleValve(false,VacuumValve);
    ToggleValve(false,LoweringValve);
    VacuumMotor.Home();
    curState=Turntable;

  break;

  case Turntable:
    TurntableMotor.Position2();
    P1.writeDiscrete(true,modOutput,4);
    delay(5000);
    P1.writeDiscrete(false,modOutput,4);
    TurntableMotor.Position3();
    ToggleValve(true,FeederValve);
    delay(100);
    ToggleValve(false,FeederValve);
    TurntableMotor.Home();
    curState=Conveyor;
  break;  

  case Conveyor:
    ToggleConveyor(true);
    while(!ConveyorTriggered()) {
      delay(10);
    }
    delay(2000);
    ToggleConveyor(false);
    curState=Waiting;
  break;
  
  default:
  break;
  }
  delay(10);
}

