/*
  D1 mini ESP8266 — LDR Color Checker (WS2812)

  Description:
  - Flashes a single WS2812 LED (white, red, green, blue) at a surface
  - Reads reflected light with an LDR on A0
  - Converts those four readings into an RGB estimate (0..255)
  - Names the color (24-ish labels) and shows it on a 128x64 SSD1306 OLED
  - Prints a clean debug line to Serial with everything needed to tune thresholds

  Hardware:
    • Board: LOLIN(WEMOS) D1 mini (ESP8266)
    • WS2812: 1 pixel on D4 (GPIO2)
    • LDR: voltage divider to A0 (10k to GND, LDR to 3V3), optional small cap to smooth noise
    • OLED: SSD1306 128x64 I2C at 0x3C (SDA=D2, SCL=D1)
    • Button: momentary to GND on D3, use INPUT_PULLUP

  Libraries:
    Adafruit_NeoPixel, Adafruit_GFX, Adafruit_SSD1306

  Notes:
  - The LDR sees intensity, not color. By lighting with R, G, B separately and comparing to white,
    we estimate a color “signature.”
  - LDRs are stronger in red, weaker in blue. LED brightness per channel is tuned below.
  - The code takes three readings per color and uses the median to reduce noise.

  Tuning:
    • SENS_PCT   — overall LED drive (40–150)
    • WHITE_*    — thresholds for “white” detection
    • NEUTRAL / BROWN / TAN thresholds — adjust in the “Helpers for naming” section

  Serial output columns:
    Red  Green  Blue  Hue  Chroma  Name
*/

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>

#define PIN_NEOPIXEL D4
#define BUTTON_PIN   D3
#define OLED_ADDR    0x3C
#define SCREEN_W     128
#define SCREEN_H     64

// -------------------------------
// Adjustable parameters
// -------------------------------

const uint8_t SENS_PCT = 80; // overall LED brightness %

const uint16_t WHITE_WRAW_MIN = 960;
const uint8_t  WHITE_C8_MAX   = 32;
const uint8_t  WHITE_EASE     = 20;

static inline bool isWhite(uint16_t Wraw, uint8_t C8){
  return (Wraw >= WHITE_WRAW_MIN) && (C8 <= (WHITE_C8_MAX + WHITE_EASE));
}

// Base LED drive ratios
const uint8_t LED_R = 55;
const uint8_t LED_G = 140;
const uint8_t LED_B = 250;

const uint16_t SETTLE_W_MS   = 30;
const uint16_t SETTLE_RGB_MS = 30;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
Adafruit_NeoPixel  px(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

static uint8_t LED_RS, LED_GS, LED_BS;

// Basic helpers
static inline uint8_t clamp255(long v){ return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
static inline uint8_t scalePct(uint16_t base, uint8_t pct){
  uint32_t v = (uint32_t)base * pct + 50;
  v /= 100;
  if(v > 255) v = 255;
  return (uint8_t)v;
}
static inline void refreshScaled(){
  LED_RS = scalePct(LED_R, SENS_PCT);
  LED_GS = scalePct(LED_G, SENS_PCT);
  LED_BS = scalePct(LED_B, SENS_PCT);
}

// -------------------------------
// LED control
// -------------------------------
static inline void ledOff(){ px.setPixelColor(0, 0); px.show(); }
static inline void ledR(){ px.setPixelColor(0, px.Color(LED_RS, 0, 0)); px.show(); }
static inline void ledG(){ px.setPixelColor(0, px.Color(0, LED_GS, 0)); px.show(); }
static inline void ledB(){ px.setPixelColor(0, px.Color(0, 0, LED_BS)); px.show(); }
static inline void ledW(){ px.setPixelColor(0, px.Color(LED_RS, LED_GS, LED_BS)); px.show(); }

// -------------------------------
// Sampling helpers
// -------------------------------
static inline uint16_t sampleWith(void (*fn)(), uint16_t settle){
  fn();
  delay(settle);
  uint16_t v = analogRead(A0);
  ledOff();
  return v;
}

static inline uint16_t median3(uint16_t a, uint16_t b, uint16_t c){
  if(a > b){ uint16_t t=a; a=b; b=t; }
  if(b > c){ uint16_t t=b; b=c; c=t; }
  if(a > b){ uint16_t t=a; a=b; b=t; }
  return b;
}

static inline uint16_t readMedian3(void (*fn)(), uint16_t settle){
  uint16_t a = sampleWith(fn, settle);
  delay(3);
  uint16_t b = sampleWith(fn, settle);
  delay(3);
  uint16_t c = sampleWith(fn, settle);
  return median3(a,b,c);
}

static inline uint16_t readW(){ return readMedian3(ledW, SETTLE_W_MS); }
static inline uint16_t readR(){ return readMedian3(ledR, SETTLE_RGB_MS); }
static inline uint16_t readG(){ return readMedian3(ledG, SETTLE_RGB_MS); }
static inline uint16_t readB(){ return readMedian3(ledB, SETTLE_RGB_MS); }

void waitButtonPressRelease(){
  while(digitalRead(BUTTON_PIN) == HIGH) { delay(5); }
  delay(25);
  while(digitalRead(BUTTON_PIN) == LOW)  { delay(5); }
  delay(25);
}

// -------------------------------
// OLED display
// -------------------------------
static void oledShowRGBName(uint8_t R8, uint8_t G8, uint8_t B8, const String& name){
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  char rgb[32];
  snprintf(rgb, sizeof(rgb), "R%3u  G%3u  B%3u", R8, G8, B8);

  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(rgb, 0, 0, &x1, &y1, &w, &h);
  int16_t x = (SCREEN_W - w) / 2;
  display.setCursor(x, 0);
  display.print(rgb);

  int16_t headerBottom = h + 3;
  display.drawLine(0, headerBottom, SCREEN_W - 1, headerBottom, SSD1306_WHITE);

  String up = name; up.toUpperCase();
  int spaceIndex = up.indexOf(' ');
  bool twoWords = (spaceIndex > 0 && spaceIndex < ((int)up.length()-1));
  String word1 = up, word2 = "";
  if(twoWords){ word1 = up.substring(0, spaceIndex); word2 = up.substring(spaceIndex + 1); }

  uint8_t size = 2;
  if(twoWords){
    for(; size >= 1; --size){
      uint16_t wA, hA, wB, hB; int16_t xa, ya, xb, yb;
      display.setTextSize(size);
      display.getTextBounds(word1.c_str(), 0, 0, &xa, &ya, &wA, &hA);
      display.getTextBounds(word2.c_str(), 0, 0, &xb, &yb, &wB, &hB);
      if(max(wA, wB) <= SCREEN_W) break;
    }
  }else{
    for(; size >= 1; --size){
      uint16_t wA, hA; int16_t xa, ya;
      display.setTextSize(size);
      display.getTextBounds(up.c_str(), 0, 0, &xa, &ya, &wA, &hA);
      if(wA <= SCREEN_W) break;
    }
  }

  int16_t yStart = headerBottom + 6;
  display.setTextSize(size);

  if(twoWords){
    display.getTextBounds(word1.c_str(), 0, 0, &x1, &y1, &w, &h);
    x = (SCREEN_W - w) / 2;
    display.setCursor(x, yStart);       display.print(word1);
    display.setCursor(x + 1, yStart);   display.print(word1);

    uint16_t w2, h2; int16_t x2, y2;
    display.getTextBounds(word2.c_str(), 0, 0, &x2, &y2, &w2, &h2);
    int16_t yLine2 = yStart + h + 4;
    int16_t xLine2 = (SCREEN_W - w2) / 2;
    display.setCursor(xLine2, yLine2);     display.print(word2);
    display.setCursor(xLine2 + 1, yLine2); display.print(word2);
  }else{
    display.getTextBounds(up.c_str(), 0, 0, &x1, &y1, &w, &h);
    x = (SCREEN_W - w) / 2;
    int16_t y = yStart + ((SCREEN_H - yStart - h) / 2);
    display.setCursor(x, y);     display.print(up);
    display.setCursor(x + 1, y); display.print(up);
  }

  display.display();
}

// -------------------------------
// Color naming
// -------------------------------
static inline uint8_t luma8(uint8_t R8, uint8_t G8, uint8_t B8){
  return (uint8_t)((54*R8 + 183*G8 + 18*B8 + 128) >> 8);
}

const uint8_t NEUTRAL_C8_MAX = 36;
const int8_t  WARM_BIAS_MIN  = 3;
const uint8_t BROWN_Y_MAX    = 185;
const uint8_t TAN_Y_MAX      = 220;

const char* nameFromScaled(uint8_t R8, uint8_t G8, uint8_t B8, uint16_t Wraw, float &outH){
  uint8_t mx8 = max(R8, max(G8, B8));
  uint8_t mn8 = min(R8, min(G8, B8));
  uint8_t C8  = mx8 - mn8;
  int warm_bias8 = min((int)R8, (int)G8) - (int)B8;
  uint8_t Y = luma8(R8,G8,B8);

  outH = -1.0f;

  if(isWhite(Wraw, C8))           return "white";
  if(Wraw <= 720 || mx8 <= 18)    return "black";

  if(C8 <= NEUTRAL_C8_MAX){
    if(warm_bias8 >= WARM_BIAS_MIN){
      if(Y <= BROWN_Y_MAX) return "brown";
      if(Y <= TAN_Y_MAX)   return "tan";
      return "beige";
    }
    if(isWhite(Wraw, C8))  return "white";
    if(Y < 100)            return "dark gray";
    if(Y > 200)            return "light gray";
    return "gray";
  }

  float r = R8 / 255.0f, g = G8 / 255.0f, b = B8 / 255.0f;
  float mx = max(r, max(g, b)), mn = min(r, min(g, b));
  float d = mx - mn, H = 0.0f;
  if(d > 0){
    if(mx == r)      H = 60.0f * fmodf(((g - b) / d), 6.0f);
    else if(mx == g) H = 60.0f * (((b - r) / d) + 2.0f);
    else             H = 60.0f * (((r - g) / d) + 4.0f);
    if(H < 0) H += 360.0f;
    outH = H;
  }

  uint8_t S100 = (uint16_t)C8 * 100 / (mx8 ? mx8 : 1);

  if(H >= 20.0f && H <= 55.0f){
    if(Y <= BROWN_Y_MAX && S100 <= 30 && warm_bias8 >= 12) return "brown";
  }
  if(H >= 28.0f && H <= 50.0f){
    if(Y >= 160 && Y <= TAN_Y_MAX && S100 <= 45 && warm_bias8 >= 12) return "tan";
  }

  if(H < 10 || H >= 355) return "red";
  if(H < 30)  return "orange";
  if(H < 40)  return "amber";
  if(H < 65)  return "yellow";
  if(H < 85)  return "chartreuse";
  if(H < 100) return "light green";
  if(H < 140) return "green";
  if(H < 160) return "dark green";
  if(H < 170) return "cyan";
  if(H < 210) return "blue";
  if(H < 230) return "indigo";
  if(H < 240) return "violet";
  if(H < 250) return "purple";
  if(H < 335) return "magenta";
  if(H < 355) return "pink";
  return "unknown";
}

// -------------------------------
// Setup and loop
// -------------------------------
void setup(){
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Wire.begin(D2, D1);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);

  px.begin();
  px.setBrightness(255);
  refreshScaled();

  Serial.begin(115200);
  delay(100);
  Serial.println("Red\tGreen\tBlue\tHue\tChroma\tName");
}

void loop(){
  waitButtonPressRelease();

  uint16_t Wraw = readW();
  uint16_t Rraw = readR();
  uint16_t Graw = readG();
  uint16_t Braw = readB();

  long Total = (long)(Wraw - Rraw) + (long)(Wraw - Graw) + (long)(Wraw - Braw);
  if(Total < 1) Total = 1;

  long R8i = 255 - (255L * (long)(Wraw - Rraw)) / Total;
  long G8i = 255 - (255L * (long)(Wraw - Graw)) / Total;
  long B8i = 255 - (255L * (long)(Wraw - Braw)) / Total;

  uint8_t R8 = clamp255(R8i);
  uint8_t G8 = clamp255(G8i);
  uint8_t B8 = clamp255(B8i);

  float H = -1.0f;
  const char* cname = nameFromScaled(R8, G8, B8, Wraw, H);
  String name(cname);

  uint8_t mx8 = max(R8, max(G8, B8));
  uint8_t mn8 = min(R8, min(G8, B8));
  uint8_t C8  = mx8 - mn8;

  oledShowRGBName(R8, G8, B8, name);

  Serial.print((int)R8);  Serial.print('\t');
  Serial.print((int)G8);  Serial.print('\t');
  Serial.print((int)B8);  Serial.print('\t');
  Serial.print(H, 1);     Serial.print('\t');
  Serial.print(C8);       Serial.print('\t');
  Serial.println(name);
  Serial.println();
}
