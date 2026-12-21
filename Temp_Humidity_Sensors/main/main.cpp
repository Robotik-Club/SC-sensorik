#include <cstdio>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

struct Measurements {
    float temperature;  // °C
    float humidity;     // %
};

void Run (i2c_master_dev_handle_t sensor, const uint8_t measure[]);

extern "C" void app_main(void)
{
    // I2C einrichten: SDA = GPIO 21, SCL = GPIO 22
    i2c_master_bus_config_t busConfig = {};
    busConfig.i2c_port = I2C_NUM_0;
    busConfig.sda_io_num = GPIO_NUM_21;
    busConfig.scl_io_num = GPIO_NUM_22;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus;
    i2c_new_master_bus(&busConfig, &bus);

    // Sensor anmelden (Adresse 0x70)
    i2c_device_config_t sensorConfig = {};
    sensorConfig.device_address = 0x70;
    sensorConfig.scl_speed_hz = 100000;
    i2c_master_dev_handle_t sensor;
    i2c_master_bus_add_device(bus, &sensorConfig, &sensor);

    // Sensor aufwecken
    const uint8_t wake[] = {0x35, 0x17};
    i2c_master_transmit(sensor, wake, 2, 100);

    const uint8_t measure[] = {0x78, 0x66};

    Run(sensor, measure);
}

void Run (i2c_master_dev_handle_t sensor, const uint8_t measure[])
{
    while (true) {
        uint8_t d[6];

        // Messung starten, kurz warten, Ergebnis abholen
        esp_err_t error = i2c_master_transmit(sensor, measure, 2, 100);
        vTaskDelay(pdMS_TO_TICKS(20));

        if (error == ESP_OK) error = i2c_master_receive(sensor, d, 6, 100);

        if (error == ESP_OK)
        {
            Measurements values;
            values.temperature = -45 + 175 * ((d[0] << 8) | d[1]) / 65536.0f;
            values.humidity = 100 * ((d[3] << 8) | d[4]) / 65536.0f;
            printf("Temperatur: %.1f °C   Luftfeuchte: %.1f %%\n", values.temperature, values.humidity);
        }
        else
        {
            printf("Sensor antwortet nicht, Verkabelung prüfen\n");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
