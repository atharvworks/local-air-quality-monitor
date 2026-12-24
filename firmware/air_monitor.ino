#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AHTX0 aht;

// Sharp GP2Y1010AU0F
const int SHARP_VO_PIN  = A0; // pin 5 (black)
const int SHARP_LED_PIN = 2;  // pin 3 (white)

// pulse timing from Sharp datasheet (us)
const int SAMPLING_TIME = 280;
const int DELTA_TIME    = 40;
const int SLEEP_TIME    = 9680;

// tuned to actual boost module output on the bench
const float V_REF = 5.10;

// page cycle timing
const unsigned long PAGE1_DURATION_MS = 10000;
const unsigned long PAGE2_DURATION_MS = 4000;
unsigned long lastPageSwitch = 0;
int currentPage = 0;

float peakDust = 0.0;

void setup() {
  Serial.begin(9600);
  pinMode(SHARP_LED_PIN, OUTPUT);
  digitalWrite(SHARP_LED_PIN, HIGH); // active low, keep LED off on boot

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("OLED init failed (check 0x3C)"));
    while (true);
  }

  display.clearDisplay();
  display.drawRoundRect(4, 8, 120, 48, 6, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 20);
  display.println(F("AIR MONITOR v2.1"));
  display.setCursor(28, 36);
  display.println(F("Starting up..."));
  display.display();

  if (!aht.begin()) {
    Serial.println(F("AHT10 not found (0x38)"));
    display.clearDisplay();
    display.setCursor(12, 20);
    display.println(F("AHT10 Error!"));
    display.setCursor(12, 34);
    display.println(F("Check A4/A5 wiring."));
    display.display();
    while (true);
  }

  delay(1200);
}

// rough AQI mapping using Indian CPCB breakpoints
int calcAQI(float dust) {
  if (dust <= 0)    return 0;
  if (dust <= 30)   return (int)((50.0  - 0.0)   / (30.0  - 0.0)   * (dust - 0.0)   + 0.0);
  if (dust <= 60)   return (int)((100.0 - 51.0)  / (60.0  - 31.0)  * (dust - 31.0)  + 51.0);
  if (dust <= 90)   return (int)((200.0 - 101.0) / (90.0  - 61.0)  * (dust - 61.0)  + 101.0);
  if (dust <= 120)  return (int)((300.0 - 201.0) / (120.0 - 91.0)  * (dust - 91.0)  + 201.0);
  if (dust <= 250)  return (int)((400.0 - 301.0) / (250.0 - 121.0) * (dust - 121.0) + 301.0);
  if (dust <= 380)  return (int)((500.0 - 401.0) / (380.0 - 251.0) * (dust - 251.0) + 401.0);
  return 500;
}

void readSharp(float &dustOut, float &voltOut, int &aqiOut) {
  long sumRaw = 0;
  const int samples = 10;

  for (int i = 0; i < samples; i++) {
    digitalWrite(SHARP_LED_PIN, LOW);
    delayMicroseconds(SAMPLING_TIME);
    sumRaw += analogRead(SHARP_VO_PIN);
    delayMicroseconds(DELTA_TIME);
    digitalWrite(SHARP_LED_PIN, HIGH);
    delayMicroseconds(SLEEP_TIME);
  }

  float avgRaw = sumRaw / (float)samples;
  voltOut = avgRaw * (V_REF / 1024.0);

  // standard linear approximation from Sharp datasheet (still needs ref calibration)
  dustOut = (0.17 * voltOut - 0.1) * 1000.0;
  if (dustOut < 0) dustOut = 0;
  if (dustOut > peakDust) peakDust = dustOut;

  aqiOut = calcAQI(dustOut);

  Serial.print(F("Raw: "));
  Serial.print(avgRaw);
  Serial.print(F(" | V: "));
  Serial.print(voltOut, 2);
  Serial.print(F("V | Dust: "));
  Serial.print(dustOut, 1);
  Serial.print(F(" | AQI: "));
  Serial.print(aqiOut);
  Serial.print(F(" | Peak: "));
  Serial.println(peakDust, 1);
}

// Magnus formula for dew point
float calcDewPoint(float tempC, float humPct) {
  float a = 17.27;
  float b = 237.7;
  float alpha = ((a * tempC) / (b + tempC)) + log(max(humPct, 1.0f) / 100.0);
  return (b * alpha) / (a - alpha);
}

// NOAA heat index approximation (only kicks in at 26C+)
float calcFeelsLike(float tempC, float humPct) {
  if (tempC < 26.0) {
    return tempC;
  }
  float t = tempC;
  float h = humPct;
  return -8.784695 + 1.61139411 * t + 2.338549 * h
         - 0.14611605 * t * h - 0.012308094 * t * t
         - 0.016424828 * h * h + 0.002211732 * t * t * h
         + 0.00072546 * t * h * h - 0.000003582 * t * t * h * h;
}

const char* getAirStatus(int aqi) {
  if (aqi <= 50)  return "GOOD";
  if (aqi <= 100) return "SATIS";
  if (aqi <= 200) return "MOD";
  if (aqi <= 300) return "POOR";
  if (aqi <= 400) return "V.POOR";
  return "SEVERE";
}

void drawHeader(const char* leftText, const char* rightText) {
  display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(4, 2);
  display.print(leftText);

  int rightLen = strlen(rightText) * 6;
  display.setCursor(124 - rightLen, 2);
  display.print(rightText);
  display.setTextColor(SSD1306_WHITE);
}

void drawPage1(float dust, int aqi, float tempC, float humPct, const char* status) {
  display.clearDisplay();
  drawHeader("AIR QUALITY", status);

  display.setTextSize(2);
  int dustInt = (int)(dust + 0.5);
  int xPos = (dustInt < 10) ? 20 : (dustInt < 100) ? 10 : 4;
  display.setCursor(xPos, 17);
  display.print(dustInt);

  display.setTextSize(1);
  display.setCursor(xPos + (dustInt < 10 ? 15 : dustInt < 100 ? 27 : 39), 23);
  display.print(F("ug/m3"));

  display.setCursor(82, 16);
  display.print(F("AQI:"));
  display.setCursor(82, 25);
  display.print(aqi);

  // progress bar scaled 0-500 AQI
  int barX = 4, barY = 35, barW = 120, barH = 5;
  display.drawRect(barX, barY, barW, barH, SSD1306_WHITE);
  int fillW = map(constrain(aqi, 0, 500), 0, 500, 0, barW - 2);
  if (fillW > 0) {
    display.fillRect(barX + 1, barY + 1, fillW, barH - 2, SSD1306_WHITE);
  }

  display.drawLine(0, 43, 128, 43, SSD1306_WHITE);
  display.drawLine(64, 43, 64, 64, SSD1306_WHITE);

  display.setCursor(4, 46);
  display.print(F("TEMP"));
  display.setCursor(4, 55);
  display.print(tempC, 1);
  display.print((char)247); // degree symbol
  display.print(F("C"));

  display.setCursor(70, 46);
  display.print(F("HUMIDITY"));
  display.setCursor(70, 55);
  display.print(humPct, 1);
  display.print(F(" %"));

  display.display();
}

void drawPage2(int aqi, float volt, float tempC, float humPct) {
  float dew = calcDewPoint(tempC, humPct);
  float feels = calcFeelsLike(tempC, humPct);

  unsigned long sec = millis() / 1000;
  unsigned long mins = sec / 60;
  unsigned long hrs = mins / 60;
  sec %= 60;
  mins %= 60;

  display.clearDisplay();
  drawHeader("DETAILS", "2/2");

  display.setTextSize(1);
  display.setCursor(4, 15);
  display.print(F("Est. AQI  : "));
  display.print(aqi);

  display.setCursor(4, 25);
  display.print(F("Peak Dust : "));
  display.print(peakDust, 0);
  display.print(F(" ug/m3"));

  display.setCursor(4, 35);
  display.print(F("Sharp Vo  : "));
  display.print(volt, 2);
  display.print(F(" V"));

  display.setCursor(4, 45);
  display.print(F("Feels Like: "));
  display.print(feels, 1);
  display.print((char)247);
  display.print(F("C"));

  display.setCursor(4, 55);
  display.print(F("Dew/Up: "));
  display.print(dew, 0);
  display.print((char)247);
  display.print(F("C "));
  if (hrs < 10) display.print('0');
  display.print(hrs);
  display.print(':');
  if (mins < 10) display.print('0');
  display.print(mins);

  display.display();
}

void loop() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);

  float dust, volt;
  int aqi;
  readSharp(dust, volt, aqi);
  const char* status = getAirStatus(aqi);

  unsigned long currentDuration = (currentPage == 0) ? PAGE1_DURATION_MS : PAGE2_DURATION_MS;
  if (millis() - lastPageSwitch >= currentDuration) {
    lastPageSwitch = millis();
    currentPage = 1 - currentPage;
  }

  if (currentPage == 0) {
    drawPage1(dust, aqi, temp.temperature, humidity.relative_humidity, status);
  } else {
    drawPage2(aqi, volt, temp.temperature, humidity.relative_humidity);
  }

  delay(1000);
}
