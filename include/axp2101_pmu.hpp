/*
 * axp2101_pmu.hpp
 *
 *      Author: christophoberle
 *
 * this work is licenced under the Apache-2.0 licence
 */

#ifndef AXP2101_PMU_HPP_
#define AXP2101_PMU_HPP_

#include <string>
#include "i2c_master.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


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

#endif /* AXP2101_PMU_HPP_ */
