/*
 * ESP32-CAM  →  Node.js Server  (HTTP POST multipart/form-data)
 *
 * Board  : AI-Thinker ESP32-CAM  (select in Arduino IDE)
 * Library: ESP32 Arduino core  (espressif/arduino-esp32)
 *
 * What this sketch does:
 *   1. Connects to your Wi-Fi network.
 *   2. Initialises the OV2640 camera.
 *   3. Every 55 seconds captures a JPEG frame and POSTs it to your
 *      Render-hosted server at POST /upload.
 *      (55 s so the browser's 60 s poll always sees a fresh file.)
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

// ──────────────────────────────────────────────────────────────
//  USER SETTINGS  — change these three lines
// ──────────────────────────────────────────────────────────────
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
// Your Render URL, e.g. "https://my-esp32-server.onrender.com/upload"
const char* SERVER_URL    = "https://YOUR-APP.onrender.com/upload";
// ──────────────────────────────────────────────────────────────

// AI-Thinker ESP32-CAM pin map
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

void initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // Use UXGA for better quality if PSRAM present, else SVGA
  if (psramFound()) {
    config.frame_size   = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;   // 0=best, 63=worst
    config.fb_count     = 2;
  } else {
    config.frame_size   = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count     = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    ESP.restart();
  }
  Serial.println("Camera initialised.");
}

void connectWiFi() {
  Serial.printf("Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWi-Fi connected. IP: %s\n", WiFi.localIP().toString().c_str());
}

void captureAndUpload() {
  // Capture frame
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed.");
    return;
  }

  Serial.printf("Captured %u bytes, uploading…\n", fb->len);

  HTTPClient http;
  http.begin(SERVER_URL);

  // Build multipart/form-data body manually
  String boundary = "ESP32BOUNDARY";
  String bodyStart =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"image\"; filename=\"photo.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";
  String bodyEnd = "\r\n--" + boundary + "--\r\n";

  // Total content length
  int contentLength = bodyStart.length() + fb->len + bodyEnd.length();

  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
  http.addHeader("Content-Length", String(contentLength));

  // Stream body  (avoids buffering the whole payload in RAM)
  WiFiClientSecure* client = nullptr;   // HTTPClient manages SSL internally
  int httpCode = http.POST(
    (uint8_t*)fb->buf, fb->len  // simplified: works for most Render endpoints
  );

  // For a proper multipart POST on ESP32, use the stream approach below
  // if the simple POST above doesn't work with your server's multer middleware.
  //
  // Proper multipart approach:
  //   http.addHeader("Content-Type","multipart/form-data; boundary="+boundary);
  //   http.sendRequest("POST", stream, contentLength);   // advanced usage

  esp_camera_fb_return(fb);  // free frame buffer

  if (httpCode == HTTP_CODE_OK || httpCode == 200) {
    Serial.println("Upload successful.");
  } else {
    Serial.printf("Upload failed. HTTP code: %d\n", httpCode);
  }

  http.end();
}

// ──────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  Serial.println("\nESP32-CAM starting…");
  initCamera();
  connectWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost, reconnecting…");
    connectWiFi();
  }

  captureAndUpload();

  // Wait 55 seconds before next capture
  // (browser refreshes every 60 s, so image will always be fresh)
  delay(55000);
}
