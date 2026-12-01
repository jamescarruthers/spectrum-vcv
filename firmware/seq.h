/*
   seq.h - library for controlling a sequencer
   Created by James Carruthers, January 19, 2015.
 */

#ifndef seq_h
#define seq_h

#include <Arduino.h>
#include "seq.h"
#include "io.h"
#include <FastLED.h>
#include <Metro.h>

class seq
{
public:
  seq();
  void setup();
  void process();
  void IOsetup();
  void IOprocess();
  void displaySetup();

  void incValue();
  void decValue();
  void changeMode();

//step stuff
  void incPitch();
  void decPitch();
  void incuPitch();
  void decuPitch();
  void incSteps();
  void decSteps();
  void incGateLen();
  void decGateLen();
  void incGatePos();
  void decGatePos();
  void incStepdiv();
  void decStepdiv();
  void incSlide();
  void decSlide();
  void incRatchet();
  void decRatchet();
  void incRatchetMode();
  void decRatchetMode();
  void incGateStyle();
  void decGateStyle();
  void incAuxOut();
  void decAuxOut();
  void incJumpBack();
  void decJumpBack();
  void incLoopBack();
  void decLoopBack();

//sequence stuff
  void incKey();
  void decKey();
  void incScale();
  void decScale();

  void updateStageLED();
  void updateModeLED();
  void updateValueLED();

  void updatePitchLED();
  void updateStepsLED();
  void updateGateLED();
  void updateStepdivLED();
  void updateSlideLED();
  void updateGateStyleLED();
  void updateAuxOutLED();

  unsigned long timer = 0;

  void stepStep();
  void stepStage();
  void onSeqChange();
  void onStageChange();
  void stopSeq();

  int calcPitchDAC(int val);
  int quantise(int note, int scale, int root);

  void outputCVA(int val);
  void outputCVB(int val);
  void setupDAC();
  void pitchUpdate();
  long runningAverage(int M);
  int easeInOut(float t,float b, float c, float d);
  void setupOut();
  void gateUpdate();
  void gateOn();
  void gateOff();
  void playGate(int dur);
  void playStep();

  void updateEditSeqLED();
  void updateEditModeLED();
  void updateEditValueLED();
  void updateBPMLED();
  void updatePlayModeLED();
  void updatePlayLenLED();
  void updatePlayStartLED();
  void updateMasterPitchLED();
  void updateMasterGateLenLED();
  void updateMasterSlideLED();

  void incSeqEditValue();
  void decSeqEditValue();

  void incBPM();
  void incPlayMode();
  void incPlayLen();
  void incPlayStart();
  void incMasterPitch();
  void incMasterGateLen();
  void incMasterSlide();
  void incShift();

  void decBPM();
  void decPlayMode();
  void decPlayLen();
  void decPlayStart();
  void decMasterPitch();
  void decMasterGateLen();
  void decMasterSlide();
  void decShift();

  void shuffle();

  void setPlayMode();

  //helpers
  void updateAllPitches();

  void drawMenu();
  void drawEditor();
  void updateDisplay();
  void outputDisplay();
  void clearDisplay();
  void drawBitmap(const byte icon[8], int xPos, int yPos, CRGB colour);
  void drawIconOverlay(const byte icon[8], CRGB colour);
  void drawChar(const byte character[6], int xPos, int yPos, CRGB colour);
  void drawChars(char c, int xPos, int yPos, CRGB colour);

  void drawPitch();
  void drawPulses();
  void drawPulsesMode();
  void drawGateLen();
  void drawSlide();
  void drawRatchet();
  void drawRatchetMode();
  void drawuPitch();
  void drawJumpBack();
  void drawLoopBack();
  void drawEnvelope();
  void drawAuxOut();

  void drawPlayStop();
  void drawKey();
  void drawScale();
  void drawBPM();
  void drawPlayMode();

  //helpers
  void drawPlayLen();
  void drawEditCursor();

  //maths helpers
  int limitNum(int val, int min, int max);


  struct set
  {
    //sequence settings
    int stages = 7;
    int start = 0;                                                                                                                             // where the sequence starts
    int length = 7;                                                                                                                             // where the sequence endds
    int bpm = 125000;                                                                                                                             // not really bpm - one beat in microseconds
    int realbpm = 120;
    int npb = 4;
    int extclk = 0;                                                                                                                             // true if using the external clock input
    int scale = 0;                                                                                                                             //what scale are we using? 0 = chromatic
    int key = 0;                                                                                                                             //what key are we using? 0 = C

    //sequence play mode
    int masterPlayMode = 0;                                                                                                                             // 0 = forwards, 1 = backwards, 2 = pingpong, 3 = random, 4 = brownian forward, 5 = brownian backwards
    int play = 1;                                                                                                                             // wether or not to play
    int pingpong = 0;                                                                                                                             // backwards and forwards - not implemented
    int stageDir = 0;                                                                                                                             // which direction to play the stages through
    int loop = 1;                                                                                                                             // should it play again at the end of the sequence
    int rand = 0;                                                                                                                             // randomise the next stage
    int randStart = 0;                                                                                                                             // randomise the start position of the stage
    int randLen = 0;                                                                                                                             // randomise the length of the stage
    int auxa = 0;                                                                                                                             // use aux a cv input to dictate current stage

    //step play mode
    int stepDir = 0;                                                                                                                             // which direction to play the steps through a stage
    int stepFollowDir = 0;                                                                                                                             // true to make the stepDir follow the stageDir - playing true backwards sequences
    int single = 0;                                                                                                                             // stop after a single stage

    //tracking variables
    int step = 0;                                                                                                                             // track which step we are on
    int stage = 0;                                                                                                                             // track which stage we are on
    int gate = 0;                                                                                                                             // track if the gate is open or not
    int stepStageEdit = 0;                                                                                                                             // are we editing stages (0) or sequence settings (1)?
    int editSeq = 0;                                                                                                                             // what are we editing?
    int lastbpm = 0;                                                                                                                             // used for calculating "bpm"
    int jumpback = 0;                                                                                                                             //have we jumped back?
    int loopbackcount = 0;                                                                                                                             //how many times have we looped back
    int jumpbackstage = -1;
    int gateOnOff = 0;
    int DACA = 1;
    int DACB = 1;

    unsigned long gateStart = 0;
    unsigned long gateEnd = 0;
    unsigned long gateDur = 0;
    unsigned long gateHead = 0;
    unsigned long gateTail = 0;
    unsigned long stageStart = 0;
    unsigned long stageEnd = 0;
    unsigned long auxAStart = 0;
    unsigned long auxAEnd = 0;
    unsigned long auxBStart = 0;
    unsigned long auxBEnd = 0;

    int slideScaled = 0;

  } set;

  struct edit
  {
    int stage = 0;
    int mode = 0;
    bool view = 0;
  } edit;

  //the sequence
  struct stage
  {
    // defaults
    int pitch = 36;         //0 to 120 for 10 octaves
    int pitchDAC = 0;       //16-bit value calculated from pitch
    int uPitch = 0;         //-4/4, -3/4, -2/4, -1/4, 0, +1/4, +2/4. +3/4 +4/4

    int steps = 0;          //0 to 7 "repeats" = 1 to 8 steps
    int stepsRand = 0;

    int ratchet = 0;
    int ratchetMode = 0;    //0 = all, 1 = alternate odd, 2 = alternate even, 3 = first, 4 = last, 5 = none

    int jumpback = 0;       //how far to jump back
    int loopback = 1;       //how many times to loop the jump back

    int gateMode;           //0 - hold, 1 - repeat, 2 - single, 3 - rest
    int gateLen = 6;        //0 to 8 - x/8th of beatLen
    int gateLenLast = 6;
    int gatePos = 0;        //0 to 8 - x/8th of beatLen
    int gateStyle = 0;      //0 - square, 1 = saw, 2 - inverted saw, 3 = sine, 4 = inverted sine, 5 = theakwapp, 6 = inverted thweakwapp
    int gateLenRand = 0;    //random(gateLen)
    int gatePosRand = 0;    //random(gatePos)

    int stepdiv = 1;                                                                                                                             // divide and then combine the number of steps - modulus

    int slideMode = 0;                                                                                                                             //0 - over step, 1 - over stage
    int slide = 0;                                                                                                                             //0 - off, 1 to 8 = how much to slide to the next step
    int slideRand = 0;
    int aux = 0;                                                                                                                             //0 - off, 1 - aux A, 2 - aux B, 3 - aux A+B

  } stage[16], tempStage[16];


  //when changing scale then refresh pitchDAC of all steps
  const bool scales[30][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,1,0,1,1,0,1,0,1,0,1},
    {1,0,1,1,0,1,0,1,1,0,1,0},
    {1,0,1,1,0,1,0,1,0,1,1,0},
    {1,0,1,0,1,1,0,1,0,1,1,0},
    {1,0,1,0,1,0,1,1,0,1,0,1},
    {1,1,0,1,0,1,0,1,1,0,1,0},
    {1,1,0,1,1,0,0,1,1,0,1,0},
    {1,1,0,1,1,0,1,1,0,1,1,0},
    {1,0,1,1,0,1,1,0,1,1,0,1},
    {1,0,1,0,1,0,1,0,1,0,1,0},
    {1,0,0,1,0,1,1,1,0,0,1,0},
    {1,0,0,1,0,1,0,1,0,0,1,0},
    {1,0,1,0,1,0,0,1,0,1,0,0},
    {1,0,1,1,0,1,0,1,1,0,0,1},
    {1,0,1,1,0,1,0,1,0,1,0,1},
    {1,1,0,1,1,0,1,0,1,0,1,0},
    {1,1,0,0,1,1,0,1,1,0,0,1},
    {1,0,1,1,0,0,1,1,1,0,0,1},
    {1,1,0,0,1,1,0,1,1,0,1,0},
    {1,0,1,1,0,0,0,1,1,0,0,0},
    {1,1,0,0,0,1,0,1,0,0,1,0},
    {1,1,0,0,0,1,1,0,0,0,1,0},
    {1,0,1,1,0,0,0,1,0,1,0,0},
    {1,1,0,1,1,0,0,1,1,0,0,0},
    {1,1,0,1,1,1,1,0,1,0,1,0},
    {1,1,0,0,1,0,1,1,0,0,1,0},
    {1,0,1,0,1,0,1,0,0,1,1,0},
    {1,0,0,1,1,0,0,1,1,0,0,1},
    {1,1,0,0,1,0,1,0,1,0,1,1},
  };

char* scalesName[30] = {
  "Chromatic ",
  "Major ",
  "Minor ",
  "Dorian ",
  "Mixolydian ",
  "Lydian ",
  "Phrygian ",
  "Locrian ",
  "Diminished ",
  "WholeHalf ",
  "WholeTone ",
  "BluesMinor ",
  "PentaMinor ",
  "PentaMajor ",
  "HarmMinor ",
  "MelodicMinor ",
  "SuperLocrian ",
  "ArabicBhairav ",
  "HungarianMinor ",
  "GypsyMinor ",
  "Hirojoshi ",
  "InSen ",
  "JapaneseIwato ",
  "Kumoi ",
  "Pelog ",
  "Spanish ",
  "Tritone ",
  "Prometheus ",
  "Augmented ",
  "Enigmatic "
};

private:

  Metro intClock = Metro(60000/(set.realbpm*set.npb));

  float sampleCounter;

  int fps = 25;
  Metro animClock = Metro(1000/fps);
  unsigned long animFrame = 0;

  int JCDACA = 0;
  int JCDACB = 0;
  //flick stuff
  unsigned long flickTimer = 0;
  unsigned long flickTimeOut = 5000;
  int flickCount = 0;
  int flickGoal = 6;
  int prevMode = 0;     //used for tracking the push-change mode-release shortcut
};

#endif
