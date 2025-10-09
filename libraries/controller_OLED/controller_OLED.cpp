#include "controller_OLED.h"

void controller_OLED::addOledInstance(Adafruit_SH1106G pa_oledInstance){
    this->display; = pa_oledInstance;
    this-.display->begin(I2C_ADDRESS, true);
}

void 

void controller_OLED::firstPage(){
    this->display->begin(I2C_ADDRESS, true);
    
}

controller_OLED::controller_OLED(/* args */)
{
}

controller_OLED::~controller_OLED()
{
}