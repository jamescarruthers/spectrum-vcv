/*
   display.cpp - everything to do with display output
   Created by James Carruthers, April 12, 2015.
 */

#include "display.h"
#include "seq.h"

#define NUM_LEDS 64
CRGB leds[NUM_LEDS];
CRGB tempLeds[NUM_LEDS];
CRGB ledsBlank[NUM_LEDS];
CRGB LEDstages[8];
CRGB LEDmode[8];
CRGB ledsvalue[8];
CRGB LEDblank[8];
CRGB LEDwhite[8];

void seq::displaySetup() {

  FastLED.addLeds<APA102, 7, 14>(leds, NUM_LEDS);
  set_max_power_in_volts_and_milliamps(5, 500);
  LEDS.setBrightness(20);


  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = CRGB::Black;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    ledsBlank[i] = CRGB::Black;
  }

  for (int i = 0; i < 8; i++) {
    LEDstages[i] = CRGB::Black;
    LEDmode[i] = CRGB::Black;
    leds[i] = CRGB::Black;
    LEDblank[i] = CRGB::Black;
    LEDwhite[i] = CRGB::White;
  }

  updateDisplay();

}

void seq::updateDisplay() {

  if (!edit.view) {
    drawMenu();
  } else {
    drawEditor();
  }

  outputDisplay();

}

void seq::outputDisplay() {

  //reorder LEDs for serpentine layout

  for (int x = 0; x < NUM_LEDS; x++) {
    tempLeds[x] = leds[ledOrder[x]];
  }

  memcpy(leds, tempLeds, sizeof(leds));

  show_at_max_brightness_for_power();

}


void seq::clearDisplay() {
  memcpy(leds, ledsBlank, sizeof(leds));
}


void seq::drawBitmap(const byte icon[8], int xPos, int yPos, CRGB colour) {

  for (int x = 7; x >=0; x--) {
    for (int y = 7; y >=0 ; y--) {
      if (bitRead(icon[x], 7-y)) {
        leds[(x+yPos)+(y+xPos)*8] = colour;
      }
    }
  }

}

void seq::drawChar(const byte character[6], int xPos, int yPos, CRGB colour) {

  int c = 0;
  for (int x = 0; x < 6; x++) {
    for (int y = 0; y < 8; y++) {
      if (bitRead(character[x], 7-y)) {
	       leds[(x+xPos)+(y+yPos)*8] = colour;
      }
      c++;
    }
  }

}

void seq::drawChars(char c, int xPos, int yPos, CRGB colour) {

  for (int x = 7; x >=0; x--) {
    for (int y = 7; y >=0 ; y--) {
      if (bitRead(zxChars[c - 32][x], 7-y)) {
        leds[(x+yPos)+(y+xPos)*8] = colour;
      }
    }
  }

}

void seq::drawMenu() {

  clearDisplay();

  int fader = cubicwave8(animFrame*20) + 100;
  if (fader > 255) fader = 255;
  CRGB mode = CHSV(0, 0, fader);

  //if ((animFrame/4) % 2) {
  //  mode = CRGB::Grey;
  //}

  if (set.gateOnOff) leds[set.stage*8] = CRGB::Grey;

  switch (edit.mode) {
  case 0:       //pitch
    drawBitmap(iconPitch, 0, 0, CRGB::Purple);
    leds[1] = mode;
    break;
  case 1:       //pulses
    drawBitmap(iconPulses, 0, 0, CRGB::Red);
    leds[2] = mode;
    break;
  case 2:       //mode
    drawBitmap(iconPulses, 0, 0, CRGB::Red);
    drawBitmap(iconPulsesMode, 0, 0, CRGB::DarkRed);
    leds[3] = mode;
    break;
  case 3:       //length
    drawBitmap(iconGateLen, 0, 0, CRGB::Green);
    leds[4] = mode;
    break;
  case 4:       //slide
    drawBitmap(iconSlide, 0, 0, CRGB::Yellow);
    leds[5] = mode;
    break;
  case 5:       //ratchet
    drawBitmap(iconRatchet, 0, 0, CRGB::Red);
    leds[6] = mode;
    break;
  case 6:       //ratchet mode
    drawBitmap(iconPulsesMode, 0, 0, CRGB::DarkRed);
    drawBitmap(iconRatchet, 0, 0, CRGB::Red);
    leds[7] = mode;
    break;
  case 7:       //uPitch
    drawBitmap(iconuPitch, 0, 0, CRGB::Purple);
    leds[15] = mode;
    break;
  case 8:       //jump back
    drawBitmap(iconJumpBack, 0, 0, CRGB::Red);
    leds[23] = mode;
    break;
  case 9:       //jump loop
    drawBitmap(iconJumpLoop, 0, 0, CRGB::Red);
    leds[31] = mode;
    break;
  case 10:    //envelope
    drawBitmap(iconEnvelope, 0, 0, CRGB::Green);
    leds[39] = mode;
    break;
  case 11:
    drawBitmap(iconGate, 0, 0, CRGB::DarkBlue);
    leds[47] = mode;
    break;
  case 12:
    leds[55] = mode;
    break;
  case 13:       //scale
    drawBitmap(iconScale, 0, 0, CRGB::White);
    leds[63] = mode;
    break;
  case 14:       //key
    drawBitmap(iconKey, 0, 0, CRGB::White);
    leds[62] = mode;
    break;
  case 15:  //bpm
    drawBitmap(iconClock, 0, 0, CRGB::White);
    leds[61] = mode;
    break;
  case 16:       //shift - rotate
    drawBitmap(iconRotate, 0, 0, CRGB::White);
    leds[60] = mode;
    break;
  case 17:  //Length
    drawBitmap(iconGateLen, 0, 0, CRGB::White);
    leds[59] = mode;
    break;
  case 18:  //Mode
    drawBitmap(iconPlayMode, 0, 0, CRGB::White);
    leds[58] = mode;
    break;
  case 19:  //Play
    leds[57] = mode;
    drawPlayStop();
    break;
  }

}

void seq::drawEditor() {

  clearDisplay();

  switch (edit.mode) {
  case 0:       //pitch
    drawPitch();
    drawPlayLen();
    drawEditCursor();
    break;
  case 1:       //pulses
    drawPulsesMode();
    drawEditCursor();
    break;
  case 2:       //mode
    drawPulsesMode();
    drawEditCursor();
    break;
  case 3:       //gate length
    drawGateLen();
    drawEditCursor();
    break;
  case 4:       //slide
    drawSlide();
    drawEditCursor();
    break;
  case 5:       //ratchet
    drawRatchet();
    drawEditCursor();
    break;
  case 6:
    //ratchet mode
    drawRatchetMode();
    drawEditCursor();
    break;
  case 7:
    drawuPitch();
    drawEditCursor();
    break;
  case 8:
    drawJumpBack();
    drawEditCursor();
    break;
  case 9:
    drawLoopBack();
    drawEditCursor();
    break;
  case 10:
    drawEnvelope();
    drawEditCursor();
    break;
  case 11:
    drawAuxOut();
    drawEditCursor();
    break;
  case 12:

    break;
  case 13:
    drawScale();
    break;
  case 14:
    drawKey();
    break;
  case 15:
    drawBPM();
    break;
  case 16: //rotate
    drawPitch();
    drawPlayLen();
    break;
  case 17: //length
    drawPitch();
    drawPlayLen();
    break;
  case 18:
    drawPlayMode();
    break;
  case 19:

    break;
  }

}

void seq::drawPitch() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB oct = CRGB::Purple;
  oct.fadeLightBy(220);
  CRGB note = CRGB::Purple;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      note.maximizeBrightness();
    }

    int octave = (stage[o].pitch / 12) - 1;
    if (octave >= 0 && octave <= 7) { leds[(7-octave)+offset] = oct; }

    switch (stage[o].pitch % 12) {
    case 0: //C
      leds[7+offset] = note;
      break;
    case 1: //C#
      leds[7+offset] = note;
      leds[6+offset] = note;
      break;
    case 2: //D
      leds[6+offset] = note;
      break;
    case 3: //D#
      leds[6+offset] = note;
      leds[5+offset] = note;
      break;
    case 4: //E
      leds[5+offset] = note;
      break;
    case 5: //F
      leds[4+offset] = note;
      break;
    case 6: //F#
      leds[4+offset] = note;
      leds[3+offset] = note;
      break;
    case 7: //G
      leds[3+offset] = note;
      break;
    case 8: //G#
      leds[3+offset] = note;
      leds[2+offset] = note;
      break;
    case 9: //A
      leds[2+offset] = note;
      break;
    case 10://A#
      leds[2+offset] = note;
      leds[1+offset] = note;
      break;
    case 11://B
      leds[1+offset] = note;
      break;

    }

    if (o == set.stage) {
      note = CRGB::Purple;
    }

  }

}

void seq::drawPulses() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::DarkRed;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    int steps = stage[o].steps % 8;

    for (int i = 0; i < steps + 1; i++) {
      leds[7-i+offset] = main;
    }

    int steps8 = stage[o].steps / 8;

    if (steps8) {
      CRGB brightTemp = main;
      brightTemp.maximizeBrightness();
      leds[7-steps8+offset] = brightTemp;
    }

    //highlight the current editing step
    if (o == set.stage && set.gateOnOff) {
        leds[7-(set.step%8)+offset] = CRGB::Red;
    }

  }

}

void seq::drawPulsesMode() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB pri = CRGB::DarkRed;
  CRGB sec = CRGB::Teal;
  int bright = 40;
  //darkMain.fadeLightBy(200);

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    if (stage[o].stepdiv > 0) {
      for (int i = 0; i < (stage[o].steps+1); i++) {
        if (i < stage[o].stepdiv * floor((stage[o].steps+1) / stage[o].stepdiv)) {    //floor(steps/stepdiv) = number of long pulses
          if (set.stage == o && floor(i/stage[o].stepdiv) == floor(set.step/stage[o].stepdiv) && set.gateOnOff) {
              pri.maximizeBrightness();
              sec.maximizeBrightness();
          }
          if (int(floor(i / stage[o].stepdiv))%2) {
            leds[7+offset-i] = sec;
        	} else {
            leds[7+offset-i] = pri;
        	}
          pri = CRGB::DarkRed;
          sec = CRGB::Teal;
        } else {
          if (set.stage == o && i == set.step && set.gateOnOff) {
            pri.maximizeBrightness();
            sec.maximizeBrightness();
          }
          if (int(floor((stage[o].steps+1)/stage[o].stepdiv))%2) {
            //odd number of long pulses
            if ((stage[o].stepdiv+i)%2) {
              leds[7+offset-i] = pri;
            } else {
              leds[7+offset-i] = sec;
            }
          } else {
            //even number of long pulses
            if (i%2) {
              leds[7+offset-i] = sec;
            } else {
              leds[7+offset-i] = pri;
            }
          }
          pri = CRGB::DarkRed;
          sec = CRGB::Teal;
        }
      }

    } else {
      switch(stage[o].stepdiv) {
      case 0:                   //singe first
        leds[7+offset] = pri;
      	break;
      case -1:                   //single last
      	leds[7+offset-stage[o].steps] = pri;
      	break;
      case -2:                   //hold
        for (int i = 0; i < (stage[o].steps+1); i++) {
          leds[7+offset-i] = pri;
        }
      	break;
      case -3:                   //rest
      for (int i = 0; i < (stage[o].steps+1); i++) {
        leds[7+offset-i] = CRGB::Black;
      }
      break;
      }
    }
  }

}

void seq::drawGateLen() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::DarkGreen;
  CRGB sec = CRGB::White;
  sec.fadeLightBy(230);

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    //IF CV
    for (int i = 0; i < stage[o].gateLenLast; i++) {
      leds[7-i+offset] = sec;
    }

    for (int i = 0; i < stage[o].gateLen; i++) {
      leds[7-i+offset] += main;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::DarkGreen;
    }

  }

}

void seq::drawSlide() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::Gold;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Yellow;
    }

    for (int i = 0; i < stage[o].slide; i++) {
      leds[7-i+offset] = main;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Gold;
    }

  }

}

void seq::drawRatchet() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::DarkRed;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    for (int i = 0; i < stage[o].ratchet; i++) {
      leds[7-i+offset] = main;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::DarkRed;
    }

  }

}


void seq::drawRatchetMode() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::DarkRed;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    switch (stage[o].ratchetMode) {
      case 0:
        for (int i = 0; i < stage[o].steps; i++) {
          leds[i+offset] = main;
        }
        break;
      case 1:
        for (int i = 0; i < stage[o].steps; i++) {
          if (i % 2 != 1) {
            leds[i+offset] = main;
          }
        }
        break;
      case 2:
      for (int i = 0; i < stage[o].steps; i++) {
        if (i % 2) {
          leds[i+offset] = main;
        }
      }
        break;
      case 3:
        leds[offset] = main;
        break;
      case 4:
        leds[offset+stage[o].steps] = main;
        break;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::DarkRed;
    }

  }

}

void seq::drawuPitch() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::Purple;
  CRGB sec = CRGB::Purple;
  sec.fadeLightBy(220);

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
      sec = CRGB::Purple;
      sec.fadeLightBy(100);
      }

    if (stage[o].uPitch == 0) leds[3+offset] = leds[4+offset] = sec;

    if (stage[o].uPitch > 0) {
      for (int i = 0; i < abs(stage[o].uPitch); i++) {
        leds[3-i+offset] = main;
      }
    }

    if (stage[o].uPitch < 0) {
      for (int i = 0; i < abs(stage[o].uPitch); i++) {
        leds[4+i+offset] = main;
      }
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Purple;
      sec = CRGB::Purple;
      sec.fadeLightBy(220);
    }

  }

}

void seq::drawJumpBack() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::Red;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    for (int i = 0; i < stage[o].jumpback; i++) {
      leds[7-i+offset] = main;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Red;
    }

  }

}


void seq::drawLoopBack() {

  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::Red;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    for (int i = 0; i < stage[o].loopback; i++) {
      leds[7-i+offset] = main;
    }

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Red;
    }

  }

}

void seq::drawEnvelope() {
  CRGB currStage = CRGB::White;
  currStage.fadeLightBy(220);
  CRGB main = CRGB::Green;
  CRGB temp;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    //use a temp CRGB when fadeLightBy
    switch (stage[o].gateStyle) {
      case 0:
        for (int i = 0; i < 8; i++) {
          leds[i+offset] = main;
        }
        break;
      case 1:
        temp = main;
        for (int i = 0; i < 8; i++) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
        }
        break;
      case 2:
        temp = main;
        for (int i = 7; i >= 0; i--) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
        }
        break;
      case 3:
        temp = main;
        for (int i = 3; i >= 0; i--) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
        }
        temp = main;
        for (int i = 4; i < 8; i++) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
        }
        break;
      case 4:
        temp = main;
        for (int i = 0; i < 4; i++) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
    		}
    		temp = main;
    		for (int i = 7; i >= 4; i--) {
          leds[i+offset] = temp;
          temp.fadeLightBy(60);
    		}
        break;
        case 5:
          temp = main;
          for (int i = 1; i < 7; i++) {
            leds[i+offset] = temp;
            temp.fadeLightBy(80);
          }
          break;
        case 6:
          temp = main;
          for (int i = 6; i >= 1; i--) {
            leds[i+offset] = temp;
            temp.fadeLightBy(80);
          }
          break;
    }

    leds[offset+stage[o].gateStyle] += CHSV(0, 0, 100);

    if (o == set.stage && set.gateOnOff) {
      main = CRGB::Green;
    }

  }

}


void seq::drawKey() {

  CRGB pri = CRGB::White;
  CRGB sec = CRGB::Grey;

  int noteX   = 1;
  int noteY   = 0;
  int sharpX  = 2;
  int sharpY  = 3;

  switch (set.key) {
  case 0:
    drawChar(charCnormal, noteX, noteY, pri);
    break;
  case 1:
    drawChar(charCnormal, noteX, noteY, pri);
    drawChar(sharp, sharpX, sharpY, sec);
    break;
  case 2:
    drawChar(charDnormal, noteX, noteY, pri);
    break;
  case 3:
    drawChar(charDnormal, noteX, noteY, pri);
    drawChar(sharp, sharpX, sharpY, sec);
    break;
  case 4:
    drawChar(charEnormal, noteX, noteY, pri);
    break;
  case 5:
    drawChar(charFnormal, noteX, noteY, pri);
    break;
  case 6:
    drawChar(charFnormal, noteX, noteY, pri);
    drawChar(sharp, sharpX, sharpY, sec);
    break;
  case 7:
    drawChar(charGnormal, noteX, noteY, pri);
    break;
  case 8:
    drawChar(charGnormal, noteX, noteY, pri);
    drawChar(sharp, sharpX, sharpY, sec);
    break;
  case 9:
    drawChar(charAnormal, noteX, noteY, pri);
    break;
  case 10:
    drawChar(charAnormal, noteX, noteY, pri);
    drawChar(sharp, sharpX, sharpY, sec);
    break;
  case 11:
    drawChar(charBnormal, noteX, noteY, pri);
    break;

  }

}

void seq::drawBPM() {

  if (set.gateOnOff) leds[set.stage*8] = CRGB::Grey;

  if (set.realbpm) {
    int unit = set.realbpm % 10;
    int tens = floor(int(set.realbpm / 10) % 10);
    int huns = floor(int(set.realbpm / 100) % 100) ;

    drawBitmap(smNums[unit], 5, 3, CRGB::Grey);
    drawBitmap(smNums[tens], 1, 3, CRGB::Grey);

    if (huns > 0) leds[9] = CRGB::Grey;
    if (huns > 1) leds[17] = CRGB::Grey;
    if (huns > 2) leds[25] = CRGB::Grey;
    if (huns > 3) leds[33] = CRGB::Grey;
    if (huns > 4) leds[41] = CRGB::Grey;
    if (huns > 5) leds[49] = CRGB::Grey;
    if (huns > 6) leds[57] = CRGB::Grey;
  } else {
    drawBitmap(iconCLK, 0, 0, CRGB::Grey);
  }

}

void seq::drawScale() {

  char c = scalesName[set.scale][(animFrame/6) % strlen(scalesName[set.scale])];
  drawChars(c, 0, 0, CRGB::White);

  leds[set.scale % 8] = leds[56 + (set.scale % 8)] = CHSV(30*(set.scale/8), 255, 255);


}

void seq::drawPlayStop() {
  switch(set.play) {
    case 0:
      drawBitmap(iconPlay, 0, 0, CRGB::White);
      break;
    case 1:
      drawBitmap(iconPause, 0, 0, CRGB::White);
      break;
  }
}

void seq::drawPlayLen() {

  for (int i = ((set.length+1)*8); i < 64; i++) {
    leds[i].fadeLightBy(200);
  }

}

void seq::drawEditCursor() {

  for (int i = (edit.stage * 8); i < (edit.stage * 8) + 8; i++) {
    leds[i] += CHSV(0, 0, 100);
  }

}

void seq::drawPlayMode() {

  if (set.gateOnOff) leds[set.stage*8] = CRGB::Grey;

  drawBitmap(playModes[set.masterPlayMode], 0, 0, CRGB::White);

}

void seq::drawAuxOut() {

  CRGB main = CRGB::DarkBlue;

  for (int o = 0; o < 8; o++) {

    int offset = o * 8;

    //highlight the current playing step
    if (o == set.stage && set.gateOnOff) {
      main.maximizeBrightness();
    }

    //use a temp CRGB when fadeLightBy
    switch (stage[o].aux) {
      case 0:
        //draw nothing
        break;

      case 1:
        for (int i = 0; i < 4; i++) {
          leds[i+offset] = main;
        }
        break;

      case 2:
        for (int i = 4; i < 8; i++) {
          leds[i+offset] = main;
        }
        break;

      case 3:
        for (int i = 0; i < 8; i++) {
          leds[i+offset] = main;
        }
        break;
    }

        if (o == set.stage && set.gateOnOff) {
          main = CRGB::DarkBlue;
        }

        }

      }
