#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
#define WIFI_SSID "YOUR_WIFI_SSID"  // Replace with your WiFi network name
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"  // Replace with your WiFi password

// Kiln API Configuration
#define KILN_API_BASE_URL "10.0.0.252"
#define KILN_API_PORT 8081
#define API_UPDATE_INTERVAL 2000  // milliseconds (matches Raspberry Pi update rate)
#define API_TIMEOUT 5000  // milliseconds

// Display Pins (ST7789P3)
// Pin configuration for LCDWIKI E32R32P/E32N32P ESP32-32E integrated display board
// According to official specification:
// CS: IO15 (LCD screen selection control signal, low level effective)
// DC: IO2 (LCD command/data selection control signal)
// SCLK: IO14 (SPI bus clock signal, shared by LCD and touch screen)
// MOSI: IO13 (SPI bus write data signal, shared by LCD and touch screen)
// RST: EN (LCD reset control signal, low level reset, shared with ESP32-32E master)
//      Note: For ESP32, we use pin 4 as RST (EN is typically handled by board)
// BL: IO27 (LCD backlight control signal, high level backlight on, low level backlight off)
#define TFT_CS    15  // IO15 - LCD chip select
#define TFT_RST   4   // Reset pin (EN is shared, using GPIO4)
#define TFT_DC    2   // IO2 - Data/Command
#define TFT_SCLK  14  // IO14 - SPI clock
#define TFT_MOSI  13  // IO13 - SPI data out
#define TFT_BL    27  // IO27 - Backlight (HIGH = on, LOW = off)

// Display Settings - Portrait Orientation
#define DISPLAY_WIDTH  240  // Portrait width
#define DISPLAY_HEIGHT 320  // Portrait height
#define GRAPH_HISTORY_SIZE 120  // Number of data points (2 hours at 1 minute intervals, or adjust)

// Zone definitions (Portrait layout)
#define ZONE_A_HEIGHT  32   // Top 10% - Header
#define ZONE_B_HEIGHT  130  // Middle 40% - Glance Data
#define ZONE_C_HEIGHT  158  // Bottom 50% - Graph

// Colors (RGB565 format) - Dark Mode Industrial Palette
#define COLOR_BLACK        0x0000
#define COLOR_WHITE        0xFFFF
#define COLOR_RED          0xF800
#define COLOR_GREEN        0x07E0
#define COLOR_BLUE         0x001F
#define COLOR_YELLOW       0xFFE0
#define COLOR_ORANGE       0xFD20  // Hot temperature color
#define COLOR_CYAN         0x07FF  // Target profile line
#define COLOR_MAGENTA      0xF81F
#define COLOR_DARKGRAY     0x4208  // Header background
#define COLOR_LIGHTGRAY    0xC618
#define COLOR_LABEL_GREY   0x9CD1  // Label text color
#define COLOR_VERY_DARK    0x1082  // Graph background (#121212)
#define COLOR_DIM_GREY     0x4208  // Grid lines (#444444)

#endif