#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define I2C_ADDRESS 0x3C

// Yellow zone: rows 0-15 (16 pixels)
// Blue zone: rows 16-63 (48 pixels)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Scroll behavior constants
const int SCROLL_PAUSE_FRAMES = 30;
const int SCROLL_PAUSE_TOTAL = 60;
const int MARQUEE_GAP = 40;

// Version info
const char* VERSION = "0.1.0";
const char* INFOTEXT = "An ESP-WROOM32 SSD1306 test project by markus.koskinen@iki.fi - Greetings to hcjake and baenksittaren";

// The search state
unsigned long long currentNumber = 0;
unsigned long long maxOddNumber = 0;
unsigned long long displayedNumber = 0;
unsigned long lastDisplayUpdate = 0;

// Display interval thresholds
const unsigned long long THRESHOLD_MEDIUM = 10000;
const int MAX_DIGITS_ON_SCREEN = 10;  // 128px / 12px per char at size 2
const unsigned long INTERVAL_FAST = 0;
const unsigned long INTERVAL_MEDIUM = 1500;
const unsigned long INTERVAL_SLOW = 5000;

// Scrolling state - independent timers and speeds (ms per pixel)
unsigned int numberScrollPos = 0;
unsigned int infoScrollPos = 0;
unsigned int titleScrollPos = 0;

unsigned long lastNumberScrollTime = 0;
unsigned long lastInfoScrollTime = 0;
unsigned long lastTitleScrollTime = 0;

const unsigned long NUMBER_SCROLL_SPEED = 150;  // ms per pixel (slowest)
const unsigned long INFO_SCROLL_SPEED = 80;     // ms per pixel (fastest)
const unsigned long TITLE_SCROLL_SPEED = 120;   // ms per pixel

// Performance measurement
const unsigned long BATCH_TIME_MS = 20;  // Time to spend checking per frame
unsigned long long numbersChecked = 0;
unsigned long lastRateUpdate = 0;
unsigned long displayedRate = 0;
const unsigned long RATE_UPDATE_INTERVAL = 1000;  // Update rate every second

// Status display alternation
bool showUptime = false;
unsigned long lastStatusToggle = 0;
const unsigned long STATUS_TOGGLE_INTERVAL = 10000;

// String buffers
char numberBuffer[24];
char titleBuffer[48];
char rateBuffer[24];
char uptimeBuffer[16];

int countDigits(unsigned long long n) {
  if (n == 0) return 1;
  int count = 0;
  while (n > 0) {
    count++;
    n /= 10;
  }
  return count;
}

void numberToString(unsigned long long n, char* buf) {
  if (n == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }
  int i = countDigits(n);
  buf[i] = '\0';
  while (n > 0) {
    buf[--i] = '0' + (n % 10);
    n /= 10;
  }
}

void formatRate(unsigned long rate, char* buf) {
  if (rate >= 1000000) {
    snprintf(buf, 24, "%lu.%luM/s", rate / 1000000, (rate % 1000000) / 100000);
  } else if (rate >= 1000) {
    snprintf(buf, 24, "%lu.%luK/s", rate / 1000, (rate % 1000) / 100);
  } else {
    snprintf(buf, 24, "%lu/s", rate);
  }
}

void formatUptime(unsigned long ms, char* buf) {
  unsigned long secs = ms / 1000;
  unsigned long mins = secs / 60;
  unsigned long hours = mins / 60;
  unsigned long days = hours / 24;

  if (days > 0) {
    snprintf(buf, 16, "%lud %luh", days, hours % 24);
  } else if (hours > 0) {
    snprintf(buf, 16, "%luh %lum", hours, mins % 60);
  } else if (mins > 0) {
    snprintf(buf, 16, "%lum %lus", mins, secs % 60);
  } else {
    snprintf(buf, 16, "%lus", secs);
  }
}

// Right-aligned scroll for numbers (least significant digits always visible)
void drawRightAlignedScroll(const char* text, int y, int textSize, unsigned int scrollPos) {
  display.setTextSize(textSize);
  int charWidth = 6 * textSize;
  int textLen = strlen(text);
  int textPixelWidth = textLen * charWidth;

  if (textPixelWidth <= SCREEN_WIDTH) {
    display.setCursor(SCREEN_WIDTH - textPixelWidth, y);
    display.print(text);
  } else {
    int overflow = textPixelWidth - SCREEN_WIDTH;
    int maxScroll = overflow + charWidth;
    int currentScroll = scrollPos % (maxScroll + SCROLL_PAUSE_TOTAL);
    int offset = 0;

    if (currentScroll < SCROLL_PAUSE_FRAMES) {
      offset = 0;
    } else if (currentScroll < SCROLL_PAUSE_FRAMES + maxScroll) {
      offset = currentScroll - SCROLL_PAUSE_FRAMES;
    } else {
      offset = maxScroll;
    }

    int xPos = SCREEN_WIDTH - textPixelWidth + offset;
    display.setCursor(xPos, y);
    display.print(text);
  }
}

// Continuous marquee scroll - loops seamlessly
void drawMarqueeText(const char* text, int y, int textSize, unsigned int scrollPos) {
  display.setTextSize(textSize);
  int charWidth = 6 * textSize;
  int textLen = strlen(text);
  int textPixelWidth = textLen * charWidth;
  int totalWidth = textPixelWidth + MARQUEE_GAP;

  int offset = scrollPos % totalWidth;
  int xPos = SCREEN_WIDTH - offset;

  display.setCursor(xPos, y);
  display.print(text);
  display.setCursor(xPos + totalWidth, y);
  display.print(text);
}

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDRESS);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);  // Prevent auto-wrapping
  display.clearDisplay();
  display.display();
  delay(500);

  // Prepare static title string
  snprintf(titleBuffer, sizeof(titleBuffer), "Greatest Odd Number Search v%s", VERSION);
}

void loop() {
  unsigned long now = millis();

  // Independent scroll timers
  if (now - lastNumberScrollTime >= NUMBER_SCROLL_SPEED) {
    numberScrollPos++;
    lastNumberScrollTime = now;
  }
  if (now - lastInfoScrollTime >= INFO_SCROLL_SPEED) {
    infoScrollPos++;
    lastInfoScrollTime = now;
  }
  if (now - lastTitleScrollTime >= TITLE_SCROLL_SPEED) {
    titleScrollPos++;
    lastTitleScrollTime = now;
  }

  // Time-based batch checking
  unsigned long batchStart = now;
  unsigned long long batchCount = 0;
  while (millis() - batchStart < BATCH_TIME_MS) {
    currentNumber++;
    if (currentNumber % 2 != 0) {
      maxOddNumber = currentNumber;
    }
    batchCount++;
  }
  numbersChecked += batchCount;

  // Update rate display every second
  if (now - lastRateUpdate >= RATE_UPDATE_INTERVAL) {
    displayedRate = numbersChecked;
    numbersChecked = 0;
    lastRateUpdate = now;
  }

  // Toggle status display
  if (now - lastStatusToggle >= STATUS_TOGGLE_INTERVAL) {
    showUptime = !showUptime;
    lastStatusToggle = now;
  }

  // Determine update interval based on number size
  int digitCount = countDigits(maxOddNumber);
  unsigned long currentInterval;

  if (maxOddNumber < THRESHOLD_MEDIUM) {
    currentInterval = INTERVAL_FAST;
  } else if (digitCount <= MAX_DIGITS_ON_SCREEN) {
    currentInterval = INTERVAL_MEDIUM;
  } else {
    currentInterval = INTERVAL_SLOW;
  }

  // Update displayed number based on current interval
  if (currentInterval == INTERVAL_FAST) {
    displayedNumber = maxOddNumber;
  } else if (now - lastDisplayUpdate >= currentInterval) {
    lastDisplayUpdate = now;
    displayedNumber = maxOddNumber;
  }

  display.clearDisplay();

  // === YELLOW ZONE (top 16 pixels) ===
  drawMarqueeText(titleBuffer, 4, 1, titleScrollPos);

  // === BLUE ZONE (below pixel 16) ===

  // Status - alternates between rate and uptime
  display.setCursor(0, 18);
  display.setTextSize(1);
  if (showUptime) {
    formatUptime(now, uptimeBuffer);
    display.print("Up ");
    display.print(uptimeBuffer);
  } else {
    formatRate(displayedRate, rateBuffer);
    display.print("Searching (");
    display.print(rateBuffer);
    display.print(")");
  }

  // Current maximum odd number found
  numberToString(displayedNumber, numberBuffer);
  drawRightAlignedScroll(numberBuffer, 30, 2, numberScrollPos);

  // Divider line
  display.drawLine(0, 50, SCREEN_WIDTH, 50, SSD1306_WHITE);

  // Info text (continuous marquee)
  drawMarqueeText(INFOTEXT, 54, 1, infoScrollPos);

  display.display();
}
