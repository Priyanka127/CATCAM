#include "esp_camera.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_HX8357.h>
#include <TJpg_Decoder.h>
#include "FS.h"
#include "SD_MMC.h"

// Adafruit 3.5" TFT Pins (Moved TFT_RST from G40 -> G47 to free SD_MMC D0)
#define TFT_CLK  41
#define TFT_MOSI 42
#define TFT_CS   1
#define TFT_DC   2
#define TFT_RST  47

// Shutter Button Pin (Connect between G21 and GND)
#define SHUTTER_PIN 21

// Onboard microSD (1-bit SD_MMC) Pins on GOOUUU ESP32-S3-CAM
#define SD_CLK 39
#define SD_CMD 38
#define SD_D0  40

// OV3660 Camera Pins
#define PWDN_GPIO_NUM  -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  15
#define SIOD_GPIO_NUM  4
#define SIOC_GPIO_NUM  5
#define Y9_GPIO_NUM    16
#define Y8_GPIO_NUM    17
#define Y7_GPIO_NUM    18
#define Y6_GPIO_NUM    12
#define Y5_GPIO_NUM    10
#define Y4_GPIO_NUM    8
#define Y3_GPIO_NUM    9
#define Y2_GPIO_NUM    11
#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM  7
#define PCLK_GPIO_NUM  13

Adafruit_HX8357 tft = Adafruit_HX8357(TFT_CS, TFT_DC, TFT_RST);
bool sdReady = false;
int photoCount = 1;

bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  if (y >= tft.height()) return 0;
  tft.drawRGBBitmap(x, y, bitmap, w, h);
  return 1;
}

void initSDCard() {
  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) { // true = 1-bit mode
    Serial.println("[WARN] microSD mount failed! Check FAT32 card.");
    sdReady = false;
    return;
  }
  sdReady = true;
  // Find next unused filename so existing photos aren't overwritten
  while (SD_MMC.exists("/photo_" + String(photoCount) + ".jpg")) {
    photoCount++;
  }
  Serial.printf("[OK] microSD ready. Next file: /photo_%d.jpg\n", photoCount);
}

void savePhotoToSD(camera_fb_t *fb) {
  if (!sdReady) {
    tft.fillRect(10, 10, 220, 30, HX8357_RED);
    tft.setCursor(18, 18);
    tft.setTextColor(HX8357_WHITE);
    tft.setTextSize(2);
    tft.print("NO SD CARD!");
    delay(800);
    return;
  }

  String path = "/photo_" + String(photoCount) + ".jpg";
  File file = SD_MMC.open(path.c_str(), FILE_WRITE);
  if (!file) {
    Serial.println("[ERROR] Failed to open file for writing");
    return;
  }
  file.write(fb->buf, fb->len);
  file.close();
  Serial.printf("[SAVED] %s (%u bytes)\n", path.c_str(), fb->len);

  // Visual shutter flash + banner on TFT
  tft.drawRect(0, 0, 480, 320, HX8357_WHITE);
  tft.drawRect(1, 1, 478, 318, HX8357_WHITE);
  tft.fillRect(10, 10, 240, 30, HX8357_BLACK);
  tft.setCursor(18, 18);
  tft.setTextColor(HX8357_GREEN);
  tft.setTextSize(2);
  tft.print("SAVED: " + path);

  photoCount++;
  delay(700); // Brief freeze-frame preview + button debounce
}

void setup() {
  Serial.begin(115200);
  pinMode(SHUTTER_PIN, INPUT_PULLUP);

  SPI.begin(TFT_CLK, -1, TFT_MOSI, TFT_CS);
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(HX8357_BLACK);

  TJpgDec.setJpgScale(1);
  TJpgDec.setSwapBytes(false);
  TJpgDec.setCallback(tft_output);

  initSDCard();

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
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_HVGA; // 480x320
  config.jpeg_quality = 8;
  config.fb_count     = 2;
  config.fb_location  = CAMERA_FB_IN_PSRAM;
  config.grab_mode    = CAMERA_GRAB_LATEST;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("[ERROR] Camera init failed");
    return;
  }

  // Right-side up orientation for OV3660
  sensor_t *s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 0);
  }
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;

  TJpgDec.drawJpg(0, 0, fb->buf, fb->len);

  // Check if shutter button is pressed (LOW = pressed)
  if (digitalRead(SHUTTER_PIN) == LOW) {
    savePhotoToSD(fb);
  }

  esp_camera_fb_return(fb);
}