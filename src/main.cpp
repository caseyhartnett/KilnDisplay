#include <Arduino.h>
#include <string.h>
#include "config.h"
#include "display.h"
#include "api_client.h"

// Global objects
DisplayManager display;
ApiClient apiClient;

// Temperature history for graph
float temperatureHistory[GRAPH_HISTORY_SIZE];
float targetHistory[GRAPH_HISTORY_SIZE];  // Target temperature history
int historyIndex = 0;
int historyCount = 0;

// Timing
unsigned long lastApiUpdate = 0;
unsigned long lastWiFiCheck = 0;

// Function prototypes
void updateDisplay(const KilnData& data);
void addTemperatureToHistory(float temp, float target);
void calculateGraphBounds(float* temps, int count, float& minTemp, float& maxTemp);

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("Kiln Monitor Display Starting...");
    Serial.println("Version 1.0");
    
    // Initialize display
    Serial.println("About to initialize display...");
    display.init();
    Serial.println("Display initialized, showing initial message...");
    display.showError("Initializing...");
    delay(1000);
    
    // Draw layout first so something is always visible
    display.drawLayout();
    
    // Connect to WiFi
    if (apiClient.connectWiFi()) {
        Serial.println("WiFi connected successfully");
        
        // Try to connect to WebSocket
        Serial.println("Attempting WebSocket connection...");
        if (apiClient.connectWebSocket()) {
            Serial.println("Using WebSocket for real-time updates");
        } else {
            Serial.println("WebSocket failed, will use HTTP polling");
        }
    } else {
        display.showError("WiFi Failed");
        Serial.println("Failed to connect to WiFi");
        Serial.println("Check SSID and password in config.h");
        // Don't return - keep showing error on display
    }
    
    // DO NOT call drawLayout() here - it will clear the graph!
    // The layout is already drawn, and updateDisplay() will handle updates
    
    Serial.println("Setup complete!");
}

void loop() {
    unsigned long currentMillis = millis();
    
    // Poll WebSocket if connected (needs to be called frequently)
    apiClient.poll();
    
    // Check WiFi connection periodically
    if (currentMillis - lastWiFiCheck > 30000) {  // Every 30 seconds
        lastWiFiCheck = currentMillis;
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi disconnected, attempting reconnect...");
            apiClient.connectWiFi();
            if (WiFi.status() == WL_CONNECTED) {
                apiClient.connectWebSocket();  // Try to reconnect WebSocket
            }
        }
    }
    
    // Update data from API (WebSocket updates automatically, but we check here)
    if (currentMillis - lastApiUpdate >= API_UPDATE_INTERVAL) {
        lastApiUpdate = currentMillis;
        
        KilnData data;
        if (apiClient.fetchKilnData(data)) {
            if (data.valid) {
                // Add temperature to history
                addTemperatureToHistory(data.temperature, data.target_temperature);
                
                // Update display
                updateDisplay(data);
                
                Serial.print("Temp: ");
                Serial.print(data.temperature);
                Serial.print("F, Target: ");
                Serial.print(data.target_temperature);
                Serial.print("F, Status: ");
                Serial.println(data.status);
            } else {
                Serial.println("Invalid data received");
                display.showError("Invalid Data");
            }
        } else {
            Serial.println("Failed to fetch kiln data");
            display.showError("API Error");
        }
    }
    
    // Update error display if in error state (for flashing effect)
    display.updateErrorDisplay();
    
    delay(100);  // Small delay to prevent watchdog issues
}

void updateDisplay(const KilnData& data) {
    // IMPORTANT: Update zones A and B first, then draw graph LAST
    // This ensures the graph is drawn on top and persists
    
    // Update all display zones with new data (zones A and B only)
    display.updateDisplay(
        data.temperature,
        data.target_temperature,
        data.status,
        data.profile_name,
        data.runtime,
        data.time_remaining
    );
    
    // Skip drawing graph if state is UNKNOWN (startup/initialization state)
    if (strcmp(data.status, "UNKNOWN") == 0) {
        Serial.println("Skipping graph draw - state is UNKNOWN");
        return;
    }
    
    // Draw graph LAST - this ensures it's drawn on top and won't be cleared
    // Only redraw graph when we have a new data point to avoid flicker
    // Use static variable to track last history count
    static int lastHistoryCount = 0;
    static unsigned long lastGraphUpdate = 0;
    unsigned long now = millis();
    
    // Only redraw graph if:
    // 1. We have new data (historyCount changed), OR
    // 2. It's been more than 10 seconds since last update (to catch any missed updates)
    if (historyCount > 1 && (historyCount != lastHistoryCount || (now - lastGraphUpdate > 10000))) {
        // Only redraw if we have new data or it's been a while
        lastHistoryCount = historyCount;
        lastGraphUpdate = now;
        
        // Create linearized arrays from circular buffer (most recent data in chronological order)
        // This ensures we always show the most recent data, not old data from index 0
        static float linearizedTemps[GRAPH_HISTORY_SIZE];
        static float linearizedTargets[GRAPH_HISTORY_SIZE];
        
        if (historyCount < GRAPH_HISTORY_SIZE) {
            // Buffer not full yet - data is linear from 0 to historyCount-1
            for (int i = 0; i < historyCount; i++) {
                linearizedTemps[i] = temperatureHistory[i];
                linearizedTargets[i] = targetHistory[i];
            }
        } else {
            // Buffer is full and wrapped - need to read from circular buffer
            // Start reading from historyIndex (oldest data) and wrap around
            for (int i = 0; i < historyCount; i++) {
                int idx = (historyIndex + i) % GRAPH_HISTORY_SIZE;
                linearizedTemps[i] = temperatureHistory[idx];
                linearizedTargets[i] = targetHistory[idx];
            }
        }
        
        float minTemp, maxTemp;
        calculateGraphBounds(linearizedTemps, historyCount, minTemp, maxTemp);
        Serial.print("Calling drawGraph: count=");
        Serial.print(historyCount);
        Serial.print(", min=");
        Serial.print(minTemp);
        Serial.print(", max=");
        Serial.println(maxTemp);
        display.drawGraph(linearizedTemps, linearizedTargets, historyCount, minTemp, maxTemp);
        Serial.println("drawGraph call complete - graph should persist");
    } else if (historyCount == lastHistoryCount && historyCount > 1) {
        // Graph already drawn, no need to redraw
        // Serial.println("Skipping graph redraw - no new data");  // Commented out to reduce serial spam
    }
}

void addTemperatureToHistory(float temp, float target) {
    temperatureHistory[historyIndex] = temp;
    targetHistory[historyIndex] = target;
    historyIndex = (historyIndex + 1) % GRAPH_HISTORY_SIZE;
    
    if (historyCount < GRAPH_HISTORY_SIZE) {
        historyCount++;
    }
}

void calculateGraphBounds(float* temps, int count, float& minTemp, float& maxTemp) {
    if (count == 0) {
        minTemp = 0;
        maxTemp = 100;
        return;
    }
    
    // Use only the most recent data points for bounds calculation
    // This makes the Y-axis more responsive to current temperature changes
    // and prevents old outliers from making the graph look flat
    const int RECENT_POINTS = 30;  // Use last 30 points for bounds (about 1 minute of data at 2 sec intervals)
    int startIdx = (count > RECENT_POINTS) ? (count - RECENT_POINTS) : 0;
    int numPoints = count - startIdx;
    
    minTemp = temps[startIdx];
    maxTemp = temps[startIdx];
    
    for (int i = startIdx + 1; i < count; i++) {
        if (temps[i] < minTemp) {
            minTemp = temps[i];
        }
        if (temps[i] > maxTemp) {
            maxTemp = temps[i];
        }
    }
    
    // Add some padding
    float range = maxTemp - minTemp;
    if (range < 50) {
        range = 50;  // Minimum range
    }
    minTemp = minTemp - (range * 0.1);
    maxTemp = maxTemp + (range * 0.1);
    
    Serial.print("Bounds from recent ");
    Serial.print(numPoints);
    Serial.print(" points: ");
    Serial.print(minTemp);
    Serial.print(" to ");
    Serial.println(maxTemp);
}



