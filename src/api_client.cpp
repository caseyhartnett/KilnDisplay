#include "api_client.h"

ApiClient::ApiClient() : useWebSocket(false), lastWebSocketReconnect(0), hasLatestData(false) {
    memset(&latestData, 0, sizeof(KilnData));
}

bool ApiClient::connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
        return true;
    }
    
    Serial.print("Connecting to WiFi: \"");
    Serial.print(WIFI_SSID);
    Serial.println("\"");
    Serial.println("Note: ESP32 only supports 2.4 GHz networks");
    
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();  // Disconnect any previous connection
    delay(100);
    
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {  // Increased to 30 attempts (15 seconds)
        delay(500);
        Serial.print(".");
        attempts++;
        
        // Print status every 5 attempts
        if (attempts % 10 == 0) {
            Serial.print(" [Status: ");
            Serial.print(WiFi.status());
            Serial.print("] ");
        }
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.print("WiFi connected! IP address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Signal strength (RSSI): ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
        return true;
    } else {
        Serial.println();
        Serial.print("WiFi connection failed! Status code: ");
        Serial.println(WiFi.status());
        Serial.println("Possible issues:");
        Serial.println("  - Network not in range");
        Serial.println("  - Network is 5 GHz only (ESP32 needs 2.4 GHz)");
        Serial.println("  - Wrong SSID or password");
        Serial.println("  - Router not broadcasting 2.4 GHz network");
        return false;
    }
}

void ApiClient::onWebSocketMessage(WebsocketsMessage message) {
    Serial.print("WebSocket message received: ");
    Serial.println(message.data());
    
    if (parseKilnDataFromJson(message.data(), latestData)) {
        hasLatestData = true;
        Serial.print("Updated: Temp=");
        Serial.print(latestData.temperature);
        Serial.print("F, State=");
        Serial.println(latestData.status);
    }
}

bool ApiClient::connectWebSocket() {
    if (wsClient.available()) {
        return true;  // Already connected
    }
    
    snprintf(urlBuffer, sizeof(urlBuffer), "ws://%s:%d/status", 
             KILN_API_BASE_URL, KILN_API_PORT);
    
    Serial.print("Connecting to WebSocket: ");
    Serial.println(urlBuffer);
    
    // Set up message handler before connecting
    wsClient.onMessage([this](WebsocketsMessage message) {
        this->onWebSocketMessage(message);
    });
    
    bool connected = wsClient.connect(urlBuffer);
    
    if (connected) {
        Serial.println("WebSocket connected! Waiting for data...");
        useWebSocket = true;
        hasLatestData = false;  // Reset until we get first message
        return true;
    } else {
        Serial.println("WebSocket connection failed, will use HTTP fallback");
        useWebSocket = false;
        return false;
    }
}

bool ApiClient::parseKilnDataFromJson(const String& json, KilnData& data) {
    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, json);
    
    if (error) {
        Serial.print("JSON parse error: ");
        Serial.println(error.c_str());
        return false;
    }
    
    // Extract data from JSON - TheKilnGod WebSocket format
    data.temperature = doc["temperature"] | 0.0;
    data.target_temperature = doc["target"] | 0.0;
    
    const char* status = doc["state"] | "UNKNOWN";
    strncpy(data.status, status, sizeof(data.status) - 1);
    data.status[sizeof(data.status) - 1] = '\0';
    
    const char* profile = doc["profile"];
    if (profile && strcmp(profile, "null") != 0 && strlen(profile) > 0) {
        strncpy(data.profile_name, profile, sizeof(data.profile_name) - 1);
        data.profile_name[sizeof(data.profile_name) - 1] = '\0';
    } else {
        strncpy(data.profile_name, "None", sizeof(data.profile_name) - 1);
    }
    
    // Calculate time remaining from totaltime and runtime
    int totaltime = doc["totaltime"] | 0;
    data.runtime = doc["runtime"] | 0;
    data.time_remaining = (totaltime > data.runtime) ? (totaltime - data.runtime) : 0;
    
    data.heat_rate = doc["heat_rate"] | 0.0;
    data.valid = true;
    
    return true;
}

bool ApiClient::fetchKilnData(KilnData& data) {
    // Use WebSocket if available and we have data
    if (useWebSocket && wsClient.available() && hasLatestData) {
        data = latestData;
        return true;
    }
    
    // If WebSocket not connected, try to connect
    if (!useWebSocket || !wsClient.available()) {
        unsigned long now = millis();
        if (now - lastWebSocketReconnect > 5000) {  // Try reconnect every 5 seconds
            lastWebSocketReconnect = now;
            connectWebSocket();
        }
    }
    
    // Fallback to HTTP if WebSocket not available
    // Try /api/stats endpoint
    snprintf(urlBuffer, sizeof(urlBuffer), "http://%s:%d/api/stats", 
             KILN_API_BASE_URL, KILN_API_PORT);
    
    http.begin(urlBuffer);
    http.setTimeout(API_TIMEOUT);
    
    int httpCode = http.GET();
    
    if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        http.end();
        
        if (parseKilnDataFromJson(payload, data)) {
            return true;
        }
    } else {
        Serial.print("HTTP /api/stats failed: ");
        Serial.println(httpCode);
    }
    
    http.end();
    data.valid = false;
    return false;
}

void ApiClient::poll() {
    if (useWebSocket && wsClient.available()) {
        wsClient.poll();
    }
}

void ApiClient::disconnect() {
    http.end();
    WiFi.disconnect();
}



