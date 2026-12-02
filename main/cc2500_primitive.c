#include "cc2500_primitive.h"

#include <esp_log.h>
#include <esp_timer.h>
#include <stdint.h>
#include <freertos/FreeRTOS.h>

/*
 *  Primitive/low-level functions
 */

esp_err_t cs_low(const cc2500_t* dev) {
    const esp_err_t ret = gpio_set_level(dev->cs_pin, LOGIC_LOW);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}


esp_err_t cs_high(const cc2500_t* dev) {
    esp_err_t ret = gpio_set_level(dev->cs_pin, LOGIC_HIGH);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}


esp_err_t cc2500_wait_chip_rdyn(cc2500_t* dev, uint32_t timeout_us) {
    if (!dev || !dev->bus) {
        return ESP_ERR_INVALID_ARG;
    }

    // Default timeout
    // Based on t_{sp,pd} CSn low to positive edge on SCLK, in power-down mode takes at least 150 μs,
    // so an extra 10 μs is added as a buffer.
    if (timeout_us == DEFAULT) {
        timeout_us = 160;
    }

    const int64_t start = esp_timer_get_time();

    while (esp_timer_get_time() - start <= timeout_us) {
        if (gpio_get_level(dev->bus->miso_pin) == LOGIC_LOW) {
            return ESP_OK;
        }
        esp_rom_delay_us(1);
    }

    // Final check for edge cases where the if in the while loop was checked at
    // 159 μs, but the while loop restarted its iteration at a value larger than 160 μs
    if (gpio_get_level(dev->bus->miso_pin) == LOGIC_LOW) {
        return ESP_OK;
    }

    return ESP_ERR_TIMEOUT;
}


esp_err_t spi_transfer(cc2500_t* dev, spi_transaction_t* transaction) {
    esp_err_t ret = cs_low(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cc2500_wait_chip_rdyn(dev, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = spi_device_transmit(dev->handle, transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cs_high(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}