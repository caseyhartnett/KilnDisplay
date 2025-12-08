#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ArduinoWebsockets.h>
#include "config.h"

using namespace websockets;

struct KilnData {
    float temperature;
    float target_temperature;
    char status[20];
    char profile_name[50];
    int time_remaining;
    int runtime;
    float heat_rate;
    bool valid;
};

class ApiClient {
private:
    HTTPClient http;
    WebsocketsClient wsClient;
    char urlBuffer[128];
    bool useWebSocket;
    unsigned long lastWebSocketReconnect;
    KilnData latestData;
    bool hasLatestData;
    bool parseKilnDataFromJson(const String& json, KilnData& data);
    void onWebSocketMessage(WebsocketsMessage message);
    
public:
    ApiClient();
    bool connectWiFi();
    bool connectWebSocket();
    bool fetchKilnData(KilnData& data);
    void poll();  // Call this in loop() for WebSocket
    void disconnect();
};

#endif



