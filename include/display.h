#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "config.h"

class DisplayManager {
private:
    Adafruit_ST7789 tft;
    uint16_t getStatusColor(const char* status);
    uint16_t getTemperatureColor(float temp, float target);
    void drawHeader(const char* profile, const char* status);
    void drawGlanceData(float currentTemp, float targetTemp, int runtime);
    void drawGraphZone(float* temperatures, float* targetTemps, int count, float minTemp, float maxTemp);
    void truncateString(char* str, int maxLen);
    
public:
    DisplayManager();
    void init();
    void drawLayout();
    void updateDisplay(float currentTemp, float targetTemp, const char* status, const char* profile, int runtime, int timeRemaining);
    void drawGraph(float* temperatures, float* targetTemps, int count, float minTemp, float maxTemp);
    void showError(const char* error);
    void updateErrorDisplay();  // Call this in loop() to update flashing error
    bool errorState;
};

#endif


