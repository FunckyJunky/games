// The camera on the XIAO ESP32S3 Sense's top board: OV2640, on newer ones OV3660.
#include "app.h"
#include "esp_camera.h"
namespace cam {
static bool up = false;
static char nm[12] = "";
bool isOn() { return up; }
const char* name() { return nm; }

// the decoder's byte order isn't documented, the encoder's is (high byte first): a red square goes in and comes out again
bool be = true;
void findOrder() {
  static uint8_t red[16 * 16 * 2], back[16 * 16 * 2];
  for (int i = 0; i < 256; i++) { red[2 * i] = 0xF8; red[2 * i + 1] = 0; }
  uint8_t* j = nullptr;
  size_t n = 0;
  if (fmt2jpg(red, sizeof red, 16, 16, PIXFORMAT_RGB565, 90, &j, &n) && jpg2rgb565(j, n, back, JPG_SCALE_NONE)) be = back[2 * 136] > back[2 * 136 + 1];
  free(j);
}
bool small(const uint8_t* jpg, size_t len, int w, int h, int div, uint8_t* out) {
  (void)w; (void)h;
  return jpg2rgb565(jpg, len, out, div == 8 ? JPG_SCALE_8X : div == 4 ? JPG_SCALE_4X : div == 2 ? JPG_SCALE_2X : JPG_SCALE_NONE);
}

void look() {
  sensor_t* s = up ? esp_camera_sensor_get() : nullptr;
  if (!s) return;
  bool turned = s->id.PID == OV3660_PID;      // this one sits the other way up
  s->set_vflip(s, S.flip != turned);
  s->set_hmirror(s, S.mirror);
  if (s->id.PID == OV2640_PID) {
    s->set_ae_level(s, S.ev);
    s->set_gainceiling(s, S.night == 2 ? GAINCEILING_128X : S.night ? GAINCEILING_32X : GAINCEILING_8X);
    // COM1 bits 7:6 let the exposure run into extra frames: 0, 3 or 7 of them. Only when it's dark, by itself.
    s->set_reg(s, 0x103, 0xC0, S.night == 2 ? 0xC0 : S.night ? 0x80 : 0);
    s->set_reg(s, 0x10F, 0x08, S.night ? 0x08 : 0);
  } else {
    s->set_ae_level(s, S.ev * 2);
    s->set_gainceiling(s, (gainceiling_t)(S.night ? 511 : 248));
    s->set_aec2(s, S.night > 0);
  }
}
bool on(bool forShot) {
  if (up) return true;
  static const framesize_t FS[] = {FRAMESIZE_QVGA, FRAMESIZE_VGA, FRAMESIZE_SVGA, FRAMESIZE_HD};
  static const int Q[] = {20, 13, 10};
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0; c.ledc_timer = LEDC_TIMER_0;
  c.pin_pwdn = -1; c.pin_reset = -1; c.pin_xclk = 10; c.pin_sccb_sda = 40; c.pin_sccb_scl = 39;
  c.pin_d7 = 48; c.pin_d6 = 11; c.pin_d5 = 12; c.pin_d4 = 14; c.pin_d3 = 16; c.pin_d2 = 18; c.pin_d1 = 17; c.pin_d0 = 15;
  c.pin_vsync = 38; c.pin_href = 47; c.pin_pclk = 13;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = forShot ? FRAMESIZE_VGA : FS[constrain(S.res, 0, 3)];
  c.jpeg_quality = forShot ? 14 : Q[constrain(S.q, 0, 2)];
  c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; c.grab_mode = CAMERA_GRAB_LATEST;
  esp_err_t e = ESP_FAIL;
  for (int i = 0; i < 3 && e != ESP_OK; i++) {
    if (i) delay(150);
    e = esp_camera_init(&c);
  }
  if (e != ESP_OK) { Serial.printf("CAMERA: not found (0x%x)\n", e); nm[0] = 0; return false; }
  up = true;
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    snprintf(nm, sizeof nm, "%s", s->id.PID == OV3660_PID ? "OV3660" : s->id.PID == OV5640_PID ? "OV5640" : s->id.PID == OV2640_PID ? "OV2640" : "CAMERA");
    if (s->id.PID == OV3660_PID) { s->set_reg(s, 0x3008, 0x40, 0); s->set_brightness(s, 1); s->set_saturation(s, -2); }
    else if (s->id.PID == OV2640_PID) s->set_reg(s, 0x109, 0x10, 0);
  }
  look();
  digitalWrite(21, LOW);                       // the orange USER LED: the camera is looking
  return true;
}
void off() {
  if (!up) return;
  sensor_t* s = esp_camera_sensor_get();
  if (s) {                                     // software standby, a few tens of mA less
    if (s->id.PID == OV3660_PID) s->set_reg(s, 0x3008, 0x40, 0x40);
    else if (s->id.PID == OV2640_PID) s->set_reg(s, 0x109, 0x10, 0x10);
  }
  esp_camera_deinit();
  up = false;
  digitalWrite(21, HIGH);
}
}
