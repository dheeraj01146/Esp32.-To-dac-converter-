#include <Arduino.h>
#include "driver/i2s.h"

// I2S Input Pins (ESP32-S3 se aane wale wires)
#define I2S_IN_BCLK  14
#define I2S_IN_WS    27
#define I2S_IN_DATA  33

// Sample Rate (ESP32-S3 ke output ke barabar rakhna, usually 44100 ya 16000)
#define SAMPLE_RATE  44100

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Starting ESP32 I2S-to-Internal-DAC Converter...");

  // 1. I2S_NUM_0 -> Internal DAC Output (GPIO 25 = L, GPIO 26 = R)
  i2s_config_t dac_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true
  };
  i2s_driver_install(I2S_NUM_0, &dac_config, 0, NULL);
  i2s_set_dac_mode(I2S_DAC_CHANNEL_BOTH_EN);

  // 2. I2S_NUM_1 -> External I2S Input (Slave RX)
  i2s_config_t i2s_in_config = {
    .mode = (i2s_mode_t)(I2S_MODE_SLAVE | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false
  };
  i2s_pin_config_t in_pins = {
    .bck_io_num = I2S_IN_BCLK,
    .ws_io_num = I2S_IN_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_IN_DATA
  };
  i2s_driver_install(I2S_NUM_1, &i2s_in_config, 0, NULL);
  i2s_set_pin(I2S_NUM_1, &in_pins);

  Serial.println("Ready! I2S Input (14, 27, 33) -> DAC Output (25, 26)");
}

void loop() {
  static int16_t buffer[512];
  size_t bytes_read = 0;
  size_t bytes_written = 0;

  // ESP32-S3 se I2S audio read karo
  i2s_read(I2S_NUM_1, buffer, sizeof(buffer), &bytes_read, portMAX_DELAY);

  if (bytes_read > 0) {
    // 16-bit signed (-32768..32767) ko internal DAC ke unsigned (0..65535) format mein shift karo
    int sample_count = bytes_read / 2;
    for (int i = 0; i < sample_count; i++) {
      buffer[i] = (uint16_t)(buffer[i] + 32768);
    }
    // Seedha GPIO 25 & 26 par bhej do
    i2s_write(I2S_NUM_0, buffer, bytes_read, &bytes_written, portMAX_DELAY);
  }
}
