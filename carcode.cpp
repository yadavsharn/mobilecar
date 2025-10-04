make fixes in the code based on this library https://github.com/kobatan/OV7670-ESP32

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <ov7670.h> // Make sure your ov7670 library is ESP32 compatible

// WiFi credentials
const char* ssid = "Nothing Phone";
const char* password = "shantanu";

// Server URL
const char* serverURL = "http://192.168.1.20:5000";

// OV7670 camera pin configuration
const camera_config_t cam_conf = {
  .D0 = 36, .D1 = 39, .D2 = 34, .D3 = 35, .D4 = 32, .D5 = 33,
  .D6 = 25, .D7 = 26, .XCLK = 27, .PCLK = 14, .VSYNC = 13,
  .xclk_freq_hz = 10000000, // 10 MHz
  .ledc_timer = LEDC_TIMER_0, .ledc_channel = LEDC_CHANNEL_0
};

// TFT display pins
#define TFT_DC 16
#define TFT_CS 5
#define TFT_RST 17

// Buzzer pin
#define BUZZER 12

// Initialize TFT and Camera
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
OV7670 cam;

// Car data
String carCommand = "STOP";
String carSpeed = "0 km/h";
String carLocation = "28.7041° N, 77.1025° E";
String organLife = "3 hours left";

void setup() {
  Serial.begin(115200);
  
  // Connect to Wi-Fi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");

  // Initialize TFT
  tft.initR(INITR_144GREENTAB);
  tft.setRotation(3);
  tft.fillScreen(ST77XX_BLACK);

  // Initialize Camera
  if (!cam.init(cam_conf)) {
    Serial.println("Camera init failed!");
    while (true); // Halt if camera doesn't initialize
  } else {
    Serial.println("Camera initialized successfully!");
  }

  // Initialize buzzer
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);  // Buzzer off initially
}

void loop() {
  fetchCarCommandAndSendData();
  displayCarStatus();
  delay(2000);
}

// Display car data on the TFT
void displayCarStatus() {
  tft.fillRect(0, 0, 160, 120, ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);

  tft.setCursor(0, 10);
  tft.print("Car Command: ");
  tft.println(carCommand);

  tft.setCursor(0, 30);
  tft.print("Speed: ");
  tft.println(carSpeed);

  tft.setCursor(0, 50);
  tft.print("Location: ");
  tft.println(carLocation);

  tft.setCursor(0, 70);
  tft.print("Organ Life: ");
  tft.println(organLife);
}

// Fetch car command and send data
void fetchCarCommandAndSendData() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);

    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      DynamicJsonDocument doc(1024);
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {
        carCommand = doc["command"] | "STOP";
        sendCarDataToServer();
      } else {
        Serial.println("JSON parsing error");
      }
    } else {
      Serial.print("GET request failed. HTTP code: ");
      Serial.println(httpCode);
    }

    http.end();
  } else {
    Serial.println("WiFi not connected");
  }
}

// Send car status + captured image
void sendCarDataToServer() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);

    DynamicJsonDocument doc(1024);
    doc["speed"] = carSpeed;
    doc["location"] = carLocation;
    doc["organ_life"] = organLife;

    uint8_t *image = cam.capture();
    if (image != nullptr) {
      String base64Image = encodeBase64(image, cam.width * cam.height * 2); // Assuming RGB565 (16-bit)
      doc["image"] = base64Image;
    } else {
      doc["image"] = ""; // No image captured
      Serial.println("Camera capture failed!");
    }

    String jsonData;
    serializeJson(doc, jsonData);

    http.addHeader("Content-Type", "application/json");
    int httpCode = http.POST(jsonData);

    if (httpCode > 0) {
      Serial.println("Data sent successfully!");
    } else {
      Serial.println("Failed to send data!");
    }

    http.end();
  }
}

// Base64 encode function
String encodeBase64(uint8_t *data, size_t len) {
  static const char *base64_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String result = "";

  int val = 0, valb = -6;
  for (size_t i = 0; i < len; i++) {
    val = (val << 8) + data[i];
    valb += 8;
    while (valb >= 0) {
      result += base64_chars[(val >> valb) & 0x3F];
      valb -= 6;
    }
  }
  if (valb > -6) result += base64_chars[((val << 8) >> (valb + 8)) & 0x3F];
  while (result.length() % 4) result += '=';

  return result;
}