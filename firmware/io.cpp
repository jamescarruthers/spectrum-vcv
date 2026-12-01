/*
   io.h - everything to do with input and output
   Created by James Carruthers, January 19, 2015.
 */

#include "io.h"
#include "seq.h"

Bounce rot1sw = Bounce();
Rotary rot1 = Rotary(R1A, R1B);

Bounce rot2sw = Bounce();
Rotary rot2 = Rotary(R2A, R2B);

Bounce rot3sw = Bounce();
Rotary rot3 = Rotary(R3A, R3B);

Bounce clkin = Bounce();
Bounce rstin = Bounce();

RunningAverage myRA(150);

SPISettings settingsA(24000000, MSBFIRST, SPI_MODE0);


void seq::IOsetup()
{

  analogReadResolution(12);
  analogReference(EXTERNAL);

  pinMode(R1SW, INPUT_PULLUP);
  pinMode(R2SW, INPUT_PULLUP);
  pinMode(R3SW, INPUT_PULLUP);
  pinMode(CLK, INPUT_PULLUP);
  pinMode(RST, INPUT_PULLUP);
  pinMode(INA, INPUT);
  pinMode(INB, INPUT);

  rot1sw.attach(R1SW);
  rot1sw.interval(5);
  rot2sw.attach(R2SW);
  rot2sw.interval(5);
  rot3sw.attach(R3SW);
  rot3sw.interval(5);

  clkin.attach(CLK);
  clkin.interval(0);
  rstin.attach(RST);
  rstin.interval(0);

  pinMode(OUTA, OUTPUT);
  pinMode(OUTB, OUTPUT);



  setupOut();

  //why!? twice!?
  setupDAC();

  setupDAC();

}

void seq::IOprocess()
{

  // reset input
  // needs to be a priority over clocking
  rstin.update();
  if (rstin.fell()) {
    set.stage = set.start;
    set.step = 0;
  }

  // stepper
  if (set.realbpm) {
    if (intClock.check()) {
      stepStep();
    }
  } else {
    clkin.update();
    if (clkin.fell()) {
      unsigned long now = micros();
      set.bpm = now - set.lastbpm;
      set.lastbpm = now;
      stepStep();
    }
  }

  // update the pitch and gate outputs
  if (set.play) {
    pitchUpdate();
  }

  // mode rotary
  if (rot1.process()) {
    if (!edit.view) {
      if (rot1.state == 16) {
      	edit.mode += 1;
      	edit.mode = edit.mode % 20;
      } else {
      	edit.mode -= 1;
      	edit.mode = (edit.mode % 20 + 20) % 20;
      }
      Serial.print("EDITMODE: ");
      Serial.println(edit.mode);
    } else {
      if (rot1.state == 16) {
	edit.stage -= 1;
	edit.stage = (edit.stage % 8 + 8) % 8;
      } else {
	edit.stage += 1;
	edit.stage = edit.stage % 8;
      }
      Serial.print("STAGE: ");
      Serial.println(edit.stage);
    }
    updateDisplay();
  }


  // value rotary
  if (rot3.process()) {
    if (edit.view) {
      if (rot3.state == 16) {
        decValue();
      } else {
        incValue();
      }
      updateDisplay();
    }



  }

  // stage/sequence toggle button
  rot1sw.update();
  if (rot1sw.fell()) {
    // if between 0 and ? - otherwise do something else (such as toggle stage etc)
    if (edit.mode != 19) {
      prevMode = edit.mode;
      edit.view = !edit.view;
    } else {
      switch(edit.mode) {
        case 19:
          set.play = !set.play;
          break;
        }
    }

    animFrame = 0;

    updateDisplay();
  }

  if (rot1sw.rose()) {
    if (prevMode != edit.mode) {
      edit.view = 1;
      prevMode = edit.mode;
    }
    updateDisplay();
  }


//why was this here?
// change to set.play != set.play
/*  if (set.play) {
    set.play = 0;
  } else {
    set.play = 1;
  }
*/

  // play button
  rot3sw.update();
  if (rot3sw.fell()) {

    set.stage = set.start;
  }

}


// triggered by turning the value rotary anti-clockwise
void seq::incValue()
{
  switch (edit.mode) {
  case 0:
    incPitch();
    break;
  case 1:
    incSteps();
    break;
  case 2:
    incStepdiv();
    break;
  case 3:
    incGateLen();
    break;
  case 4:
    incSlide();
    break;
  case 5:
    incRatchet();
    break;
  case 6:
    incRatchetMode();
    break;
  case 7:
    incuPitch();
    break;
  case 8:
    incJumpBack();
    break;
  case 9:
    incLoopBack();
    break;
  case 10:
    incGateStyle();
    break;

  case 11:
    incAuxOut();
    break;


  case 13:
    incScale();
    break;

  case 14:
    incKey();
    break;

  case 15:
    incBPM();
    break;

  case 16:
    incShift();
    break;

  case 17:
    incPlayLen();
    break;

  case 18:
    incPlayMode();
    break;


  }
}

// triggered by turning the value rotary anti-clockwise
void seq::decValue()
{
  switch (edit.mode) {
  case 0:
    decPitch();
    break;
  case 1:
    decSteps();
    break;
  case 2:
    decStepdiv();
    break;
  case 3:
    decGateLen();
    break;
  case 4:
    decSlide();
    break;
  case 5:
    decRatchet();
    break;
  case 6:
    decRatchetMode();
    break;
  case 7:
    decuPitch();
    break;
  case 8:
    decJumpBack();
    break;
  case 9:
    decLoopBack();
    break;
  case 10:
    decGateStyle();
    break;

  case 11:
    decAuxOut();
    break;

  case 13:
    decScale();
    break;

  case 14:
    decKey();
    break;

  case 15:
    decBPM();
    break;

  case 16:
    decShift();
    break;

  case 17:
    decPlayLen();
    break;

  case 18:
    decPlayMode();
    break;

  }
}


void seq::changeMode() {

  Serial.println("flick mode!");

  switch (set.stepStageEdit) {
  // stage
  case 0:
    switch (edit.mode) {
    case 1:
      stage[edit.stage].stepsRand = !stage[edit.stage].stepsRand;
      Serial.println(stage[edit.stage].stepsRand);
      break;
    case 2:
      stage[edit.stage].gateLenRand = !stage[edit.stage].gateLenRand;
      Serial.println(stage[edit.stage].gateLenRand);
      break;
    case 3:
      stage[edit.stage].gatePosRand = !stage[edit.stage].gatePosRand;
      Serial.println(stage[edit.stage].gatePosRand);
      break;
    case 5:
      stage[edit.stage].slideRand = !stage[edit.stage].slideRand;
      Serial.println(stage[edit.stage].slideRand);
      break;
    }

  // sequence
  case 1:
    switch (set.editSeq) {
    case 1:
      set.auxa = !set.auxa;
    }

  }
}

void seq::pitchUpdate() {

  // if we aren't sliding - adjust the pitch
  if (stage[set.stage].slide == 0) {
    outputCVA(stage[set.stage].pitchDAC);
    return;
  }

  // if we are sliding then...
  if (stage[set.stage].slide > 0) {
    // slide over step
    if (stage[set.stage].slideMode == 0) {
      unsigned long now = micros();
      outputCVA(map(now, set.gateStart, set.gateEnd, stage[set.stage].pitchDAC, stage[set.stage].pitchDAC+set.slideScaled));
      return;
      // slide over stage
    } else {
      unsigned long now = micros();
      outputCVA(map(now, set.stageStart, set.stageEnd, stage[set.stage].pitchDAC, stage[set.stage].pitchDAC+set.slideScaled));
      return;
    }
  }

}

void seq::setupDAC() {

  // set the slaveSelectPin as an output:
  pinMode (DACCS, OUTPUT);
  digitalWriteFast(DACCS, LOW);

  // initialize SPI:
  SPI.begin();

  //enable internal ref
  digitalWriteFast(DACCS, LOW);
  SPI.setBitOrder(MSBFIRST);
  byte c1 = B11111111;
  byte c2 = B11111111;
  byte c3 = B11111111;
  SPI.transfer(c1);
  SPI.transfer(c2);
  SPI.transfer(c3);
  digitalWriteFast(DACCS, HIGH);

  //set gain to 1
  digitalWriteFast(DACCS, LOW);
  SPI.setBitOrder(MSBFIRST);
  c1 = B00000010;
  c2 = B11111111;
  c3 = B11111111;
  SPI.transfer(c1);
  SPI.transfer(c2);
  SPI.transfer(c3);
  digitalWriteFast(DACCS, HIGH);

  //set to pitch to 36 (C6)
  //data = getData(pitchC);
  digitalWriteFast(DACCS, LOW);
  SPI.setBitOrder(MSBFIRST);
  c1 = B00011111;
  c2 = 0 >> 8;
  c3 = 0;
  SPI.transfer(c1);
  SPI.transfer(c2);
  SPI.transfer(c3);
  digitalWriteFast(DACCS, HIGH);

}

// output a 16 bit value to DAC A
void seq::outputCVA(int val) {
  val = min(max(val,0), 65535) * 0.95;
  set.DACA = val;
  SPI.beginTransaction(settingsA);
  digitalWriteFast(DACCS, LOW);
  byte c1 = B00011000;
  byte c2 = val >> 8;
  byte c3 = val;
  SPI.transfer(c1);
  SPI.transfer(c2);
  SPI.transfer(c3);
  digitalWriteFast(DACCS, HIGH);
  SPI.endTransaction();
}

// output a 16 bit value to DAC B
void seq::outputCVB(int val) {

  //myRA.addValue(val);
  //val = myRA.getAverage();
  //val = easeInOut(val, 0, 32768, 32768);
  //val = JCDACB + ((val - JCDACB) * 0.05);
  //val = runningAverage(val);

  val = min(max(val,0), 65535);
  set.DACB = val;
  SPI.beginTransaction(settingsA);
  digitalWriteFast(DACCS, LOW);
  byte c1 = B00011001;
  byte c2 = val >> 8;
  byte c3 = val;
  SPI.transfer(c1);
  SPI.transfer(c2);
  SPI.transfer(c3);
  digitalWriteFast(DACCS, HIGH);
  SPI.endTransaction();
}

// setup transistor outputs
void seq::setupOut() {
  pinMode(OUTA, OUTPUT);
  pinMode(OUTB, OUTPUT);
}

// update the gate output - currently inefficient as it blasts out SPI all the time
void seq::gateUpdate() {

  unsigned long now = micros();
  // 65535 = -5v
  // 32768 = 0v
  // 0 = +5v
  float frac = 0;
  int val = 0;

  int oldGateOnOff = set.gateOnOff;


  if ((now >= set.gateStart) && (now <= set.gateEnd)) {
    set.gateOnOff = 1;
    if (set.play) {
      switch (stage[set.stage].gateStyle) {
      case 0:                                                                                                                                                                                           // square
      	val = 0;
        //val = sinTable[realSampleCount%512];
      	outputCVB(val);
      	break;
      case 1:                                                                                                                                                                                           // saw
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = (32768 * frac);
        //val = celloTable[realSampleCount%512];
        outputCVB(val);
      	break;
      case 2:                                                                                                                                                                                           // inverted saw
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = 32768 - (32700 * frac);
      	outputCVB(val);
      	break;
      case 3:                                                                                                                                                                                           // sine
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = 32768 - sin16(32768 * frac);
      	outputCVB(val);
      	break;
      case 4:                                                                                                                                                                                           // inverted sine
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = sin16(32768 * frac);
      	outputCVB(val);
      	break;
      case 5:                                                                                                                                                                                           // theakwap
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = sin16(16384 * frac);
      	outputCVB(val);
      	break;
      case 6:                                                                                                                                                                                           // inverted theakwap
      	frac = ((float) now - set.gateStart) / ((float) set.gateEnd - set.gateStart) + 0.0;
      	val = sin16(16384 + (16384 * frac));
      	outputCVB(val);
	break;
      }
    }
  } else {
    if (now < set.gateStart) {
      set.gateOnOff = 0;
      val = 32768;
      outputCVB(val);
    }

    if (now > set.gateEnd) {
      set.gateOnOff = 0;
      if (!stage[set.stage].ratchet) {
	val = 32768;
	outputCVB(val);
      } else {
	// this is wrong — it sets the ratched on all the time after the gate closes
	set.gateStart = now + set.gateTail + set.gateHead;
	set.gateEnd = set.gateStart + set.gateDur;
      }
    }
  }

  if ((now > set.auxAStart) && (now < set.auxAEnd)) {
    if (set.play) {
      digitalWriteFast(OUTA, LOW);
    }
  } else {
    // 32768 = 0v
    digitalWriteFast(OUTA, HIGH);
  }

  if ((now > set.auxBStart) && (now < set.auxBEnd)) {
    if (set.play) {
      digitalWriteFast(OUTB, LOW);
    }
  } else {
    // 32768 = 0v
    digitalWriteFast(OUTB, HIGH);
  }


//if the gate has changed
  if (set.gateOnOff != oldGateOnOff) {

  }


}

// use these later - save on SPI output by just checking a variable
void seq::gateOn() {
  if (set.gate == 0) {
    //outputCVB(0);
    set.gate = 1;
    Serial.println("gate on");
  }
}

void seq::gateOff() {
  if (set.gate == 1) {
    //outputCVB(65535);
    set.gate = 0;
    Serial.println("gate off");
  }
}

// set the gateStart and gateEnd - this tells gateUpdate() if it should turn on or off
void seq::playGate(int dur) {

  unsigned long now = micros();

  int gateLen = stage[set.stage].gateLen;
  int gatePos = stage[set.stage].gatePos;
  int slide = stage[set.stage].slide;
  int ratchet = stage[set.stage].ratchet;

  //gateLen = limitNum(gateLen + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);
  //Serial.println(analogRead(INB));
  //slide = limitNum(slide + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);
  //ratchet = limitNum(ratchet + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);

  stage[set.stage].gateLenLast = gateLen;

  bool ratchetNow = false;

  if (stage[set.stage].ratchet) {
  switch (stage[set.stage].ratchetMode) {
    case 0: //all
      ratchetNow = true;
      break;
    case 1: //even
      if (set.step % 2) ratchetNow = true;
      break;
    case 2: //odd
      if (!(set.step % 2)) ratchetNow = true;
      break;
    case 4: //last
      if (set.step == stage[set.stage].steps) ratchetNow = true;
      break;
    case 3: //first
      if (set.step == 0) ratchetNow = true;
      break;
    }
  }

  if (!ratchetNow) {
    set.gateDur = (set.bpm * dur) * (gateLen/8.0);
    set.gateStart = now + ((set.bpm * dur) * (gatePos/8.0));
    set.gateEnd = set.gateStart + set.gateDur;
  } else {
    long bpmDur = (set.bpm * dur) * (1.0/ratchet);
    set.gateDur = bpmDur * (gateLen/8.0);
    set.gateHead = bpmDur * (gatePos/8.0);
    set.gateTail = bpmDur - set.gateDur - set.gateHead;

    set.gateStart = now + set.gateHead;
    set.gateEnd = set.gateStart + set.gateDur;
  }

  set.slideScaled = (stage[((set.stage+1)%8)].pitchDAC - stage[set.stage].pitchDAC) * (slide / 8.0);

  //half the length
  if (stage[set.stage].aux) {
    switch (stage[set.stage].aux) {
    case 1:
      set.auxAStart = now;
      set.auxAEnd = set.gateEnd;
      break;
    case 2:
      set.auxBStart = now;
      set.auxBEnd = set.gateEnd;
      break;
    case 3:
      set.auxAStart = now;
      set.auxAEnd = set.gateEnd;
      set.auxBStart = now;
      set.auxBEnd = set.gateEnd;
      break;
    }
  }

  if (set.play) {
    pitchUpdate();
  }
  gateUpdate();

  //Serial.println(set.gateEnd - set.gateStart);

}


long seq::runningAverage(int M)
{
  static const int LMSIZE = 10;
  static int LM[LMSIZE];                                                               // LastMeasurements
  static byte index = 0;
  static long sum = 0;
  static byte count = 0;

  // keep sum updated to improve speed.
  sum -= LM[index];
  LM[index] = M;
  sum += LM[index];
  index = index % LMSIZE;
  if (count < LMSIZE) count++;

  return sum / count;
}

int seq::calcPitchDAC(int theStage){
  float val = stage[theStage].pitch;
  val = quantise(val, set.scale, set.key);
  val += stage[theStage].uPitch / 4.0;
  //float pitch = floor(val/12) + (pow(2, (int(int(val) % 12)/12.0))-1);
  //Serial.println(pitch);
  float pitch = pow(2, ((fmod(val,12))/12.0));
  pitch += floor(val/12) - 1;
  float octaves = 10;
  long resolution = 65535;
  long out = (resolution/octaves) * (pitch);
  out = resolution - out;
  return out;
}

int seq::easeInOut(float t,float b, float c, float d) {

  if (t==0) return b;
  if (t==d) return b+c;
  if ((t/=d/2) < 1) return c/2 * pow(2, 10 * (t - 1)) + b;
  return int(c/2 * (-pow(2, -10 * --t) + 2) + b);

  //sine
  //return int(-c/2 * (cos(PI*t/d) - 1) + b);
}
