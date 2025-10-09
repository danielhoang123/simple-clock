/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete instructions at https://RandomNerdTutorials.com/esp32-wi-fi-manager-asyncwebserver/
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*********/
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include "LittleFS.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#include "time.h"

const char *ntpServer1 = "pool.ntp.org";
const char *ntpServer2 = "time.google.com";
const char *ntpServer3 = "time.windows.com";

const long gmtOffset_sec = 25200;
const int daylightOffset_sec = 0;

/* Uncomment the initialize the I2C address , uncomment only one, If you get a totally blank screen try the other*/
#define I2C_ADDRESS 0x3c // initialize with the I2C addr 0x3C Typically eBay OLED's
// #define i2c_Address 0x3d //initialize with the I2C addr 0x3D Typically Adafruit OLED's

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET -1    //   QT-PY / XIAO
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

AsyncWebServer server(80);

// Search for parameter in HTTP POST request
const char *PARAM_INPUT_1 = "ssid";
const char *PARAM_INPUT_2 = "pass";
const char *PARAM_INPUT_3 = "ip";
const char *PARAM_INPUT_4 = "gateway";

// Variables to save values from HTML form
String ssid;
String pass;
String ip;
String gateway;

// File paths to save input values permanently
const char *ssidPath = "/ssid.txt";
const char *passPath = "/pass.txt";
const char *ipPath = "/ip.txt";
const char *gatewayPath = "/gateway.txt";

IPAddress localIP;
// IPAddress localIP(192, 168, 1, 200); // hardcoded

// Set your Gateway IP address
IPAddress localGateway;
// IPAddress localGateway(192, 168, 1, 1); //hardcoded
IPAddress subnet(255, 255, 0, 0);

// Timer variables
unsigned long previousMillis = 0;
const long interval = 10000; // interval to wait for Wi-Fi connection (milliseconds)

bool showE = false;
bool showS = false;
bool showP = false;

// Initialize LittleFS
void initLittleFS()
{
  if (!LittleFS.begin(true))
  {
    Serial.println("An error has occurred while mounting LittleFS");
  }
  Serial.println("LittleFS mounted successfully");
}

// Read File from LittleFS
String readFile(fs::FS &fs, const char *path)
{
  Serial.printf("Reading file: %s\r\n", path);

  File file = fs.open(path);
  if (!file || file.isDirectory())
  {
    Serial.println("- failed to open file for reading");
    return String();
  }

  String fileContent;
  while (file.available())
  {
    fileContent = file.readStringUntil('\n');
    break;
  }
  return fileContent;
}

// Write file to LittleFS
void writeFile(fs::FS &fs, const char *path, const char *message)
{
  Serial.printf("Writing file: %s\r\n", path);

  File file = fs.open(path, FILE_WRITE);
  if (!file)
  {
    Serial.println("- failed to open file for writing");
    return;
  }
  if (file.print(message))
  {
    Serial.println("- file written");
  }
  else
  {
    Serial.println("- write failed");
  }
}

// Initialize WiFi
bool initWiFi()
{
  if (ssid == "" || ip == "")
  {
    Serial.println("Undefined SSID or IP address.");
    return false;
  }

  WiFi.mode(WIFI_STA);
  localIP.fromString(ip.c_str());
  localGateway.fromString(gateway.c_str());

  if (!WiFi.config(localIP, localGateway, subnet))
  {
    Serial.println("STA Failed to configure");
    return false;
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.println("Connecting to WiFi...");

  unsigned long currentMillis = millis();
  previousMillis = currentMillis;

  while (WiFi.status() != WL_CONNECTED)
  {
    currentMillis = millis();
    if (currentMillis - previousMillis >= interval)
    {
      Serial.println("Failed to connect.");
      return false;
    }
  }

  Serial.println(WiFi.localIP());
  return true;
}

void setup()
{

  // Serial port for debugging purposes
  Serial.begin(115200);

  while (!Serial)
    ;

  oledBegin();
  delay(2000);
  obtainTimeSuccess();
  delay(2000);
  obtainTimeFail();
  delay(2000);
  initLittleFS();

  // Load values saved in LittleFS
  ssid = readFile(LittleFS, ssidPath);
  pass = readFile(LittleFS, passPath);
  ip = readFile(LittleFS, ipPath);
  gateway = readFile(LittleFS, gatewayPath);
  Serial.println(ssid);
  Serial.println(pass);
  Serial.println(ip);
  Serial.println(gateway);

  if (initWiFi())
  {
    // Route for root / web page
    // server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    //   request->send(LittleFS, "/index.html", "text/html", false, processor);
    // });
    // server.serveStatic("/", LittleFS, "/");

    // // Route to set GPIO state to HIGH
    // server.on("/on", HTTP_GET, [](AsyncWebServerRequest *request) {
    //   digitalWrite(ledPin, HIGH);
    //   request->send(LittleFS, "/index.html", "text/html", false, processor);
    // });

    // // Route to set GPIO state to LOW
    // server.on("/off", HTTP_GET, [](AsyncWebServerRequest *request) {
    //   digitalWrite(ledPin, LOW);
    //   request->send(LittleFS, "/index.html", "text/html", false, processor);
    // });
    // server.begin();

    // Init and get the time
    // configTime(gmtOffset_sec, daylightOffset_sec, ntpServer1, ntpServer2, ntpServer3);
    // printLocalTime();
  }
  else
  {
    oledWifiManagerScreen();
    wifiManagerServerStart();
  }
}

void loop()
{
}

void wifiManagerServerStart()
{
  // Web Server Root URL
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/wifimanager.html", "text/html"); });

  server.serveStatic("/", LittleFS, "/");

  server.on("/", HTTP_POST, [](AsyncWebServerRequest *request)
            {
      int params = request->params();
      for (int i = 0; i < params; i++) {
        const AsyncWebParameter *p = request->getParam(i);
        if (p->isPost()) {
          // HTTP POST ssid value
          if (p->name() == PARAM_INPUT_1) {
            ssid = p->value().c_str();
            Serial.print("SSID set to: ");
            Serial.println(ssid);
            // Write file to save value
            writeFile(LittleFS, ssidPath, ssid.c_str());
          }
          // HTTP POST pass value
          if (p->name() == PARAM_INPUT_2) {
            pass = p->value().c_str();
            Serial.print("Password set to: ");
            Serial.println(pass);
            // Write file to save value
            writeFile(LittleFS, passPath, pass.c_str());
          }
          // HTTP POST ip value
          if (p->name() == PARAM_INPUT_3) {
            ip = p->value().c_str();
            Serial.print("IP Address set to: ");
            Serial.println(ip);
            // Write file to save value
            writeFile(LittleFS, ipPath, ip.c_str());
          }
          // HTTP POST gateway value
          if (p->name() == PARAM_INPUT_4) {
            gateway = p->value().c_str();
            Serial.print("Gateway set to: ");
            Serial.println(gateway);
            // Write file to save value
            writeFile(LittleFS, gatewayPath, gateway.c_str());
          }
          //Serial.printf("POST[%s]: %s\n", p->name().c_str(), p->value().c_str());
        }
      }
      request->send(200, "text/plain", "Done. ESP will restart, connect to your router and go to IP address: " + ip);
      delay(3000);
      ESP.restart(); });
  server.begin();
}

void drawRectangleBorderFromDiagonals(int x, int y, int w, int h, int stepDelay = 10)
{
  int x1 = x;
  int y1 = y;
  int x2 = x + w - 1;
  int y2 = y + h - 1;

  int top = y1;
  int bottom = y2;
  int left = x1;
  int right = x2;

  int steps = (w + h) / 2; // Tổng số bước

  for (int i = 0; i <= steps; i++)
  {
    // Vẽ từ góc trên trái → theo chiều kim đồng hồ
    if (i < w)
    {
      display.drawPixel(left + i, top, SH110X_WHITE);     // cạnh trên
      display.drawPixel(right - i, bottom, SH110X_WHITE); // cạnh dưới
    }
    if (i < h)
    {
      display.drawPixel(right, top + i, SH110X_WHITE);   // cạnh phải
      display.drawPixel(left, bottom - i, SH110X_WHITE); // cạnh trái
    }

    display.display();
    delay(stepDelay);
  }
}

void drawESP(int eY, int sY, int pY)
{
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);

  if (showE)
  {
    display.setCursor(12, eY);
    display.write('E');
  }
  if (showS)
  {
    display.setCursor(27, sY);
    display.write('S');
  }
  if (showP)
  {
    display.setCursor(42, pY);
    display.write('P');
  }

  display.display();
}

// Vẽ chữ rơi từ trên xuống
void dropChar(char c, int x, int targetY, int dropSpeed, bool *flagToSet)
{
  for (int y = -10; y <= targetY; y += dropSpeed)
  {
    if (c == 'E')
      showE = true;
    if (c == 'S')
      showS = true;
    if (c == 'P')
      showP = true;
    drawESP(
        c == 'E' ? y : 20,
        c == 'S' ? y : 20,
        c == 'P' ? y : 20);
    delay(30);
  }
  *flagToSet = true;   // Đánh dấu chữ này đã hiển thị xong
  drawESP(20, 20, 20); // Vẽ lại lần cuối để đảm bảo giữ nguyên
  delay(100);
}

// Hiển thị chữ "Clock" với hiệu ứng fade-in từng ký tự
void fadeInText(const char *text, int x, int y, int delayPerChar, int textSize = 2)
{
  display.setTextSize(textSize);
  display.setTextColor(SH110X_WHITE);
  for (int i = 0; text[i] != '\0'; i++)
  {
    display.setCursor(x + i * 6 * textSize, y);
    display.write(text[i]);
    display.display();
    delay(delayPerChar);
  }
}

void oledBegin()
{

  display.begin(I2C_ADDRESS, true); // Address 0x3C default
  display.clearDisplay();
  display.setTextWrap(false);

  // Rơi từng chữ "ESP"
  dropChar('E', 10, 20, 2, &showE);
  dropChar('S', 23, 20, 2, &showS);
  dropChar('P', 36, 20, 2, &showP);

  // Hiện "Clock" ngay bên phải chữ "P"
  delay(300);
  fadeInText("Clock", 61, 20, 150, 2); // nằm cạnh P, size nhỏ hơn


  // Giả sử bạn đã hiển thị xong chữ ESP Clock ở đây
  // Và muốn vẽ khung rỗng bao quanh nó

  // Vị trí khung chữ nhật bao quanh dòng chữ
  int rectX = 6;
  int rectY = 16;
  int rectW = 116;
  int rectH = 30;

  // Vẽ hiệu ứng khung rỗng từ 2 góc chéo
  drawRectangleBorderFromDiagonals(rectX, rectY, rectW, rectH, 15);
}

void oledWifiManagerScreen()
{

  display.clearDisplay();
  display.fillCircle(3, 3, 2, SH110X_WHITE);
  display.fillCircle(3, 33, 2, SH110X_WHITE);

  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(9, 0);
  display.println("Start Access Point: ");

  WiFi.softAP("ESP Clock", NULL);

  display.setCursor(0, 15);
  display.println("\"ESP Clock\"");

  IPAddress IP = WiFi.softAPIP();

  display.setCursor(9, 30);
  display.println("Go to IP: ");

  display.setCursor(0, 45);
  display.println(IP);

  display.display();
}

void printLocalTime()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("Failed to obtain time");
    return;
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
  Serial.print("Day of week: ");
  Serial.println(&timeinfo, "%A");
  Serial.print("Month: ");
  Serial.println(&timeinfo, "%B");
  Serial.print("Day of Month: ");
  Serial.println(&timeinfo, "%d");
  Serial.print("Year: ");
  Serial.println(&timeinfo, "%Y");
  Serial.print("Hour: ");
  Serial.println(&timeinfo, "%H");
  Serial.print("Hour (12 hour format): ");
  Serial.println(&timeinfo, "%I");
  Serial.print("Minute: ");
  Serial.println(&timeinfo, "%M");
  Serial.print("Second: ");
  Serial.println(&timeinfo, "%S");

  Serial.println("Time variables");
  char timeHour[3];
  strftime(timeHour, 3, "%H", &timeinfo);
  Serial.println(timeHour);
  char timeWeekDay[10];
  strftime(timeWeekDay, 10, "%A", &timeinfo);
  Serial.println(timeWeekDay);
  Serial.println();
}

// Vẽ dấu check nét dày
void drawThickPixel(int x, int y, int thickness, uint16_t color)
{
  for (int dx = -thickness / 2; dx <= thickness / 2; dx++)
  {
    for (int dy = -thickness / 2; dy <= thickness / 2; dy++)
    {
      display.drawPixel(x + dx, y + dy, color);
    }
  }
}

// Vẽ tất cả các tia đồng loạt, từ từ mọc ra từng đoạn
void drawRaysWithBurstAnimation(int cx, int cy, int radius, int gap, int rayLength, int rayCount, int stepDelay)
{
  float angles[rayCount];

  // Tính góc trước để tránh lặp lại tính toán
  for (int i = 0; i < rayCount; i++)
  {
    angles[i] = (2 * PI / rayCount) * i;
  }

  // Vẽ từng bước (mỗi bước thêm 1 pixel cho tất cả các tia)
  for (int step = 0; step <= rayLength; step++)
  {
    for (int i = 0; i < rayCount; i++)
    {
      float angle = angles[i];
      int x = cx + cos(angle) * (radius + gap + step);
      int y = cy + sin(angle) * (radius + gap + step);
      display.drawPixel(x, y, SH110X_WHITE);
    }
    display.display();
    delay(stepDelay);
  }
}

void drawAnimatedX(int cx, int cy, int size, int thickness, int delayMs)
{
  // Vẽ đường chéo chính từ trên trái xuống dưới phải
  for (int i = 0; i <= size; i++)
  {
    drawThickPixel(cx - size / 2 + i, cy - size / 2 + i, thickness, SH110X_BLACK);
    display.display();
    delay(delayMs);
  }
  // Vẽ đường chéo phụ từ trên phải xuống dưới trái
  for (int i = 0; i <= size; i++)
  {
    drawThickPixel(cx + size / 2 - i, cy - size / 2 + i, thickness, SH110X_BLACK);
    display.display();
    delay(delayMs);
  }
}

void obtainTimeSuccess()
{
  display.clearDisplay();

  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 3;
  int radius = 15;

  // Bước 1: Vẽ hình tròn trắng
  display.fillCircle(centerX, centerY, radius, SH110X_WHITE);
  display.display();
  delay(500);

  // Bước 2: Vẽ dấu check từ từ
  int offsetX = 4;
  int startX = centerX - 12 + offsetX;
  int startY = centerY - 2;
  int thickness = 3;

  for (int i = 0; i <= 6; i++)
  {
    int x = startX + i;
    int y = startY + i;
    drawThickPixel(x, y, thickness, SH110X_BLACK);
    display.display();
    delay(30);
  }

  int midX = startX + 6;
  int midY = startY + 6;
  for (int i = 1; i <= 10; i++)
  {
    int x = midX + i;
    int y = midY - i;
    drawThickPixel(x, y, thickness, SH110X_BLACK);
    display.display();
    delay(30);
  }

  // Bước 3: Animation burst - các tia nhỏ mọc ra đồng thời từ từ
  delay(150);
  drawRaysWithBurstAnimation(centerX, centerY, radius, 5, 3, 12, 60);
  // 12 tia, dài 5 pixel, delay 60ms giữa mỗi bước
}

void obtainTimeFail()
{
  display.clearDisplay();

  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 3;
  int radius = 14;

  // Vẽ hình tròn trắng nền
  display.fillCircle(centerX, centerY, radius, SH110X_WHITE);
  display.display();
  delay(500);

  // Vẽ chữ X nét dày, từ từ
  int size = 12;     // Kích thước chữ X
  int thickness = 2; // Độ dày nét
  int delayMs = 30;  // Delay mỗi pixel vẽ

  drawAnimatedX(centerX, centerY, size, thickness, delayMs);

  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(9, 40);
  display.println("Get time FAIL!");
  display.display();
}
