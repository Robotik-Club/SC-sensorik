# IoT Board v1.2 SP

ESP-IDF C++ Project on an ESP32 to read from Magnet-, Co2-, Temperature-, Humidity-, and Light-Sensors.

## Hardware & Pins

| Sensor | Type | Interface | ESP32 Pin |
| :--- | :--- | :--- | :--- |
| **Magnet Switch** | Meder MK04-1A66F-500W | Digital Input | `GPIO 18` (`SIG_18`) |
| **C02, Temp, Hum** | Stemma QT SCD4X CO2 SENSOR | I²C | `GPIO 21` (SDA), `GPIO 22` (SCL) |
| **Light** | BH1750 | I²C | `GPIO 21` (SDA), `GPIO 22` (SCL) |

## Software & Dependencies

* **Framework:** ESP-IDF (v6.1.1) in C++
* **OS:** FreeRTOS
* **Components:**
  * `esp_driver_gpio`
  * `esp-idf-lib/scd4x`
  * `esp-idf-lib/bh1750`

## How it works

**Setup:** 
* Configures Pins
* Starts I2C Bus
* Initialises SCD4X and BH1750

**Loop (every 500 ms):**
   * Reads and prints Magnetic Switch
   * Checks if SCD4X-Sensor is ready and reads and prints values
   * Reads and prints Light-Sensor
   * Delaying next iteration for 500ms

## Build & Flash

Either using the Buttons from the ESP-IDF VsC Extension,

or run:
```bash
idf.py set-target esp32
idf.py build flash monitor
```

*(If the serial port is not detected automatically, specify it with `-p`, e.g., `idf.py -p /dev/tty.usbserial-10 flash monitor` on macOS or `-p COM3` on Windows).*