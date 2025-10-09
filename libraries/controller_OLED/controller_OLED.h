#ifndef CONTROLLER_OLED_H
#define CONTROLLER_OLED_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define I2C_ADDRESS 0x3c // initialize with the I2C addr 0x3C Typically eBay OLED's

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET -1    //   QT-PY / XIAO

class controller_OLED
{
private:

public:
    Adafruit_SH1106G* display;

    void firstStart(Adafruit_SH1106G pa_oledInstance);
    void firstPage();
    void initOled();
    controller_OLED(/* args */);
    ~controller_OLED();
};



#endif