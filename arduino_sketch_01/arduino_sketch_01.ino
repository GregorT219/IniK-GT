#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
const int PIN_SCHW = 5;
const int PIN_ROT  = 4;
const int PIN_LED  = 7;
Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);
unsigned long previousMillis = 0;
unsigned long interval = 300;
bool ledState = false;
int  farbe = 0;
bool schwarzBereitsGedrueckt = false;
bool rotBereitsGedrueckt = false;
bool blinkAn = true;
unsigned long letzterTasterwechsel = 0;
const unsigned long ENTPRELL_ZEIT = 50;
void zeigeFarbe() {
  if (!ledState || !blinkAn) {
    led.clear();
  } else if (farbe == 0) {
    led.setPixelColor(0, led.Color(255, 0, 0));
  } else if (farbe == 1) {
    led.setPixelColor(0, led.Color(0, 255, 0));
  } else {
    led.setPixelColor(0, led.Color(0, 0, 255));
  }
  led.show();
}
void setup() {
  Wire.begin(8, 10);
  Serial.begin(115200);
  pinMode(PIN_SCHW, INPUT_PULLUP);
  pinMode(PIN_ROT,  INPUT_PULLUP);
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  const char* name = "Gregor";
  int w = display.getStrWidth(name);
  int h = display.getAscent();
  int x = (64 - w) / 2;
  int y = (48 + h) / 2;
  display.drawStr(x, y, name);
  display.sendBuffer();
  led.begin();
  led.setBrightness(40);
  led.clear();
  led.show();
}
void loop() {
  unsigned long currentMillis = millis();
  bool schwarzGedrueckt = digitalRead(PIN_SCHW) == LOW;
  bool rotGedrueckt     = digitalRead(PIN_ROT)  == LOW;
  bool wechsel = (schwarzGedrueckt != schwarzBereitsGedrueckt) ||
                 (rotGedrueckt     != rotBereitsGedrueckt);
  if (wechsel && currentMillis - letzterTasterwechsel >= ENTPRELL_ZEIT) {
    letzterTasterwechsel = currentMillis;
    Serial.print("Wechsel, interval=");
    Serial.print(interval);
    Serial.print(" blinkAn=");
    Serial.println(blinkAn);
    if (schwarzGedrueckt && !schwarzBereitsGedrueckt && !blinkAn) {
      blinkAn = true;
      previousMillis = currentMillis;
    } else if (schwarzGedrueckt && !schwarzBereitsGedrueckt && interval == 100) {
      blinkAn = false;
      ledState = false;
      zeigeFarbe();
    } else if (schwarzGedrueckt && !schwarzBereitsGedrueckt) {
      interval = max(interval - 100, 100UL);
    } else if (rotGedrueckt && !rotBereitsGedrueckt) {
      interval = min(interval + 100, 2000UL);
    }
    schwarzBereitsGedrueckt = schwarzGedrueckt;
    rotBereitsGedrueckt     = rotGedrueckt;
  }
  if ((currentMillis - previousMillis >= interval) && blinkAn) {
    previousMillis = currentMillis;
    ledState = !ledState;
    if (ledState) {
      farbe = (farbe + 1) % 3;
    }
    zeigeFarbe();
  }
}