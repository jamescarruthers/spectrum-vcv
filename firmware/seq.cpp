/*
   seq.h - library for controlling a sequencer
   Created by James Carruthers, January 19, 2015.
 */

//#include <Arduino.h>
#include "seq.h"

seq::seq()
{

  updateAllPitches();

}

void seq::setup()
{
  IOsetup();
  displaySetup();
}

void seq::process()
{
  IOprocess();

  if (animClock.check()) {
    animFrame++;
    updateDisplay();
  }


}

// step to the next step
void seq::stepStep(){

  if (set.play) {

    if (set.stepDir == 0) {
      if (set.step + 1 > stage[set.stage].steps) {
	stepStage();
      } else {
	set.step++;
      }
    }

    if (set.stepDir == 1) {
      if (set.step - 1 < 0) {
	stepStage();
      } else {
	set.step--;
      }

    }


    // output the step
    playStep();
    updateDisplay();

    /*Serial.print("stage: ");
       Serial.print(" step: ");
       Serial.print(set.step);
       Serial.print(" of ");
       Serial.println(stage[set.stage].steps);*/

  }

}

// step to the next stage (numerically next, back, random etc)
void seq::stepStage() {

  if (set.rand == 1) {
    set.stage = random(set.start, set.start + set.length + 1);
    set.stageDir = random(0, 1);
    onStageChange();
    return;
  }

  if (set.auxa) {
    int auxa = 0;
    int auxastage = 0;
    switch(set.auxa) {
    case 1:
      auxa = analogRead(INA);
      auxastage = map(auxa, 4095, 0, set.start, set.start + set.length);
      if (auxastage >= set.start &&  auxastage <= set.start + set.length) {
	set.stage = auxastage;
      }
      onStageChange();
      return;
    case 2:
      auxa = analogRead(INA);
      auxastage = map(auxa, 1900, 256, set.start, set.start + set.length);
      if (auxastage >= set.start &&  auxastage <= set.start + set.length) {
	set.stage = auxastage;
      }
      onStageChange();
      return;
    }

  }

  if (set.stage < set.start) {
    set.stage = set.start - 1;
  }

  if (set.stage > set.start + set.length) {
    set.stage = set.start + set.length + 1;
  }

  if (set.rand == 2 || set.rand == 3) {

    randomSeed(analogRead(A13));
    int r = random(0,3);

    switch (r) {
    case 0:
    case 1:
      set.stageDir = 0;
      break;
    case 2:
      set.stageDir = 1;
      break;
    case 3:
      onStageChange();
      return;
      break;
    }

    if (set.rand == 3) {
      if (set.stageDir == 0) {
	set.stageDir = 1;
      } else {
	set.stageDir = 0;
      }
    }
  }

  if (set.stageDir == 0) {
    if (set.stage + 1 > set.start + set.length) {

      if (set.pingpong) {
        set.stageDir = 1;
        set.stage = set.start + set.length - 1;
      } else {
        set.stage = set.start;
      }


      onSeqChange();
    } else {

      //if we aren't in jumpback mode
  if (!set.jumpback) {
	//and this stage is set to jump back
	if (stage[set.stage].jumpback) {
	  //go in to jumpback mode
	  set.jumpback = 1;

    //set loopbackcount to a new value
    int loopback = stage[set.stage].loopback;
    //loopback = limitNum(stage[set.stage].loopback + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);

    set.loopbackcount = loopback;
	  //set jumpbackstage to this stage
	  set.jumpbackstage = set.stage;
	  //jump back
    //TURN THIS IN TO A FUNCTION - ALSO CHECK WHY IT SEEMS TO BE JUMPBACK+1
    int length = set.length + 1;

    int jumpback = stage[set.stage].jumpback;
    //jumpback = limitNum(stage[set.stage].jumpback + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);

	  set.stage = ((set.stage - jumpback) % length + length) % length;
	} else {
	  //and this stage isn't set to jump back
	  set.stage++;
	}
	//if we are in jump back mode
      } else {
	//and current stage is the jumpback stage
	if (set.stage == set.jumpbackstage) {
	  //decrease the loopbackcount
	  set.loopbackcount--;
	  //if we have finished looping
	  if (set.loopbackcount <= 0) {
	    //cancel jumpback mode
	    set.jumpback = 0;
	    //cancel the jumpbackstage
	    set.jumpbackstage = -1;
	    //go to the next stage
	    set.stage++;
	  } else {
	    //jumpback
      int length = set.length + 1;

      int jumpback = stage[set.stage].jumpback;
      //jumpback = limitNum(stage[set.stage].jumpback + map(analogRead(INA), ADCMAX, ADCMIN, -8, 8), 0, 8);

  	  set.stage = ((set.stage - jumpback) % length + length) % length;
	  }
	} else {
	  set.stage++;
	}
      }
    }
    onStageChange();
    return;
  }

  if (set.stageDir == 1) {
    if (set.stage - 1 < set.start) {

      if (set.pingpong) {
        set.stageDir = 0;
        set.stage = set.start + 1;
      } else {
        set.stage = set.start + set.length;
      }

      onSeqChange();
    } else {
      set.stage--;
    }
    onStageChange();
  }

}

// whenever you get to the "end" of a sequence
void seq::onSeqChange() {
  if (!set.loop) {
    stopSeq();
  }
}

void seq::stopSeq() {
  set.play = 0;
}

// when a stage changes
void seq::onStageChange() {


  if (set.single) {
    stopSeq();
  }

  if (set.stepFollowDir) {
    set.stepDir = set.stageDir;
  }

  if (stage[set.stage].stepsRand) {
    randomSeed(analogRead(A13));
    stage[set.stage].steps = random8(7);
    Serial.println(stage[set.stage].steps);
  }

  if (set.stepDir == 0) {
    set.step = 0;
  } else {
    set.step = stage[set.stage].steps;
  }

  set.stageStart = micros();
  set.stageEnd = set.stageStart + (stage[set.stage].steps * set.bpm);

}

// output the current step
void seq::playStep() {

  if (stage[set.stage].slide > 0) {

  }

  // single first
  if (stage[set.stage].stepdiv == 0) {
    if (set.step == 0) {
      playGate(1);
    }
    return;
  }

  // single last
  if (stage[set.stage].stepdiv == -1) {
    if (set.step == stage[set.stage].steps) {
      playGate(1);
    }
    return;
  }

  // hold
  if (stage[set.stage].stepdiv == -2) {
    playGate(stage[set.stage].steps + 1);
    return;
  }

  // rest
  if (stage[set.stage].stepdiv == -3) {
    //playGate(1);
    return;
  }

  //repeat pulse
  if (stage[set.stage].stepdiv == 1) {
    playGate(1);
    return;
  }

  if (stage[set.stage].stepdiv > 1) {
    int priPulse = floor((stage[set.stage].steps + 1) / stage[set.stage].stepdiv);
    int secPulse = (stage[set.stage].steps + 1) - (priPulse * stage[set.stage].stepdiv);
    int secPulsePos = (stage[set.stage].steps + 1) - secPulse;

    if (!set.stepDir) {
      if (set.step < secPulsePos) {
	if (set.step % stage[set.stage].stepdiv == 0) {
	  playGate(stage[set.stage].stepdiv);
	}
      }
      if (set.step >= secPulsePos) {
	playGate(1);
      }
    } else {
      if (set.step < (priPulse * stage[set.stage].stepdiv)) {
	if ((set.step - (stage[set.stage].stepdiv - 1)) % stage[set.stage].stepdiv == 0) {
	  playGate(stage[set.stage].stepdiv);
	}
      }
      if (set.step >= priPulse * stage[set.stage].stepdiv) {
	       playGate(1);
      }
    }
  }
}


// these all do what they say on the tin
void seq::incPitch()
{

  for (int i = 1; i < 12; i++) {
    if (scales[set.scale][(((stage[edit.stage].pitch+i)-set.key)%12+12)%12]) {
      stage[edit.stage].pitch = (stage[edit.stage].pitch+i)%120;
      break;
    }
  }

  stage[edit.stage].pitchDAC = calcPitchDAC(edit.stage);

/*
  stage[edit.stage].pitch++;
  stage[edit.stage].pitch = stage[edit.stage].pitch > 120 ? 0 : stage[edit.stage].pitch;
  //make calc pitch accept the step number rather than assigning it
  stage[edit.stage].pitchDAC = calcPitchDAC(stage[edit.stage].pitch);
  */
}

void seq::decPitch()
{

  for (int i = 1; i < 12; i++) {
    if (scales[set.scale][(((stage[edit.stage].pitch-i)-set.key)%12+12)%12]) {
      stage[edit.stage].pitch = ((stage[edit.stage].pitch-i)+120)%120;
      break;
    }
  }

  stage[edit.stage].pitchDAC = calcPitchDAC(edit.stage);

  /*
  stage[edit.stage].pitch--;
  stage[edit.stage].pitch = stage[edit.stage].pitch < 0 ? 120 : stage[edit.stage].pitch;
  stage[edit.stage].pitchDAC = calcPitchDAC(stage[edit.stage].pitch);
  */
}

void seq::incuPitch()
{
  stage[edit.stage].uPitch++;
  stage[edit.stage].uPitch = stage[edit.stage].uPitch > 4 ? 4 : stage[edit.stage].uPitch;
  stage[edit.stage].pitchDAC = calcPitchDAC(edit.stage);
}

void seq::decuPitch()
{
  stage[edit.stage].uPitch--;
  stage[edit.stage].uPitch = stage[edit.stage].uPitch < -4 ? -4 : stage[edit.stage].uPitch;
  stage[edit.stage].pitchDAC = calcPitchDAC(edit.stage);
}


void seq::incSteps()
{
  stage[edit.stage].steps++;
  stage[edit.stage].steps = stage[edit.stage].steps > 15 ? 15 : stage[edit.stage].steps;
}

void seq::decSteps(){
  stage[edit.stage].steps--;
  stage[edit.stage].steps = stage[edit.stage].steps < 0 ? 0 : stage[edit.stage].steps;
}

void seq::incGateLen() {
  stage[edit.stage].gateLen++;
  stage[edit.stage].gateLen = stage[edit.stage].gateLen > 8 ? 8 : stage[edit.stage].gateLen;
  stage[edit.stage].gateLenLast = stage[edit.stage].gateLen;
  if ((stage[edit.stage].gatePos + stage[edit.stage].gateLen) > 8) {
    decGatePos();
  }
}

void seq::decGateLen() {
  stage[edit.stage].gateLen--;
  stage[edit.stage].gateLen = stage[edit.stage].gateLen < 1 ? 1 : stage[edit.stage].gateLen;
  stage[edit.stage].gateLenLast = stage[edit.stage].gateLen;
}

void seq::incGatePos() {
  if ((stage[edit.stage].gatePos + stage[edit.stage].gateLen) < 8) {
    stage[edit.stage].gatePos++;
    stage[edit.stage].gatePos = stage[edit.stage].gatePos > 7 ? 7 : stage[edit.stage].gatePos;
  }
}

void seq::decGatePos() {
  stage[edit.stage].gatePos--;
  stage[edit.stage].gatePos = stage[edit.stage].gatePos < 0 ? 0 : stage[edit.stage].gatePos;
}

void seq::incStepdiv()
{
  stage[edit.stage].stepdiv++;
  stage[edit.stage].stepdiv = stage[edit.stage].stepdiv > stage[edit.stage].steps + 1 ? stage[edit.stage].steps + 1  : stage[edit.stage].stepdiv;
}

void seq::decStepdiv(){
  stage[edit.stage].stepdiv--;
  stage[edit.stage].stepdiv = stage[edit.stage].stepdiv < -3 ? -3 : stage[edit.stage].stepdiv;
}

void seq::incSlide() {
  stage[edit.stage].slide++;
  stage[edit.stage].slide = stage[edit.stage].slide > 8 ? 8 : stage[edit.stage].slide;
}

void seq::decSlide() {
  stage[edit.stage].slide--;
  stage[edit.stage].slide = stage[edit.stage].slide < 0 ? 0 : stage[edit.stage].slide;
}

void seq::incRatchet() {
  stage[edit.stage].ratchet++;
  stage[edit.stage].ratchet = stage[edit.stage].ratchet > 8 ? 8 : stage[edit.stage].ratchet;
}

void seq::decRatchet() {
  stage[edit.stage].ratchet--;
  stage[edit.stage].ratchet = stage[edit.stage].ratchet < 0 ? 0 : stage[edit.stage].ratchet;
}

void seq::incRatchetMode() {
  stage[edit.stage].ratchetMode++;
  stage[edit.stage].ratchetMode = stage[edit.stage].ratchetMode > 4 ? 4 : stage[edit.stage].ratchetMode;
}

void seq::decRatchetMode() {
  stage[edit.stage].ratchetMode--;
  stage[edit.stage].ratchetMode = stage[edit.stage].ratchetMode < 0 ? 0 : stage[edit.stage].ratchetMode;
}

void seq::incGateStyle() {
  stage[edit.stage].gateStyle++;
  stage[edit.stage].gateStyle = stage[edit.stage].gateStyle > 6 ? 6 : stage[edit.stage].gateStyle;
}

void seq::decGateStyle() {
  stage[edit.stage].gateStyle--;
  stage[edit.stage].gateStyle = stage[edit.stage].gateStyle < 0 ? 0 : stage[edit.stage].gateStyle;
}

void seq::incAuxOut() {
  stage[edit.stage].aux++;
  stage[edit.stage].aux = stage[edit.stage].aux > 3 ? 3 : stage[edit.stage].aux;
}

void seq::decAuxOut() {
  stage[edit.stage].aux--;
  stage[edit.stage].aux = stage[edit.stage].aux < 0 ? 0 : stage[edit.stage].aux;
}

void seq::incJumpBack() {
  stage[edit.stage].jumpback++;
  stage[edit.stage].jumpback = stage[edit.stage].jumpback > 8 ? 8 : stage[edit.stage].jumpback;
}

void seq::decJumpBack() {
  stage[edit.stage].jumpback--;
  stage[edit.stage].jumpback = stage[edit.stage].jumpback < 0 ? 0 : stage[edit.stage].jumpback;
}

void seq::incLoopBack() {
  stage[edit.stage].loopback++;
  stage[edit.stage].loopback = stage[edit.stage].loopback > 8 ? 8 : stage[edit.stage].loopback;
}

void seq::decLoopBack() {
  stage[edit.stage].loopback--;
  stage[edit.stage].loopback = stage[edit.stage].loopback < 1 ? 1 : stage[edit.stage].loopback;
}

void seq::incKey() {
  set.key = (set.key + 1) % 12;
  updateAllPitches();
}

void seq::decKey() {
  set.key = (set.key - 1 % 12 + 12) % 12;
  updateAllPitches();
}

void seq::incScale() {
  //set.scale = (set.scale + 1) % 28;
  set.scale++;
  if (set.scale > 28) set.scale = 28;
  animFrame = 0;
  updateAllPitches();
}

void seq::decScale() {
  //set.scale = (set.scale - 1 % 30 + 30) % 30
  set.scale--;
  if (set.scale < 0) set.scale = 0;
  animFrame = 0;
  updateAllPitches();
}

// triggered by turning the value rotary anti-clockwise
void seq::incSeqEditValue()
{
  Serial.println(set.editSeq);
  switch (set.editSeq) {
  case 0:
    incBPM();
    updateBPMLED();
    break;
  case 1:
    incPlayMode();
    updatePlayModeLED();
    break;
  case 2:
    incPlayLen();
    updatePlayLenLED();
    break;
  case 3:
    incPlayStart();
    updatePlayStartLED();
    break;
  case 4:
    incMasterPitch();
    updateMasterPitchLED();
    break;
  case 5:
    incMasterGateLen();
    updateMasterGateLenLED();
    break;
  case 6:
    incMasterSlide();
    updateMasterSlideLED();
    break;
  case 7:
    //incAuxOut();
    //updateAuxOutLED();
    break;
  }
}

// triggered by turning the value rotary anti-clockwise
void seq::decSeqEditValue()
{
  Serial.println(set.editSeq);
  switch (set.editSeq) {
  case 0:
    decBPM();
    updateBPMLED();
    break;
  case 1:
    decPlayMode();
    updatePlayModeLED();
    break;
  case 2:
    decPlayLen();
    updatePlayLenLED();
    break;
  case 3:
    decPlayStart();
    updatePlayStartLED();
    break;
  case 4:
    decMasterPitch();
    updateMasterPitchLED();
    break;
  case 5:
    decMasterGateLen();
    updateMasterGateLenLED();
    break;
  case 6:
    decMasterSlide();
    updateMasterSlideLED();
    break;
  case 7:
    //decAuxOut();
    //updateAuxOutLED();
    break;
  }
}

void seq::incBPM() {
  set.realbpm++;
  set.realbpm = set.realbpm  > 1000 ? 1000 : set.realbpm;

  set.bpm = 60000000 / (set.realbpm*set.npb);
  intClock.interval(60000 / (set.realbpm*set.npb));

}

void seq::incPlayMode() {
  set.masterPlayMode++;
  set.masterPlayMode = set.masterPlayMode > 5 ? 5 : set.masterPlayMode;
  setPlayMode();
}

void seq::incPlayLen() {
  set.length++;
  set.length = set.length > 7 ? 7 : set.length;
}

void seq::incPlayStart() {
}

void seq::incMasterPitch() {

}
void seq::incMasterGateLen() {

}
void seq::incMasterSlide() {

}


void seq::decBPM() {

  set.realbpm--;
  set.realbpm = set.realbpm  < 0 ? 0 : set.realbpm;

  set.bpm = 60000000 / (set.realbpm*set.npb);
  intClock.interval(60000 / (set.realbpm*set.npb));

}

void seq::decPlayMode() {
  set.masterPlayMode--;
  set.masterPlayMode = set.masterPlayMode < 0 ? 0 : set.masterPlayMode;
  setPlayMode();
}

void seq::decPlayLen() {
  set.length--;
  set.length = set.length < 0 ? 0 : set.length;
}

void seq::decPlayStart() {

}
void seq::decMasterPitch() {

}
void seq::decMasterGateLen() {

}
void seq::decMasterSlide() {

}

void seq::setPlayMode() {

  switch(set.masterPlayMode) {
  //fowards
  case 0:
    set.pingpong = 0;
    set.stageDir = 0;
    set.loop = 1;
    set.rand = 0;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  //backwards
  case 1:
    set.pingpong = 0;
    set.stageDir = 1;
    set.loop = 1;
    set.rand = 0;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  //pingpong
  case 2:
    set.pingpong = 1;
    set.stageDir = 0;
    set.loop = 1;
    set.rand = 0;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  //random
  case 3:
    set.pingpong = 0;
    set.stageDir = 0;
    set.loop = 1;
    set.rand = 1;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  //brownian forwards
  case 4:
    set.pingpong = 0;
    set.stageDir = 0;
    set.loop = 1;
    set.rand = 2;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  //brownian backwards
  case 5:
    set.pingpong = 0;
    set.stageDir = 0;
    set.loop = 1;
    set.rand = 3;
    set.randStart = 0;
    set.randLen = 0;
    set.auxa = 0;
    set.stepDir = 0;
    set.stepFollowDir = 0;
    set.single = 0;
    break;
  }
}


void seq::incShift() {

  int from = 0;
  int to = 7;
  int size = (to - from) + 1;

  memcpy(tempStage, stage, sizeof(stage));

  for(int i = from; i < size; i++) {
    stage[i] = tempStage[((i-1)%size+size)%size];
  }

}

void seq::decShift() {

  int from = 0;
  int to = 7;
  int size = (to - from) + 1;

  memcpy(tempStage, stage, sizeof(stage));

  for(int i = from; i < size; i++) {
    stage[i] = tempStage[(i+1)%size];
  }

}


void seq::shuffle() {

  int from    = 0;
  int to      = 7;
  int size    = (to - from) + 1;
  int chance  = 2; // 1/chance of swapping a pair

  //random seed

  for(int i = from; i < size; i++) {
    if(random(chance)) {
      tempStage[0] = stage[i%size];
      stage[i%size] = stage[(i+1)%size];
      stage[(i+1)%size] = tempStage[0];
    }
  }

}


int seq::quantise(int note, int scale, int root) {

int diffDown = 0;
int diffUp = 0;

  if (scales[scale][((note-root)%12+12)%12]) {
    return note;
  } else {
    for (int i = 1; i < 12; i++) {
      if (scales[scale][(((note-i)-root)%12+12)%12]) {
        diffDown = i;
        break;
      }
    }
    for (int i = 1; i < 12; i++) {
      if (scales[scale][(((note+i)-root)%12+12)%12]) {
        diffUp = i;
        break;
      }
    }
    if (diffDown <= diffUp) {
      return note-diffDown;
    } else {
      return note+diffUp;
    }
  }

  return -1;

}

void seq::updateAllPitches() {

  for (int i = 0; i < set.stages + 1; i++) {
    stage[i].pitchDAC = calcPitchDAC(i);
  }

}

int seq::limitNum(int val, int min, int max) {
  if (val >= min && val <= max) {
    return val;
  } else {
    return val < min ? min : max;
  }
}
