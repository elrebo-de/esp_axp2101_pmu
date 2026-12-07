/*
 * axp2101_pmu.cpp
 *
 *      Author: christophoberle
 *
 * this work is licenced under the Apache 2.0 licence
 */

#include <string>

#include "sdkconfig.h"
#include "esp_log.h"

#include "axp2101_pmu.hpp"

extern "C" void pmuDataTask(void * arg);

Axp2101Pmu::Axp2101Pmu() : i2c_(NULL), deleteI2c_(false), i2cDevice_(NULL), deleteI2cDevice_(false), initialized_(false), pmuDataRefreshRate_(30000) {}

Axp2101Pmu& Axp2101Pmu::getInstance() {
    static Axp2101Pmu instance; // Guaranteed to be destroyed. Instantiated on first use.
    return instance;
}

bool Axp2101Pmu::isInitialized() {
    return initialized_;
}

void Axp2101Pmu::setI2cMaster(I2cMaster *i2c) {
    i2c_ = i2c;
}

void Axp2101Pmu::setI2cMasterByBusHandle(i2c_master_bus_handle_t bus_handle) {
    i2c_ = new I2cMaster("I2cMaster for AXP2101", bus_handle);
    deleteI2c_ = true;
}

void Axp2101Pmu::setPmuDataRefreshRate(int pmuDataRefreshRate) {
    pmuDataRefreshRate_ = pmuDataRefreshRate;
}

void Axp2101Pmu::initialize() {
    if(i2c_ != NULL) {
        i2cDevice_ = i2c_->GetDeviceByAddress(0x34);
        if(i2cDevice_ == NULL) {
            // Add the AXP2101 PMU device
            i2cDevice_ = new I2cDevice(
                                 std::string("AXP2101 PMU"), // tag
                                 std::string("AXP2101"), // deviceName
                                 (i2c_addr_bit_len_t) I2C_ADDR_BIT_LEN_7, // devAddrLength
                                 (uint16_t) 0x34, // deviceAddress of AXP2101 PMU
                                 (uint32_t) 400000 // sclSpeedHz
                             );
            i2c_->AddDevice(i2cDevice_);
            deleteI2cDevice_ = true;
        }
        if(i2cDevice_ != NULL) {
            if(pmuDataTaskHandle_ == NULL) {
                xTaskCreate(
                    pmuDataTask,
                    "pmuDataTask",
                    4096,
                    (void *) this,
                    10,
                    &pmuDataTaskHandle_
                );
                initialized_ = true;
            }
        }
    }
}

void Axp2101Pmu::refreshData() {
    uint8_t msb = i2cDevice_->ReadRegister(0x34);
    uint8_t lsb = i2cDevice_->ReadRegister(0x35);

    batteryVoltageMv_ = (msb << 8) | (lsb);
    batteryPercentage_ = i2cDevice_->ReadRegister(0xA4); // Value directly represents %
    uint8_t statusReg = i2cDevice_->ReadRegister(0x01);
    chargeStatus_ = statusReg & 0x07;
    // It is actively charging if the charge_status is between 0 and 3
    isCharging_ = (chargeStatus_ <= 3);
}

uint16_t Axp2101Pmu::getBatteryVoltageMv() {
    return batteryVoltageMv_;
}

uint8_t Axp2101Pmu::getBatteryPercentage() {
    return batteryPercentage_;
}

uint8_t Axp2101Pmu::getChargeStatus() {
    return chargeStatus_;
}

bool Axp2101Pmu::isCharging() {
    return isCharging_;
}

int Axp2101Pmu::getPmuDataRefreshRate() {
    return pmuDataRefreshRate_;
}

esp_err_t Axp2101Pmu::disableSpeakerAmplifier() {
    // ** Disable speaker amplifier **
    // Read current LDO enable register (0x90) so LCD/Touch rails stay untouched
    uint8_t regVal = i2cDevice_->ReadRegister(0x90);
    if(regVal == 0) return ESP_FAIL; // 0 could mean, that ReadRegister failed
    // Clear bit 2 to turn off ALDO3 (speaker amplifier enable)
    regVal &= ~(1 << 2);
    return i2cDevice_->WriteRegister(0x90, regVal);
}

esp_err_t Axp2101Pmu::disconnectVbus() {
    return i2cDevice_->WriteRegister(0x18, 0x0f); // disconnect Vbus
}

esp_err_t Axp2101Pmu::powerOff() {
    return i2cDevice_->WriteRegister(0x10, 0x31); // power off
}

Axp2101Pmu::~Axp2101Pmu() {
    if(pmuDataTaskHandle_) vTaskDelete(pmuDataTaskHandle_);
    if(deleteI2cDevice_) delete i2cDevice_;
    if(deleteI2c_) delete i2c_;
}

extern "C" void pmuDataTask(void * arg) {
    while(1) {
        /* Use the user_data */
        Axp2101Pmu *axp2101Pmu = (Axp2101Pmu *) arg;
        axp2101Pmu->refreshData();

        vTaskDelay(axp2101Pmu->getPmuDataRefreshRate() / portTICK_PERIOD_MS); // delay 30 seconds
    }
}

