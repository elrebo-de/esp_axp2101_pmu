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
