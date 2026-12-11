#include <WiFi.h>
#include <WiFiManager.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>

#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8
#define TFT_MOSI  11
#define TFT_SCLK  12
#define TFT_MISO  13

#define TOUCH_CS  14
#define TOUCH_IRQ 15

#define JOY_X_PIN   34
#define JOY_Y_PIN   35
#define JOY_SW_PIN  32

TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);
WiFiManager wifiManager;

const int JOY_CENTER_X = 2048;
const int JOY_CENTER_Y = 2048;
const int JOY_DEADZONE = 500;
int joyX, joyY;
bool joyButtonPressed = false;

#define TOUCH_MIN_X 200
#define TOUCH_MAX_X 3700
#define TOUCH_MIN_Y 240
#define TOUCH_MAX_Y 3800

enum ScreenState { IDLE_SCREEN, MAIN_MENU, WIFI_SCREEN };
ScreenState currentScreen = IDLE_SCREEN;
int menuSelection = 0;
const int MENU_ITEMS = 2;
const char* menuLabels[] = {"WiFi Setup", "Back"};

TS_Point p;
bool touched = false;

void showIdleScreen();
void showMainMenu();
void drawMainMenu();
void showWiFiScreen();
void handleTouch(int16_t x, int16_t y);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- HomePod Booting ---");

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(20, 50);
  tft.println("HomePod Starting...");

  pinMode(JOY_SW_PIN, INPUT_PULLUP);

  ts.begin();
  ts.setRotation(1);

  tft.fillScreen(TFT_BLACK);
  tft.setCursor(20, 50);
  tft.println("Connecting to WiFi...");

  bool res = wifiManager.autoConnect("HomePod-Setup");

  if (!res) {
    Serial.println("Failed to connect");
    tft.fillScreen(TFT_RED);
    tft.setCursor(20, 50);
    tft.println("WiFi Failed");
    delay(3000);
    ESP.restart();
  }

  Serial.println("WiFi connected!");
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(20, 50);
  tft.println("Connected!");
  delay(1000);

  showIdleScreen();
}

void loop() {
  joyX = analogRead(JOY_X_PIN);
  joyY = analogRead(JOY_Y_PIN);
  joyButtonPressed = (digitalRead(JOY_SW_PIN) == LOW);

  touched = ts.touched();
  int16_t tx = 0, ty = 0;
  if (touched) {
    p = ts.getPoint();
    tx = map(p.x, TOUCH_MIN_X, TOUCH_MAX_X, 0, tft.width());
    ty = map(p.y, TOUCH_MIN_Y, TOUCH_MAX_Y, 0, tft.height());
    tx = constrain(tx, 0, tft.width()  - 1);
    ty = constrain(ty, 0, tft.height() - 1);
    handleTouch(tx, ty);
  }

  switch (currentScreen) {
    case IDLE_SCREEN:  handleIdleScreen();  break;
    case MAIN_MENU:    handleMainMenu();    break;
    case WIFI_SCREEN:  handleWiFiScreen();  break;
  }

  delay(50);
}

void showIdleScreen() {
  currentScreen = IDLE_SCREEN;
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.setCursor(10, 10);
  tft.println("HomePod");

  tft.setTextSize(2);
  tft.setCursor(10, 60);
  tft.print("IP: ");
  tft.println(WiFi.localIP());

  tft.setCursor(10, 100);
  tft.println("Time: --:--");

  tft.setCursor(10, 150);
  tft.println("Press to open menu");
}

void handleIdleScreen() {
  bool joyMoved = (abs(joyX - JOY_CENTER_X) > JOY_DEADZONE ||
                   abs(joyY - JOY_CENTER_Y) > JOY_DEADZONE);
  if (joyMoved || joyButtonPressed || touched) {
    if (joyMoved) delay(300);
    showMainMenu();
  }
}

void showMainMenu() {
  currentScreen = MAIN_MENU;
  menuSelection = 0;
  drawMainMenu();
}

void drawMainMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Main Menu");

  for (int i = 0; i < MENU_ITEMS; i++) {
    int yPos = 50 + i * 40;
    if (i == menuSelection) {
      tft.fillRect(5, yPos - 5, tft.width() - 10, 30, TFT_BLUE);
      tft.setTextColor(TFT_WHITE, TFT_BLUE);
    } else {
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
    }
    tft.setCursor(20, yPos);
    tft.println(menuLabels[i]);
  }
}

void handleMainMenu() {
  if (joyY < JOY_CENTER_Y - JOY_DEADZONE) {
    menuSelection = (menuSelection - 1 + MENU_ITEMS) % MENU_ITEMS;
    drawMainMenu(); delay(300);
  } else if (joyY > JOY_CENTER_Y + JOY_DEADZONE) {
    menuSelection = (menuSelection + 1) % MENU_ITEMS;
    drawMainMenu(); delay(300);
  }

  if (joyButtonPressed) {
    delay(200);
    if (menuSelection == 0) showWiFiScreen();
    else                    showIdleScreen();
    return;
  }

  if (touched) {
    if (p.y >= 900 && p.y <= 2100) {
      if (menuSelection == 0) showWiFiScreen();
    } else if (p.y > 2100 && p.y <= 3200) {
      if (menuSelection == 1) showIdleScreen();
    }
    delay(300);
  }
}

void showWiFiScreen() {
  currentScreen = WIFI_SCREEN;
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("WiFi Setup");
  tft.setTextSize(1);
  tft.setCursor(10, 50);
  tft.println("Connect to 'HomePod-Setup'");
  tft.setCursor(10, 70);
  tft.println("and go to 192.168.4.1");
  tft.setCursor(10, 110);
  tft.println("Press joystick to return");
}

void handleWiFiScreen() {
  if (joyButtonPressed || touched) {
    delay(300);
    showMainMenu();
  }
}

void handleTouch(int16_t x, int16_t y) {
  Serial.print("Touch: "); Serial.print(x); Serial.print(", "); Serial.println(y);
  if (currentScreen == IDLE_SCREEN) {
    showMainMenu();
  }
}
