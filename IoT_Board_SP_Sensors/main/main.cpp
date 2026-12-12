#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "scd4x.h"
#include "bh1750.h"

// PINS
constexpr gpio_num_t MAGNET_SWITCH_GPIO = GPIO_NUM_18;
constexpr gpio_num_t I2C_SDA_GPIO       = GPIO_NUM_21;
constexpr gpio_num_t I2C_SCL_GPIO       = GPIO_NUM_22;

extern "C" void app_main(void) {
    // MAGNET SWITCH CONFIG
    gpio_config_t io_conf = {};
    io_conf.pin_bit_mask = (1ULL << MAGNET_SWITCH_GPIO); // Binds Correct Pin
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf); // Writes Config

    // I2C CONFIG
    i2cdev_init();

    // SCD4X CONFIG
    i2c_dev_t scd4x_dev = {};
    scd4x_init_desc(&scd4x_dev, I2C_NUM_0, I2C_SDA_GPIO, I2C_SCL_GPIO);
    scd4x_stop_periodic_measurement(&scd4x_dev); 
    scd4x_start_periodic_measurement(&scd4x_dev);

    // 4. BH1750 Config (Adresse 0x23 = BH1750_ADDR_LO)
    i2c_dev_t bh1750_dev = {};
    bh1750_init_desc(&bh1750_dev, BH1750_ADDR_LO, I2C_NUM_0, I2C_SDA_GPIO, I2C_SCL_GPIO);
    bh1750_setup(&bh1750_dev, BH1750_MODE_CONTINUOUS, BH1750_RES_HIGH);

    uint16_t co2 = 0,  lux = 0;
    float temp = 0, hum = 0;

    while (true) {
        int level = gpio_get_level(MAGNET_SWITCH_GPIO);
        printf("Magnet Switch: %d\n", level);

        bool ready = false;
        if (scd4x_get_data_ready_status(&scd4x_dev, &ready) == ESP_OK && ready) { // Prevents Reading when Snesors isn't ready yet
            scd4x_read_measurement(&scd4x_dev, &co2, &temp, &hum);
        }
        printf("CO2: %uppm, Temp: %.1f°C, Hum: %.2f%%\n", co2, temp, hum);

        bh1750_read(&bh1750_dev, &lux);
        printf("Lux: %ulx\n", lux);
        
        printf("\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}