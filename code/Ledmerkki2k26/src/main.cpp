#include <Arduino.h>
#include <FastLED.h>
#include "header.h"

//comment out if button 2 (brightness button) not connected or want to test without always unplugging programming header
//no need to touch other code as the preprocessor will parse all button2 code out
#define BUTTON_BRG

#define LED_PIN 8
#define NUM_LEDS 45
#define BRIGHTNESS 25
#define BUTTON1 2

#ifdef BUTTON_BRG
  #define BUTTON2 13
#endif

typedef enum {
  FIXED,
  SLOW_CHANGE,
  FAST_CHANGE  //pride mode
} color_state_t;

typedef enum {
  WAVES2D,
  RIPPLE,
  PENDULUMWAVE,
  TRAIL,
} animation_t;

typedef enum {
  LOW_BRG,
  MEDIUM_BRG,
  HIGH_BRG,
  ULTRA_BRG,
  ZANI_BRG    //"Saako lisää kirkkautta?" -Zäni
} brg_state_t;

//(x, y) coordinates for each led, roughly from (0,0) to (128, 256)
//middle point being the 23rd led (76, 129)
uint8_t coords[45][2] = {
  { 73, 111 },
  { 70, 96 },
  { 68, 81 },
  { 65, 66 },
  { 64, 52 },
  { 61, 36 },
  { 56, 20 },
  { 56, 5 },
  { 67, 18 },
  { 74, 30 },
  { 84, 43 },
  { 93, 54 },
  { 101, 67 },
  { 111, 78 },
  { 120, 90 },
  { 128, 104 },
  { 138, 116 },
  { 147, 128 },
  { 132, 129 },
  { 116, 128 },
  { 104, 129 },
  { 90, 129 },
  { 76, 129 },
  { 62, 129 },
  { 49, 129 },
  { 33, 128 },
  { 18, 128 },
  { 4, 128 },
  { 14, 140 },
  { 22, 153 },
  { 32, 165 },
  { 40, 177 },
  { 50, 190 },
  { 59, 202 },
  { 68, 214 },
  { 77, 226 },
  { 84, 239 },
  { 96, 251 },
  { 94, 235 },
  { 91, 221 },
  { 89, 206 },
  { 85, 191 },
  { 83, 175 },
  { 81, 160 },
  { 79, 146 }
};

//each number represens the sine of the distance of the led coordinates from the middle led
uint8_t radii[NUM_LEDS] = {18,34,49,64,78,94,111,126,111,99,86,77,67,62,59,58,63,71,56,40,28,14,0,14,27,43,58,72,63,59,57,60,66,75,85,97,110,124,108,93,78,63,47,31,17};

uint8_t curBrg = 0;
brg_state_t brgstate = LOW_BRG;

CRGB leds[NUM_LEDS];

static uint16_t hue = 0;

uint32_t accums[NUM_LEDS];     // used in pendulum wave effect to accumulate sum, to know when to blink a led...
uint16_t led_state[NUM_LEDS];  // used in pendulum wave effect to know which direction the current led should be fading...

uint32_t lastAnimationRefresh = 0;
uint32_t lastButtonPress = 0;
uint32_t lastMillis = 0;

uint32_t tick = 0;
uint32_t t = 0;
uint8_t buttonHeld = 0;
color_state_t colorMode = FIXED;
uint8_t brightness = 25;

//trail helpers
uint32_t lastAnimMillis = 0;
uint8_t index = 0;

int phpos = 0;

const uint8_t con = 255 / NUM_LEDS;
const uint16_t speed = 30;
int phaseMiddle;
animation_t animation = WAVES2D;

const uint8_t debounceDelay = 50;

void setup() {
  pinMode(BUTTON1, INPUT);
#ifdef BUTTON_BRG
    pinMode(BUTTON2, INPUT);
#endif
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(brightness);
  FastLED.setDither(1);
  fluorescentStartup();
  FastLED.delay(2000);
  FastLED.setBrightness(0);
  for (int i = 0; i < NUM_LEDS; i++) {
    accums[i] = 0;
    led_state[i] = 0;
  }
}

void loop() {

  //poll button
  if(digitalRead(BUTTON1) == LOW && millis() - lastButtonPress >= debounceDelay){
    lastButtonPress = millis();
    lastMillis = millis();
    //fade leds to black, clear variables
    fadeBrightnessDown(2);
    clearVars();
    FastLED.delay(100);
    
    //handle long button press -> change color mode and play animation of blue leds advancing strip
    t = 0;
    buttonHeld = 0;
    while(digitalRead(BUTTON1) == LOW){
      FastLED.setBrightness(brightness);
      leds[t] = CRGB(0, 0, 100); //in the future change color to represent next mode?
      FastLED.delay(25);
      t++;
      buttonHeld++;
      if(buttonHeld == 45){
        advanceColorMode();
        break;
      }
    }
    //if button long pressed, fade leds to black again
    if(FastLED.getBrightness() != 0){
      fadeBrightnessDown(2);
    }
    //if button not long pressed, advance animation by one
    else{
      advanceAnimationMode();
    }
  }

#ifdef BUTTON_BRG
  if(digitalRead(BUTTON2) == LOW && millis() - lastButtonPress >= debounceDelay * 10){
    lastButtonPress = millis();
    switch(brgstate){
      case(LOW_BRG):
        brightness = 30;
        FastLED.setBrightness(brightness);
        brgstate = MEDIUM_BRG;
        break;
      case(MEDIUM_BRG):
        brightness = 60;          
        FastLED.setBrightness(brightness);
        brgstate = HIGH_BRG;
        break;
      case(HIGH_BRG):
        brightness = 90;
        FastLED.setBrightness(brightness);
        brgstate = ULTRA_BRG;
        break;
      case(ULTRA_BRG):
        brightness = 120;
        FastLED.setBrightness(brightness);
        brgstate = ZANI_BRG;
        break;
      case(ZANI_BRG):
        brightness = 200;
        FastLED.setBrightness(brightness);
        brgstate = LOW_BRG;
        break;
    }
  }
#endif

  //every n seconds switch animation
  //n for 1 cycle of pendulumWave animation (79500 ms with delay(5) !!HALFWAY,, 102000ms with 2ms delay, full cycle)
  if(millis() - lastMillis >= 102000){
    lastMillis = millis();
    advanceAnimationMode();
    clearVars();
    fadeBrightnessDown(4);
    FastLED.delay(500);
  }

  //choose animation function, all are non blocking
  switch(animation){
    case(0):
      diagonalwaves(colorMode);
      break;
    case(1):
      ripple(colorMode);
      break;
    case(2):
      pendulumWave(colorMode);
      break;
    case(3):
      trail(colorMode, 30, 6);
      break;
  }
  
}

//helper to advance color mode
void advanceAnimationMode(){
  switch(animation){
    case(WAVES2D):
      animation = RIPPLE;
      break;
    case(RIPPLE):
      animation = PENDULUMWAVE;
      break;
    case(PENDULUMWAVE):
      animation = TRAIL;
      break;
    case(TRAIL):
      animation = WAVES2D;
      break;
  }
}

//helper to advance color mode
void advanceColorMode(){
  switch(colorMode){
    case(FIXED):
      colorMode = SLOW_CHANGE;
      break;
    case(SLOW_CHANGE):
      colorMode = FAST_CHANGE;
      break;
    case(FAST_CHANGE):
      colorMode = FIXED;
      break;
  }
}

//helper function to clear vars in between animastions
void clearVars(){
  for (int i = 0; i < NUM_LEDS; i++) {
    accums[i] = 0;
    led_state[i] = 0;
  }
}

//fade to black, for switching animations smoothly
//even though the animation wont update during the 200ms that we fade, it wont matter as is not visible
//also blocks for BRIGHTNESS * 10ms... a non blocking solution would be better....
void fadeBrightnessDown(int delayms){
  while(FastLED.getBrightness() > 0 ){
    FastLED.setBrightness(FastLED.getBrightness() - 1);
    FastLED.delay(delayms);
  }
  FastLED.clear();
}


inline void fadeBrightnessUp(){
  if (FastLED.getBrightness() < brightness) {
    if (millis() - lastAnimationRefresh > 5) {
      lastAnimationRefresh = millis();
      FastLED.setBrightness(FastLED.getBrightness() + 1);
    }
  }
}

void trail(uint8_t color, uint16_t advancems, uint8_t width){
  tick = (millis() & (65535)) / 8;
  t = millis();
  CHSV c;
  fadeBrightnessUp();

  //every advancems ms increment counter and light up a led
  if(t - lastAnimMillis >= advancems){
    //if 1 less than last index, increment
    index = (index >= NUM_LEDS - 1) ? 0 : index + 1;
    switch(color){
      
      case 0:
        c = CHSV(160, 255, 255);
        break;
      case 1:
        c = CHSV(120 + (tick / 16), 255, 255);
        break;
      case 2:
        c = CHSV(tick, 255, 255);
        break;
    }
    //draw the leds
    if(index + width > NUM_LEDS){//wrap if needed, split into 2 calls
      fill_solid(&leds[index], (NUM_LEDS - index), c); //fill whats left on the upper end of array
      fill_solid(&leds[0], width - (NUM_LEDS - index), c); // fill the rest of width
    }
    else{
      fill_solid(&leds[index], width, c);
    }
    fadeToBlackBy(leds, NUM_LEDS, 20);
    FastLED.show();
    lastAnimMillis = t;
  }

}

//non blocking and timing is millis() bound, so does time between function calls will not affect speed
void diagonalwaves(uint8_t color){
  tick = (millis() & (65535)) / 32;
  t = millis();
  uint8_t phase;
  fadeBrightnessUp();

  for (int i = 0; i < NUM_LEDS; i++) {
    //magic values
    if(color == 2){
      phase = (sin16(- t * 20U + ((coords[i][0] - 3 *coords[i][1]) * (30))) + 32768) >> 8;
      phase = (phase < 5) ? 5 : phase;
    }
    else{
      phase = (sin16(- t * speed + ((coords[i][0] - 3 *coords[i][1]) * (110))) + 32768) >> 8;
      phase = (phase < 5) ? 5 : phase;
    }

    switch(color){
      case 0:
        leds[i] = CHSV(160, 255, phase);
        break;
      case 1:
        leds[i] = CHSV(120 + (tick / 8), 255, phase);
        break;
      case 2:
        leds[i] = CHSV(phase, 255, 255);
        break;
    }
  }
  FastLED.show();
}

//non blocking and timing is millis() bound, so does time between function calls will not affect speed
void ripple(uint8_t color){
  tick = (millis() & (65535)) / 32;
  t = millis();
  uint8_t phase;
  fadeBrightnessUp();


  for (int i = 0; i < NUM_LEDS; i++) {
    if(color == 2){
      phase = (sin16(-t * (speed / 2) + (radii[i] * (100))) + 32768) >> 8;
      phase = (phase < 5) ? 5 : phase;
    }
    else{
      phase = (sin16(-t * speed + (radii[i] * (500))) + 32768) >> 8;
      phase = (phase < 5) ? 5 : phase;
    }

    switch(color){
      case 0:
        leds[i] = CHSV(160, 255, phase);
        break;
      case 1:
        leds[i] = CHSV(120 + (tick / 8), 255, phase);
        break;
      case 2:
        leds[i] = CHSV(phase, 255, 255);
        break;
    //sin8(con*(i+tick))
    }
  }

  FastLED.show();
}

//timing is NOT millis() bound
void pendulumWave(uint8_t color) {
  tick = (millis() & (65535)) / 32;

  //fade in brightness
  if (FastLED.getBrightness() < brightness) {
    if (millis() - lastAnimationRefresh > 20) {
      lastAnimationRefresh = millis();
      FastLED.setBrightness(FastLED.getBrightness() + 1);
    }
  }

  //the actual animation logic
  for (int i = 0; i < NUM_LEDS; i++) {  //go through all the leds
    accums[i] += 88 - (i);               //increment the corresponding accumulator different value per led
    if (accums[i] >= 16384) {//16384
      accums[i] -= 16384;
      led_state[i] = 4;  // start the cycle
      hue = 170;
    }

    //if brightness cycle has not finished and is ongoing, increment brightness
    if (led_state[i] > 0) {
      led_state[i] += 4;
    }
    //if brightness cycle has finished, zero brightness
    if (led_state[i] > 510) {
      led_state[i] = 0;
    }
    uint16_t s = led_state[i];
    //calculate brightess
    uint8_t brg = (s > 255) ? 510 - s : s;
    //blue, second half fade to yellow (roughly 170 -> 35)

    //leds[i] = CHSV(120 + (tick / 8), 255, brg); //pride mode: brg = 255, hue = (s / 2), blue to yellow: ((s > 230) ? 170 : 35)
    if(color == 0){
      leds[i] = CHSV(160, 255, brg);
    }
    else if(color == 1){
      leds[i] = CHSV(120 + (tick / 8), 255, brg);
    }
    else{
      leds[i] = CHSV((s / 2), 255, 255);
    }
  
  }

  FastLED.show();
  FastLED.delay(2);
}


/*
A 1 dimensional sinewave
non blocking and timing is millis() bound, so does time between function calls will not affect speed
*/
void rgbSinewave() {
  tick = (millis() & (65535)) / 32;
  t = millis();

  fadeBrightnessUp();


  for (int i = 0; i <= NUM_LEDS; i++) {
    //problem: the middle led needs to be lit when going over it horizontally and vertically...
    //check if the middle led is brighter horizontally or vertically, and light it up the way it is brighter
    uint8_t phase = 128 + (sin16(-t * speed + (i * (65535 / (NUM_LEDS + 1)))) >> 8);
    phase = (phase < 5) ? 5 : phase;
    if (i == NUM_LEDS) {
      if (phase >= phaseMiddle) {
        leds[22] = CHSV(120 + (tick / 8), 255, phase);
      } else {
        continue;
      }
    } else {
      //120 magic value to get blue color at startup, add tick/ 8 to slowly increment hue
      leds[i] = CHSV(120 + (tick / 8), 255, phase);
      //sin8(con*(i+tick))
    }
    if (i == 22) {
      phaseMiddle = phase;
    }
  }

  FastLED.show();
}

void fluorescentStartup() {
  FastLED.setBrightness(25);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.delay(100);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.delay(700);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.delay(100);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.delay(50);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.delay(100);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.delay(50);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.delay(100);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.delay(50);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.delay(400);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.delay(100);
  fill_solid(leds, NUM_LEDS, CRGB::DarkGoldenrod);
  FastLED.setBrightness(50);
  for (int i = 0; i <= 255; i++) {
    int v = 255 - i;
    fill_solid(leds, NUM_LEDS,
               CRGB(
                 ((uint16_t)184 * v) / 255,
                 ((uint16_t)134 * v) / 255,
                 ((uint16_t)11 * v) / 255));
    FastLED.delay(((i < 200) ? 12 : 3));
  }
  FastLED.setBrightness(brightness);
}

/*
//decaymaxx, ei hyvä
    if(millis() - lastMillis >= 7){
      lastMillis = millis();
      // Fade the existing trail
      for(int i = 0; i < NUM_LEDS; i++){
        leds[i] -= CHSV(0, 0, random(20));;
        //fadeToBlackBy(leds[i], NUM_LEDS, 5 + random(15));
      }
      
      
      phpos = ((position / 6 == NUM_LEDS) ? 22 : position / 6); 
      leds[phpos] = CHSV(hue / 4, 255, 255);

      FastLED.show();

      position++;
      if (position > NUM_LEDS * 6)
          position = 0;

      hue += 1;
      if(hue >= 1024){
          hue -= 1024;
      }
    }
    */

