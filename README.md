# AXP2101 Power Management Unit component

A C++ Singleton class to access an AXP2101 power management unit as an ESP-IDF component. It runs on any ESP32 processor and is built using the ESP-IDF build system in version 5.5+.

The component is implemented as C++ class `Axp2101Pmu`.

This component can be used to configure the AXP2101 and to retrieve data like battery and charging status.

The component uses an internal task to refresh the internal data every 30 seconds (or according to the rate set with method `setPmuDataRefreshRate()`)

## Connecting the Component and Usage

You need to include `axp2101_pmu.hpp` and initialize the class `Axp2101Pmu`.

```
/*
 * Example program to use axp2101_pmu functionality with elrebo-de/esp_axp2101_pmu
 */

//#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "bsp/esp-bsp.h"

#include "i2c_master.hpp"
#include "axp2101_pmu.hpp"

static const char *tag = "Axp2101Pmu Test";

extern "C" void reportingTask(void * arg) {
    while(1) {
        /* Use the user_data */
        Axp2101Pmu *axp2101Pmu = (Axp2101Pmu *) arg;
        ESP_LOGI(tag, "ReportingTask");
        ESP_LOGI(tag, " BatteryVoltage: %u mV", axp2101Pmu->getBatteryVoltageMv());
        ESP_LOGI(tag, " BatteryPercentage: %u %%", axp2101Pmu->getBatteryPercentage());
        ESP_LOGI(tag, " ChargeStatus: %u", axp2101Pmu->getChargeStatus());
        ESP_LOGI(tag, " isCharging: %s", axp2101Pmu->isCharging() ? "true" : "false");

        vTaskDelay(2000 / portTICK_PERIOD_MS); // delay 2 seconds
    }
}

extern "C" void app_main(void)
{
    // short delay to reconnect logging
    vTaskDelay(pdMS_TO_TICKS(500)); // delay 0.5 seconds

    ESP_LOGI(tag, "Example Program");

    // Initialize the board's default I2C bus
    ESP_ERROR_CHECK(bsp_i2c_init());
    // Retrieve the bus handle to add a custom I2C device (ESP-IDF v5.x new I2C driver)
    i2c_master_bus_handle_t busHandle = bsp_i2c_get_handle();

    /* Initialize Axp2101Pmu class */
    ESP_LOGI(tag, "Axp2101Pmu");
    // get pointer to Axp2101Pmu class instance
    Axp2101Pmu* axp2101Pmu = &Axp2101Pmu::getInstance();

    // initialize Axp2101Pmu
    axp2101Pmu->setI2cMasterByBusHandle(busHandle);
    axp2101Pmu->setPmuDataRefreshRate(10000); // sets the pmu data refresh rate to 10 seconds
    axp2101Pmu->initialize(); // creates an instance of I2cMaster class, creates an instance of I2cDevice class and creates a task to retrieve the PMU data every 10 seconds

    // create a task to report PMU data on the log every 2 seconds
    TaskHandle_t reportingTaskHandle;
    xTaskCreate(reportingTask, "reportingTask", 4096, (void *) axp2101Pmu, 10, &reportingTaskHandle);

    vTaskDelay(pdMS_TO_TICKS(60000)); // delay 1 minute

    ESP_LOGI(tag, "DisableSpeakerAmplifier");
    axp2101Pmu->disableSpeakerAmplifier();

    vTaskDelay(pdMS_TO_TICKS(10000)); // delay 10 seconds
    ESP_LOGI(tag, "Stop the reportingTask");
    vTaskDelete(reportingTaskHandle);

    vTaskDelay(pdMS_TO_TICKS(10000)); // delay 10 seconds

    ESP_LOGI(tag, "powerOff");
    vTaskDelay(pdMS_TO_TICKS(1000)); // delay 1 second
    axp2101Pmu->powerOff();
}
```

## API
The API of the component is located in the include directory ```include/axp2101_pmu.hpp``` and defines the
C++ class ```Axp2101Pmu```. 

```Axp2101Pmu``` is a Singleton class.

With this call you get a pointer to the Singleton instance:

```C++
    Axp2101Pmu* axp2101Pmu = &Axp2101Pmu::getInstance();
```
To initialize the class, you use these methods:
* `setI2cMaster(I2cMaster *i2c)` to set a pointer to the already defined I2CMaster class.
* `setI2CMasterByBusHandle(i2c_master_bus_handle_t bus_handle)` to ceate an I2cMaster class from a i2c_master_bus_handle.
* `setPmuDataRefreshRate(int pmuDtaRefreshRate)` to set the rate to refresh the PMU data (default is 30000 (30 seconds).
* `initialize()` to initialize the class and start the internal pmDataTask.


```C++
/* class Axp2101Pmu
   Class to control a Power Management Unit of type AXP2101
   which is e.g. used in a M5STACK CORE2 V1.1

   Axp2101Pmu is a Singleton class which addresses the AXP2101 Power Management Unit of the board in use.

   First set the I2CMaster.
   Then initialize the class. This uses or creates the I2cDevice for the AXP2101 PMU.

   Now the other methods are available.

   -
   Source of Singleton class structure - https://stackoverflow.com/a/1008289
   Posted by Loki Astari, modified by community. See post 'Timeline' for change history
   Retrieved 2026-02-01, License - CC BY-SA 4.0
*/

class Axp2101Pmu
{
    public:
        static Axp2101Pmu& getInstance();
        bool isInitialized();

        void setI2cMaster(I2cMaster *i2c);
        void setI2cMasterByBusHandle(i2c_master_bus_handle_t bus_handle);
        void setPmuDataRefreshRate(int pmuDataRefreshRate);
        void initialize();

        void refreshData();

        uint16_t getBatteryVoltageMv();
        uint8_t getBatteryPercentage();
        uint8_t getChargeStatus();
        bool isCharging();
        int getPmuDataRefreshRate();

        esp_err_t disableSpeakerAmplifier();
        esp_err_t disconnectVbus();
        esp_err_t powerOff();

    private:
        Axp2101Pmu(); // Constructor
        ~Axp2101Pmu(); // Destructor

        std::string tag_ = "Axp2101Pmu";

        I2cMaster *i2c_;
        bool deleteI2c_;

        I2cDevice *i2cDevice_;
        bool deleteI2cDevice_;

        bool initialized_;

        int pmuDataRefreshRate_;
        TaskHandle_t pmuDataTaskHandle_;

        uint16_t batteryVoltageMv_;
        uint8_t batteryPercentage_;
        uint8_t chargeStatus_;
        bool isCharging_;

    public:
        Axp2101Pmu(Axp2101Pmu const&) = delete;
        void operator=(Axp2101Pmu const&) = delete;
};
```

# License
This component is provided under the Apache-2.0 license.
