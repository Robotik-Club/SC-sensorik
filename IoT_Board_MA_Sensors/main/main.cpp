// IoT Board v1.0 MA: reads BH1750 (light), SHTC3 (temperature, humidity) and a PIR motion sensor.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

constexpr gpio_num_t PIN_SDA = GPIO_NUM_21;
constexpr gpio_num_t PIN_SCL = GPIO_NUM_22;
constexpr gpio_num_t PIN_PIR = GPIO_NUM_19;

constexpr uint8_t BH1750_ADDR = 0x23;
constexpr uint8_t SHTC3_ADDR = 0x70;
constexpr int TIMEOUT_MS = 100;

static i2c_master_dev_handle_t addDevice(i2c_master_bus_handle_t bus, uint8_t address) {
    i2c_device_config_t cfg = {};
    cfg.device_address = address;
    cfg.scl_speed_hz = 100000;
    i2c_master_dev_handle_t device = nullptr;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cfg, &device));
    return device;
}

static esp_err_t bh1750Start(i2c_master_dev_handle_t device) {
    const uint8_t powerOn = 0x01;
    const uint8_t continuousHighRes = 0x10;
    esp_err_t err = i2c_master_transmit(device, &powerOn, 1, TIMEOUT_MS);
    if (err != ESP_OK) return err;
    return i2c_master_transmit(device, &continuousHighRes, 1, TIMEOUT_MS);
}

static esp_err_t bh1750Read(i2c_master_dev_handle_t device, float &lux) {
    uint8_t data[2];
    esp_err_t err = i2c_master_receive(device, data, sizeof(data), TIMEOUT_MS);
    if (err != ESP_OK) return err;
    lux = ((data[0] << 8) | data[1]) / 1.2f;
    return ESP_OK;
}

static esp_err_t shtc3Command(i2c_master_dev_handle_t device, uint16_t command) {
    const uint8_t bytes[] = {static_cast<uint8_t>(command >> 8), static_cast<uint8_t>(command & 0xFF)};
    return i2c_master_transmit(device, bytes, sizeof(bytes), TIMEOUT_MS);
}

// CRC-8 as defined in the SHTC3 datasheet: polynomial 0x31, start value 0xFF.
static uint8_t crc8(const uint8_t *data, size_t length) {
    uint8_t crc = 0xFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31) : static_cast<uint8_t>(crc << 1);
    }
    return crc;
}

static esp_err_t shtc3Read(i2c_master_dev_handle_t device, float &celsius, float &humidity) {
    esp_err_t err = shtc3Command(device, 0x3517);  // wake up
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));

    err = shtc3Command(device, 0x7866);  // measure, temperature first
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(20));

    uint8_t data[6];  // temperature, CRC, humidity, CRC
    err = i2c_master_receive(device, data, sizeof(data), TIMEOUT_MS);
    shtc3Command(device, 0xB098);  // sleep
    if (err != ESP_OK) return err;
    if (crc8(data, 2) != data[2] || crc8(data + 3, 2) != data[5]) return ESP_ERR_INVALID_CRC;

    celsius = -45.0f + 175.0f * ((data[0] << 8) | data[1]) / 65536.0f;
    humidity = 100.0f * ((data[3] << 8) | data[4]) / 65536.0f;
    return ESP_OK;
}

extern "C" void app_main() {
    i2c_master_bus_config_t busConfig = {};
    busConfig.i2c_port = I2C_NUM_0;
    busConfig.sda_io_num = PIN_SDA;
    busConfig.scl_io_num = PIN_SCL;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = 7;
    busConfig.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &bus));

    i2c_master_dev_handle_t light = addDevice(bus, BH1750_ADDR);
    i2c_master_dev_handle_t climate = addDevice(bus, SHTC3_ADDR);

    gpio_config_t pirConfig = {};
    pirConfig.pin_bit_mask = 1ULL << PIN_PIR;
    pirConfig.mode = GPIO_MODE_INPUT;
    pirConfig.pull_down_en = GPIO_PULLDOWN_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&pirConfig));

    bool lightReady = false;
    while (true) {
        // Retried until it succeeds, so a re-plugged sensor comes back.
        if (!lightReady) {
            lightReady = bh1750Start(light) == ESP_OK;
            vTaskDelay(pdMS_TO_TICKS(180));  // first measurement
        }

        float lux = 0;
        if (lightReady && bh1750Read(light, lux) == ESP_OK) {
            printf("Light: %.0f lx | ", lux);
        } else {
            lightReady = false;
            printf("Light: error | ");
        }

        float celsius = 0, humidity = 0;
        esp_err_t err = shtc3Read(climate, celsius, humidity);
        if (err == ESP_OK)
            printf("Temp: %.1f C | Humidity: %.1f %% | ", celsius, humidity);
        else
            printf("Climate: %s | ", esp_err_to_name(err));

        printf("Motion: %s\n", gpio_get_level(PIN_PIR) ? "yes" : "no");
        if (!gpio_get_level(PIN_SDA)) printf("SDA (GPIO 21) is held low: check wiring and sensor power\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
