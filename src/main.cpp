// SPDX-FileCopyrightText: 2016 Sandeep Mistry
// SPDX-FileCopyrightText: 2022 Earle F. Philhower, III
// SPDX-FileCopyrightText: 2023 Ladyada for Adafruit Industries
//
// SPDX-License-Identifier: MIT

/*
  Simple square wave generator using I2S on ESP32-S3 (Arduino framework).
  Outputs stereo (L+R) to a MAX98357/ MAX08357 compatible I2S amplifier.

  Originally targeted RP2040 Arduino I2S; rewritten to use
  ESP-IDF I2S driver on ESP32-S3.
*/

#include <Arduino.h>
#include "driver/i2s.h"

// GPIO pin numbers
#define pBCLK A2 // BIT CLOCK (BCLK)
#define pWS   A1 // WORD SELECT / LRCLK (WS)
#define pDOUT A0 // DATA OUT (DIN on amp)

const int frequency = 440; // frequency of square wave in Hz
const int amplitude = 500; // amplitude of square wave
const int sampleRate = 16000; // 16 KHz is a good quality

const int halfWavelength = (sampleRate / frequency); // half wavelength of square wave

int16_t sample = amplitude; // current sample value
int count = 0;

void setup() {
  Serial.begin(115200);
  // Give time for serial to open in some environments
  delay(100);
  Serial.println("ESP32-S3 I2S simple tone");

  // I2S configuration (legacy driver API for Arduino-ESP32)
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = sampleRate,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT, // stereo (L,R)
    // Use standard I2S. Some cores define *_STAND_* instead of *_I2S
#ifdef I2S_COMM_FORMAT_STAND_I2S
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
#else
    .communication_format = (i2s_comm_format_t)(I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB),
#endif
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
#if (ESP_IDF_VERSION_MAJOR >= 4)
    .use_apll = false,
#endif
#ifdef I2S_CHANNEL_MONO
    .tx_desc_auto_clear = true,
#else
    .tx_desc_auto_clear = true,
#endif
#ifdef CONFIG_IDF_TARGET_ESP32S3
    .fixed_mclk = 0,
#endif
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = pBCLK,
    .ws_io_num = pWS,
    .data_out_num = pDOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  // Install and start I2S driver
  esp_err_t ret = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  if (ret != ESP_OK) {
    Serial.printf("i2s_driver_install failed: %d\n", ret);
    while (true) delay(1000);
  }

  ret = i2s_set_pin(I2S_NUM_0, &pin_config);
  if (ret != ESP_OK) {
    Serial.printf("i2s_set_pin failed: %d\n", ret);
    while (true) delay(1000);
  }

  // Ensure sample rate is set (some cores require explicit call)
  i2s_set_sample_rates(I2S_NUM_0, sampleRate);
}

void loop() {
  if (count % halfWavelength == 0) {
    // invert the sample every half wavelength count multiple to generate square wave
    sample = -1 * sample;
  }

  // write the same sample twice (stereo L+R)
  int16_t lr[2] = { sample, sample };
  size_t bytes_written = 0;
  i2s_write(I2S_NUM_0, (const void*)lr, sizeof(lr), &bytes_written, portMAX_DELAY);

  // increment the counter for the next sample
  count++;
}
