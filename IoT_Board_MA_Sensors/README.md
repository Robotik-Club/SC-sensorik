# IoT Board v1.0 MA

ESP-IDF C++ project on an **ESP32** that reads **temperature**, **humidity**, **light** and **motion**.

## Hardware & Pins

| Sensor | Measures | Interface | ESP32 Pin | State |
| :--- | :--- | :--- | :--- | :--- |
| **Soldered SHTC3** | Temperature, humidity | I2C, `0x70` | `GPIO 21` (SDA), `GPIO 22` (SCL) | tested on the board |
| **Joy-IT PIR** | Motion | Digital input | `GPIO 19` | tested on the board |
| **BH1750** | Light | I2C, `0x23` | `GPIO 21` (SDA), `GPIO 22` (SCL) | not working yet |

With the BH1750 plugged in, SDA was held low on the last test. The cause is not known.

## Software

- **Framework:** ESP-IDF v6.1.1, C++
- **Drivers:** `esp_driver_i2c`, `esp_driver_gpio`, no external components

## How it works

- **Setup:** configures the I2C bus, both I2C sensors and the PIR pin.
- **Loop:** reads light, temperature, humidity and motion, prints one line and waits 2 seconds.
- **Errors:** a sensor that does not answer is reported instead of printing a value. A held-low SDA line is reported too.

## Build & Flash

Use the buttons of the ESP-IDF extension for VS Code, or run:

```bash
idf.py set-target esp32
idf.py build flash monitor
```
