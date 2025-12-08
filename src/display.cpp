#include "display.h"
#include <SPI.h>
#include <string.h>

// Static variable to store error message for flashing
static char errorMessage[50] = "";

DisplayManager::DisplayManager() : tft(TFT_CS, TFT_DC, TFT_RST), errorState(false) {
}

void DisplayManager::init() {
    Serial.println("Initializing display...");
    Serial.print("Pins: CS="); Serial.print(TFT_CS);
    Serial.print(", RST="); Serial.print(TFT_RST);
    Serial.print(", DC="); Serial.print(TFT_DC);
    Serial.print(", SCLK="); Serial.print(TFT_SCLK);
    Serial.print(", MOSI="); Serial.print(TFT_MOSI);
    Serial.print(", BL="); Serial.println(TFT_BL);
    
    // Set backlight first
    #ifdef TFT_BL
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    delay(100);
    Serial.println("Backlight set to HIGH");
    #endif
    
    // Initialize SPI
    Serial.println("Initializing SPI...");
    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    delay(100);
    
    Serial.println("Calling tft.init()...");
    // Initialize display - Portrait orientation (240x320)
    tft.init(240, 320);
    delay(200);
    
    Serial.println("Display init complete");
    
    // Portrait orientation - rotation 2 is portrait (240x320) flipped 180 degrees
    // Rotation 0 = normal, Rotation 2 = flipped 180 degrees
    tft.setRotation(0);  // Normal orientation
    Serial.println("Rotation set to portrait (2) - flipped 180 degrees");
    
    // Test with colors
    Serial.println("Starting color test...");
    tft.fillScreen(COLOR_RED);
    delay(1000);
    tft.fillScreen(COLOR_GREEN);
    delay(1000);
    tft.fillScreen(COLOR_BLUE);
    delay(1000);
    tft.fillScreen(COLOR_BLACK);
    delay(500);
    Serial.println("Color test complete");
    
    // Draw initial layout
    drawLayout();
    Serial.println("Layout drawn");
}

void DisplayManager::drawLayout() {
    // Clear screen
    tft.fillScreen(COLOR_BLACK);
    
    // Zone A: Header background
    tft.fillRect(0, 0, DISPLAY_WIDTH, ZONE_A_HEIGHT, COLOR_DARKGRAY);
    
    // Zone B: Glance data background (already black from fillScreen)
    
    // Zone C: Graph background
    tft.fillRect(0, ZONE_A_HEIGHT + ZONE_B_HEIGHT, DISPLAY_WIDTH, ZONE_C_HEIGHT, COLOR_VERY_DARK);
}

void DisplayManager::truncateString(char* str, int maxLen) {
    if (strlen(str) > maxLen) {
        str[maxLen - 3] = '.';
        str[maxLen - 2] = '.';
        str[maxLen - 1] = '.';
        str[maxLen] = '\0';
    }
}

uint16_t DisplayManager::getStatusColor(const char* status) {
    // Map status to badge colors
    if (strcmp(status, "RUNNING") == 0 || strcmp(status, "HEATING") == 0) {
        return COLOR_RED;  // Red badge for HEATING
    }
    if (strcmp(status, "IDLE") == 0) {
        return COLOR_BLUE;  // Blue badge for IDLE
    }
    if (strcmp(status, "COOLING") == 0) {
        return COLOR_GREEN;  // Green badge for COOLING
    }
    if (strcmp(status, "PAUSED") == 0) {
        return COLOR_YELLOW;
    }
    return COLOR_DARKGRAY;  // Default
}

uint16_t DisplayManager::getTemperatureColor(float temp, float target) {
    // Check if at temperature (within ±5°F)
    if (target > 0 && abs(temp - target) <= 5.0) {
        return COLOR_GREEN;  // Green when at temperature
    }
    
    // Dynamic color based on temperature
    if (temp < 500.0) {
        return COLOR_WHITE;  // White for < 500°F
    } else if (temp < 1000.0) {
        return COLOR_YELLOW;  // Yellow for 500-1000°F
    } else {
        return COLOR_ORANGE;  // Orange/Red for 1000°F+
    }
}

void DisplayManager::drawHeader(const char* profile, const char* status) {
    // Clear header zone
    tft.fillRect(0, 0, DISPLAY_WIDTH, ZONE_A_HEIGHT, COLOR_DARKGRAY);
    
    // Left: Profile name (truncate if needed)
    char profileDisplay[20];
    strncpy(profileDisplay, profile ? profile : "NO PROFILE", sizeof(profileDisplay) - 1);
    profileDisplay[sizeof(profileDisplay) - 1] = '\0';
    truncateString(profileDisplay, 15);
    
    tft.setTextColor(COLOR_WHITE);
    tft.setTextSize(1);
    tft.setCursor(5, 10);
    tft.print(profileDisplay);
    
    // Right: Status badge
    uint16_t badgeColor = getStatusColor(status);
    char statusText[15];
    strncpy(statusText, status ? status : "UNKNOWN", sizeof(statusText) - 1);
    statusText[sizeof(statusText) - 1] = '\0';
    
    // Draw rounded rectangle badge (simplified as rectangle)
    int badgeWidth = strlen(statusText) * 6 + 8;
    int badgeX = DISPLAY_WIDTH - badgeWidth - 5;
    int badgeY = 5;
    int badgeHeight = 22;
    
    tft.fillRoundRect(badgeX, badgeY, badgeWidth, badgeHeight, 3, badgeColor);
    
    // Badge text
    tft.setTextColor(COLOR_WHITE);
    tft.setTextSize(1);
    tft.setCursor(badgeX + 4, badgeY + 7);
    tft.print(statusText);
}

void DisplayManager::drawGlanceData(float currentTemp, float targetTemp, int runtime) {
    // Clear glance zone ONLY - make sure we don't accidentally clear the graph zone
    // Zone B is from ZONE_A_HEIGHT to ZONE_A_HEIGHT + ZONE_B_HEIGHT
    tft.fillRect(0, ZONE_A_HEIGHT, DISPLAY_WIDTH, ZONE_B_HEIGHT, COLOR_BLACK);
    
    // Primary: Large current temperature
    uint16_t tempColor = getTemperatureColor(currentTemp, targetTemp);
    
    // Format temperature string - use 'F' instead of degree symbol (library doesn't support it well)
    char tempStr[20];
    int tempInt = (int)currentTemp;
    snprintf(tempStr, sizeof(tempStr), "%dF", tempInt);  // Removed degree symbol
    
    // Calculate text position for centering
    tft.setTextColor(tempColor);
    tft.setTextSize(4);  // Large text (approximately 60px height)
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(tempStr, 0, 0, &x1, &y1, &w, &h);
    int textX = (DISPLAY_WIDTH - w) / 2;
    int textY = ZONE_A_HEIGHT + 30;  // Position higher to leave room for label
    int tempHeight = h;  // Store the actual height of temperature text
    
    tft.setCursor(textX, textY);
    tft.print(tempStr);
    
    // Label below temperature - use the actual temperature height, not label height
    tft.setTextColor(COLOR_LABEL_GREY);
    tft.setTextSize(1);
    tft.getTextBounds("CURRENT TEMP", 0, 0, &x1, &y1, &w, &h);
    textX = (DISPLAY_WIDTH - w) / 2;
    int labelY = textY + tempHeight + 12;  // Use tempHeight + more spacing to avoid overlap
    tft.setCursor(textX, labelY);
    tft.print("CURRENT TEMP");
    
    // Separator line
    tft.drawLine(5, ZONE_A_HEIGHT + ZONE_B_HEIGHT - 35, DISPLAY_WIDTH - 5, ZONE_A_HEIGHT + ZONE_B_HEIGHT - 35, COLOR_DIM_GREY);
    
    // Secondary row: Target and Time (split width)
    int rowY = ZONE_A_HEIGHT + ZONE_B_HEIGHT - 25;
    int leftX = 5;
    int rightX = DISPLAY_WIDTH / 2 + 5;
    
    // Left: Target temperature
    tft.setTextColor(COLOR_LABEL_GREY);
    tft.setTextSize(1);
    tft.setCursor(leftX, rowY);
    tft.print("TARGET: ");
    tft.setTextColor(COLOR_WHITE);
    snprintf(tempStr, sizeof(tempStr), "%.0fF", targetTemp);  // Removed degree symbol
    tft.print(tempStr);
    
    // Vertical divider
    tft.drawLine(DISPLAY_WIDTH / 2, rowY - 2, DISPLAY_WIDTH / 2, rowY + 12, COLOR_DIM_GREY);
    
    // Right: Time (format as HH:MM:SS)
    int hours = runtime / 3600;
    int minutes = (runtime % 3600) / 60;
    int seconds = runtime % 60;
    
    tft.setTextColor(COLOR_LABEL_GREY);
    tft.setCursor(rightX, rowY);
    tft.print("TIME: ");
    tft.setTextColor(COLOR_WHITE);
    char timeStr[12];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hours, minutes, seconds);
    tft.print(timeStr);
}

void DisplayManager::drawGraphZone(float* temperatures, float* targetTemps, int count, float minTemp, float maxTemp) {
    // Graph area coordinates - leave space for Y-axis labels on left
    const int labelAreaWidth = 35;  // Space for Y-axis labels
    const int graphX = labelAreaWidth;  // Start graph after labels
    
    // Zone C starts exactly at ZONE_A_HEIGHT + ZONE_B_HEIGHT
    const int zoneCStartY = ZONE_A_HEIGHT + ZONE_B_HEIGHT;  // y = 162
    const int graphY = zoneCStartY + 5;  // Start graph 5px into zone C for spacing
    const int graphWidth = DISPLAY_WIDTH - graphX - 5;
    const int graphHeight = ZONE_C_HEIGHT - 10;
    
    // CRITICAL: Clear the ENTIRE zone C from the start, not just the graph area
    // This ensures we clear any leftover pixels and the graph background is consistent
    tft.fillRect(0, zoneCStartY, DISPLAY_WIDTH, ZONE_C_HEIGHT, COLOR_VERY_DARK);
    
    Serial.print("Clearing zone C: y=");
    Serial.print(zoneCStartY);
    Serial.print(", height=");
    Serial.print(ZONE_C_HEIGHT);
    Serial.print(" | Drawing graph at y=");
    Serial.print(graphY);
    Serial.print(", height=");
    Serial.println(graphHeight);
    
    if (count < 2) {
        // Draw placeholder text
        tft.setTextColor(COLOR_LABEL_GREY);
        tft.setTextSize(1);
        tft.setCursor(graphX + 10, graphY + graphHeight / 2);
        tft.print("Waiting for data...");
        return;
    }
    
    // Calculate temperature range
    float tempRange = maxTemp - minTemp;
    if (tempRange < 100) tempRange = 100;  // Minimum range
    
    // Draw grid lines and Y-axis labels
    // Draw 4-5 grid lines for good visibility
    int numGridLines = 4;
    tft.setTextColor(COLOR_WHITE);
    tft.setTextSize(1);
    
    for (int i = 0; i <= numGridLines; i++) {
        float temp = minTemp + (tempRange * i / numGridLines);
        int y = graphY + graphHeight - ((temp - minTemp) / tempRange * graphHeight);
        
        // Clamp y to graph bounds
        if (y < graphY) y = graphY;
        if (y > graphY + graphHeight) y = graphY + graphHeight;
        
        // Draw dotted grid line across full width
        for (int x = graphX; x < graphX + graphWidth; x += 4) {
            tft.drawPixel(x, y, COLOR_DIM_GREY);
            if (x + 2 < graphX + graphWidth) {
                tft.drawPixel(x + 2, y, COLOR_DIM_GREY);
            }
        }
        
        // Y-axis label - position in label area
        char label[8];
        snprintf(label, sizeof(label), "%.0f", temp);
        int labelX = 5;
        int labelY = y - 4;
        // Ensure label fits within graph area vertically
        if (labelY >= graphY && labelY <= graphY + graphHeight - 8) {
            tft.setCursor(labelX, labelY);
            tft.print(label);
        }
    }
    
    // Draw X-axis labels (time markers) at bottom of graph
    // Show 4-5 time markers across the width
    int numXLabels = 4;
    int xAxisY = graphY + graphHeight + 2;  // Just below graph
    tft.setTextColor(COLOR_LABEL_GREY);
    tft.setTextSize(1);
    
    for (int i = 0; i <= numXLabels; i++) {
        int x = graphX + (graphWidth * i / numXLabels);
        // Draw small tick mark
        tft.drawLine(x, graphY + graphHeight, x, graphY + graphHeight + 3, COLOR_DIM_GREY);
        
        // Label (show relative time - oldest to newest)
        // For now, just show position markers
        if (i == 0) {
            tft.setCursor(x - 5, xAxisY);
            tft.print("O");  // Oldest
        } else if (i == numXLabels) {
            tft.setCursor(x - 5, xAxisY);
            tft.print("N");  // Newest
        }
    }
    
    // Draw target profile line (cyan, dashed) if we have target data
    if (targetTemps != nullptr) {
        int prevX = -1, prevY = -1;
        bool hasTargetData = false;
        
        for (int i = 0; i < count; i++) {
            if (targetTemps[i] > 0) {
                hasTargetData = true;
                // Calculate x position
                int x;
                if (count > 1) {
                    x = graphX + (graphWidth * i / (count - 1));
                } else {
                    x = graphX + graphWidth / 2;
                }
                int y = graphY + graphHeight - ((targetTemps[i] - minTemp) / tempRange * graphHeight);
                
                // Clamp y
                if (y < graphY) y = graphY;
                if (y > graphY + graphHeight) y = graphY + graphHeight;
                
                if (prevX >= 0) {
                    // Draw dashed line - draw segments
                    int dx = x - prevX;
                    int dy = y - prevY;
                    int steps = abs(dx);
                    if (steps > 0) {
                        for (int s = 0; s < steps; s += 6) {  // Dash pattern: 4 on, 2 off
                            int px = prevX + (dx * s / steps);
                            int py = prevY + (dy * s / steps);
                            if (px >= graphX && px < graphX + graphWidth) {
                                tft.drawPixel(px, py, COLOR_CYAN);
                                if (px + 1 < graphX + graphWidth && s + 1 < steps) {
                                    tft.drawPixel(px + 1, py, COLOR_CYAN);
                                }
                                if (px + 2 < graphX + graphWidth && s + 2 < steps) {
                                    tft.drawPixel(px + 2, py, COLOR_CYAN);
                                }
                                if (px + 3 < graphX + graphWidth && s + 3 < steps) {
                                    tft.drawPixel(px + 3, py, COLOR_CYAN);
                                }
                            }
                        }
                    }
                } else {
                    // First point - draw a dot
                    tft.fillCircle(x, y, 2, COLOR_CYAN);
                }
                prevX = x;
                prevY = y;
            }
        }
    }
    
    // Draw actual temperature line with gradient fill
    // Use the same graphX and graphWidth from above
    int prevX = -1, prevY = -1;
    uint16_t lineColor = COLOR_ORANGE;
    
    Serial.print("Drawing graph with count=");
    Serial.print(count);
    Serial.print(", minTemp=");
    Serial.print(minTemp);
    Serial.print(", maxTemp=");
    Serial.println(maxTemp);
    
    // Draw actual temperature line
    for (int i = 0; i < count; i++) {
        // Calculate x position - handle division by zero
        int x;
        if (count > 1) {
            x = graphX + (graphWidth * i / (count - 1));
        } else {
            x = graphX + graphWidth / 2;  // Center if only one point
        }
        
        int y = graphY + graphHeight - ((temperatures[i] - minTemp) / tempRange * graphHeight);
        
        // Clamp y to graph bounds
        if (y < graphY) y = graphY;
        if (y > graphY + graphHeight) y = graphY + graphHeight;
        
        // Determine color based on temperature
        if (temperatures[i] < 500) lineColor = COLOR_WHITE;
        else if (temperatures[i] < 1000) lineColor = COLOR_YELLOW;
        else lineColor = COLOR_ORANGE;
        
        if (prevX >= 0) {
            // Draw line (2px thick for visibility) - simplified for speed
            tft.drawLine(prevX, prevY, x, y, lineColor);
            // Draw second line for thickness
            if (abs(y - prevY) > 1 || abs(x - prevX) > 1) {
                tft.drawLine(prevX, prevY + 1, x, y + 1, lineColor);
            }
            
            // REMOVED gradient fill for performance - it was causing the graph to disappear
            // The gradient fill was taking too long and the graph was being cleared before it finished
        } else {
            // First point - just draw a dot
            tft.fillCircle(x, y, 2, lineColor);
        }
        
        prevX = x;
        prevY = y;
    }
    
    Serial.println("Graph drawing complete - graph should now be visible");
}

void DisplayManager::updateDisplay(float currentTemp, float targetTemp, const char* status, const char* profile, int runtime, int timeRemaining) {
    // Clear error state if we're updating normally
    errorState = false;
    
    // Update all zones (but not graph - graph updates separately)
    // IMPORTANT: Only update zones A and B, do NOT touch zone C (graph)
    // Zone A: y=0 to y=32 (ZONE_A_HEIGHT)
    // Zone B: y=32 to y=162 (ZONE_A_HEIGHT to ZONE_A_HEIGHT + ZONE_B_HEIGHT)
    // Zone C: y=162 to y=320 (graph zone - DO NOT TOUCH)
    drawHeader(profile, status);
    drawGlanceData(currentTemp, targetTemp, runtime);
    // Graph will be updated separately via drawGraph() to avoid flicker
    // Do NOT call drawLayout() or clear the graph zone here!
}

void DisplayManager::drawGraph(float* temperatures, float* targetTemps, int count, float minTemp, float maxTemp) {
    if (errorState) {
        Serial.println("drawGraph: Skipping - error state active");
        return;  // Don't draw graph if in error state
    }
    
    // Only redraw graph if we have enough data points
    // This prevents flickering by not clearing/redrawing unnecessarily
    if (count >= 2) {
        Serial.println("drawGraph: Calling drawGraphZone");
        drawGraphZone(temperatures, targetTemps, count, minTemp, maxTemp);
        Serial.println("drawGraph: drawGraphZone complete");
    } else {
        Serial.print("drawGraph: Not enough data points: ");
        Serial.println(count);
    }
}

void DisplayManager::showError(const char* error) {
    errorState = true;
    
    // Store error message for flashing display
    strncpy(errorMessage, error, sizeof(errorMessage) - 1);
    errorMessage[sizeof(errorMessage) - 1] = '\0';
    
    // Draw initial error display
    updateErrorDisplay();
    
    Serial.print("Display Error: ");
    Serial.println(error);
}

void DisplayManager::updateErrorDisplay() {
    if (errorState) {
        // Update flashing - this will be called repeatedly in loop()
        // IMPORTANT: Only affect zone B (glance data), NOT zone C (graph)
        static unsigned long lastFlash = 0;
        static bool flashState = false;
        
        unsigned long now = millis();
        
        if (now - lastFlash > 500) {  // Flash every 500ms
            flashState = !flashState;
            lastFlash = now;
            
            // Only clear/redraw zone B, never touch zone C (graph)
            // Zone B: y = ZONE_A_HEIGHT to ZONE_A_HEIGHT + ZONE_B_HEIGHT
            // Zone C: y = ZONE_A_HEIGHT + ZONE_B_HEIGHT to DISPLAY_HEIGHT
            if (flashState) {
                tft.fillRect(0, ZONE_A_HEIGHT, DISPLAY_WIDTH, ZONE_B_HEIGHT, COLOR_RED);
                
                // Error text
                tft.setTextColor(COLOR_WHITE);
                tft.setTextSize(3);
                int16_t x1, y1;
                uint16_t w, h;
                tft.getTextBounds("ERROR", 0, 0, &x1, &y1, &w, &h);
                int textX = (DISPLAY_WIDTH - w) / 2;
                int textY = ZONE_A_HEIGHT + (ZONE_B_HEIGHT - h) / 2;
                tft.setCursor(textX, textY);
                tft.print("ERROR");
                
                // Error message (stored from showError)
                if (strlen(errorMessage) > 0) {
                    tft.setTextSize(1);
                    tft.setCursor(10, textY + h + 10);
                    tft.print(errorMessage);
                }
            } else {
                // Flash off - show black (only zone B)
                tft.fillRect(0, ZONE_A_HEIGHT, DISPLAY_WIDTH, ZONE_B_HEIGHT, COLOR_BLACK);
            }
        }
    }
}


