#include "cc2500.h"

#include <esp_log.h>
#include <esp_timer.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "cc2500_reg.h"
#include "cc2500_strobe.h"

#define TAG "CC2500"

/*
 *  Primitive/low-level functions
 */

static esp_err_t cs_low(const cc2500_t* dev) {
    const esp_err_t ret = gpio_set_level(dev->cs_pin, LOGIC_LOW);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}


static esp_err_t cs_high(const cc2500_t* dev) {
    esp_err_t ret = gpio_set_level(dev->cs_pin, LOGIC_HIGH);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}


static esp_err_t cc2500_wait_chip_rdyn(cc2500_t* dev, uint32_t timeout_us) {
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


static esp_err_t spi_transfer(cc2500_t* dev, spi_transaction_t* transaction) {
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


/*
 *
 */

/** Read one or more registers with single access, registers do not have to be in order.
 *
 * @param dev An intisalised CC2500 devices.
 * @param regs Array of want to read registers.
 * @param status [optional] Variable to return singular status byte
 * @param values Empty array same length as regs array, this will contain the value of the requested registers in the same order.
 * @param len Length of regs and values.
 * @return
 */
esp_err_t cc2500_read_regs_single(cc2500_t* dev, const uint8_t* regs, uint8_t* status, uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !regs || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // 0x00 >= reg >= 0x2F: Only registers nothing below or above, like status registers.
    for (size_t i = 0; i < len; ++i) {
        if (regs[i] > 0x2F) {
            return ESP_ERR_INVALID_ARG;
        }
    }

    // Datasheet table 16 for single read/write access the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    // Amount of bytes is length times two, since with single access every register needs to be parsed before the value
    // is returned.
    const uint8_t byte_count = len << 1U;

    uint8_t tx[byte_count];
    uint8_t rx[byte_count];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    // Set every other index to the register with read flag, to facilitate non burst access to the given registers
    for (size_t i = 0; i < byte_count; i += 2) {
        tx[i] = regs[i / 2] | CC2500_READ_FLAG;
    }

    spi_transaction_t transaction = {
        .length = byte_count * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    for (size_t i = 0; i < len; ++i) {
        values[i] = rx[(i << 1U) + 1U];
    }

    return ESP_OK;
}


/** read one or more registers with burst access.
 *
 * @param dev An intisalised CC2500 devices.
 * @param reg First array that needs to be accessed.
 * @param status [optional] Variable to return singular status byte
 * @param values Empty array same length as regs array, this will contain the value of the requested registers in the same order.
 * @param len Amount of registers to access including the first register.
 * @return
 */
esp_err_t cc2500_read_regs_burst(cc2500_t* dev, const uint8_t reg, uint8_t* status, uint8_t* values, size_t len) {
    // 0x00 <= reg <= 0x2F: Only registers nothing below or above, like status
    // registers.
    if (!dev || !dev->handle || !values || len == 0 || reg + len > 0x2F) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for burst read/write the setup data needs to stay low
    // for at least 76 ns. With a clock speed larger than 6,5 MHz, the time would
    // be less than 76 ns, which could cause errors.
    if (dev->clock_speed_hz > 6500000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[len + 1U];
    uint8_t rx[len + 1U];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    tx[0] = reg | CC2500_READ_FLAG | CC2500_BURST_FLAG;

    spi_transaction_t transaction = {
        .length = (len + 1U) * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    for (size_t i = 0; i < len; ++i) {
        values[i] = rx[i + 1U];
    }

    return ESP_OK;
}


/** Write one or more registers with single access, registers do not have to be in order.
 *
 * @param dev An intisalised CC2500 devices.
 * @param regs Array of want to read registers.
 * @param status [optional] Variable to return singular status byte
 * @param values Array of values to be written to the registers, same length as regs array.
 * @param len Length of regs and values.
 * @return
 */
esp_err_t cc2500_write_regs_single(cc2500_t* dev, const uint8_t* regs, uint8_t* status, uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !regs || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // 0x00 >= reg >= 0x2F: Only registers nothing below or above, like status registers.
    for (size_t i = 0; i < len; ++i) {
        if (regs[i] > 0x2F) {
            return ESP_ERR_INVALID_ARG;
        }
    }

    // Datasheet table 16 for single read/write the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    // Amount of bytes is length times two, since with single access every register needs to be parsed before the value
    // can be written.
    const uint8_t byte_count = len << 1U;

    uint8_t tx[byte_count];
    uint8_t rx[byte_count];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    for (size_t i = 0; i < byte_count; ++i) {
        if (i % 2 == 0) {
            tx[i] = regs[i / 2] | CC2500_WRITE_FLAG;
        } else {
            tx[i] = values[i >> 1u];
        }
    }

    spi_transaction_t transaction = {
        .length = byte_count * 8,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[1];
    }

    return ESP_OK;
}


esp_err_t cc2500_write_regs_burst(cc2500_t* dev, const uint8_t reg, uint8_t* status, uint8_t* values, size_t len) {
    // 0x00 <= reg <= 0x2F: Only registers nothing below or above, like status
    // registers.
    if (!dev || !dev->handle || !values || len == 0 || reg + len > 0x2F) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for burst read/write the setup data needs to stay low
    // for at least 76 ns. With a clock speed larger than 6,5 MHz, the time would
    // be less than 76 ns, which could cause errors.
    if (dev->clock_speed_hz > 6500000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[len + 1U];
    uint8_t rx[len + 1U];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    tx[0] = reg | CC2500_WRITE_FLAG | CC2500_BURST_FLAG;

    for (size_t i = 0; i < len; ++i) {
        tx[i + 1U] = values[i];
    }

    spi_transaction_t transaction = {
        .length = (len + 1U) * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[1];
    }

    return ESP_OK;
}


esp_err_t cc2500_read_status_reg(cc2500_t* dev, uint8_t s_reg, uint8_t* status, uint8_t* value) {
    // 0x30 >= reg >= 0x3D: Only registers nothing below or above, like status
    // registers.
    if (!dev || !dev->handle || !value || s_reg < 0x30 ||
        s_reg > 0x3D) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for single read/write the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[2] = {s_reg | CC2500_READ_FLAG | CC2500_BURST_FLAG, 0x00};
    uint8_t rx[2] = {0x00};

    spi_transaction_t transaction = {
        .length = 16,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    *value = rx[1];

    return ESP_OK;
}


esp_err_t cc2500_send_strobe(cc2500_t* dev, uint8_t strobe, uint8_t* status) {
    // 0x30 <= reg <= 0x3D: Only registers nothing below or above, like status
    // registers.
    if (!dev || !dev->handle || strobe < 0x30 || strobe > 0x3D) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for single read/write the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[1] = {strobe | CC2500_WRITE_FLAG};
    uint8_t rx[1] = {0x00};

    spi_transaction_t transaction = {
        .length = 8,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    return ESP_OK;
}


esp_err_t cc2500_read_patable_single(cc2500_t* dev, uint8_t* status, uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for single read/write the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t byte_count = len << 1U;

    uint8_t tx[byte_count];
    uint8_t rx[byte_count];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    // set every other index to the PATABLE address with read flag, to facilitate non burst access to the PATABLE.
    for (size_t i = 0; i < byte_count; i += 2) {
        tx[i] = CC2500_PATABLE_ADDR | CC2500_READ_FLAG;
    }

    spi_transaction_t transaction = {
        .length = byte_count * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    for (size_t i = 0; i < len; ++i) {
        values[i] = rx[(i << 1U) + 1U];
    }

    return ESP_OK;
}


esp_err_t cc2500_read_patable_burst(cc2500_t* dev, uint8_t* status, uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for burst read/write the setup data needs to stay low
    // for at least 76 ns. With a clock speed larger than 6,5 MHz, the time would
    // be less than 76 ns, which could cause errors.
    if (dev->clock_speed_hz > 6500000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[len + 1U];
    uint8_t rx[len + 1U];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    tx[0] = CC2500_PATABLE_ADDR | CC2500_READ_FLAG | CC2500_BURST_FLAG;

    spi_transaction_t transaction = {
        .length = (len + 1U) * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[0];
    }

    for (size_t i = 0; i < len; ++i) {
        values[i] = rx[i + 1U];
    }

    return ESP_OK;
}


esp_err_t cc2500_write_patable_single(cc2500_t* dev, uint8_t* status, const uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for single read/write the setup data needs to stay low
    // for at least 55 ns. With a clock speed larger than 9 MHz, the time would be
    // less than 55 ns, which could cause errors.
    if (dev->clock_speed_hz > 9000000) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t byte_count = len << 1U;

    uint8_t tx[byte_count];
    uint8_t rx[byte_count];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    // set every other index to the PATABLE address with read flag, to facilitate non burst access to the PATABLE.
    for (size_t i = 0; i < byte_count; ++i) {
        if (i % 2 == 0) {
            tx[i] = CC2500_PATABLE_ADDR | CC2500_READ_FLAG;
        } else {
            tx[i] = values[i >> 1u];
        }
    }

    spi_transaction_t transaction = {
        .length = byte_count * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[1];
    }

    return ESP_OK;
}


esp_err_t cc2500_write_patable_burst(cc2500_t* dev, uint8_t* status, uint8_t* values, size_t len) {
    if (!dev || !dev->handle || !values || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // Datasheet table 16 for burst read/write the setup data needs to stay low
    // for at least 76 ns. With a clock speed larger than 6,5 MHz, the time would
    // be less than 76 ns, which could cause errors.
    if (dev->clock_speed_hz > 6500000) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[len + 1U];
    uint8_t rx[len + 1U];

    memset(tx, 0x00, sizeof(tx));
    memset(rx, 0x00, sizeof(rx));

    tx[0] = CC2500_PATABLE_ADDR | CC2500_WRITE_FLAG | CC2500_BURST_FLAG;

    for (size_t i = 0; i < len; ++i) {
        tx[i + 1U] = values[i];
    }

    spi_transaction_t transaction = {
        .length = (len + 1U) * 8U,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    const esp_err_t ret = spi_transfer(dev, &transaction);
    if (ret != ESP_OK) {
        return ret;
    }

    if (status) {
        *status = rx[1];
    }

    return ESP_OK;
}


esp_err_t cc2500_read_fifo(cc2500_t* dev, uint8_t* status, uint8_t* data, size_t len) {
}


esp_err_t cc2500_reset(cc2500_t* dev) {
    // Datasheet chapter 19.1.2 Manual Reset.
    if (!dev || !dev->handle) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = gpio_set_level(dev->bus->sclk_pin, LOGIC_LOW);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(dev->bus->mosi_pin, LOGIC_LOW);
    if (ret != ESP_OK) {
        return ret;
    }

    // Hold CSn high for at least 40 μs relative to pulling CSn low
    int start = esp_timer_get_time();

    ret = cs_low(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cs_high(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    while (esp_timer_get_time() - start < 40) {
        esp_rom_delay_us(1);
    }

    ret = cs_low(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cc2500_wait_chip_rdyn(dev, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cc2500_send_strobe(dev, CC2500_STROBE_SRES, NULL);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cc2500_wait_chip_rdyn(dev, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}


static esp_err_t cc2500_bus_init(cc2500_bus_t* bus) {
    if (!bus) {
        return ESP_ERR_INVALID_ARG;
    }

    spi_bus_config_t buscfg = {
        .sclk_io_num = bus->sclk_pin,
        .mosi_io_num = bus->mosi_pin,
        .miso_io_num = bus->miso_pin,
        // Not using WP and HD or Quad SPI, set to -1.
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    const esp_err_t ret = spi_bus_initialize(bus->host, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        return ret;
    }

    bus->initialised = true;

    ESP_LOGI(
        TAG,
        "SPI bus initialized on pins clk: %d, mosi: %d, miso: %d. On host %d",
        bus->sclk_pin,
        bus->mosi_pin,
        bus->miso_pin,
        bus->host);
    return ESP_OK;
}


esp_err_t cc2500_init(cc2500_t* dev) {
    if (!dev || !dev->bus) {
        return ESP_ERR_INVALID_ARG;
    }

    dev->handle = nullptr;

    esp_err_t ret = gpio_reset_pin(dev->cs_pin);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_direction(dev->cs_pin, GPIO_MODE_OUTPUT);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = cs_high(dev);
    if (ret != ESP_OK) {
        return ret;
    }

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = dev->clock_speed_hz,
        .queue_size = 1,
        .mode = 0,
        // Manual chip select control -> datasheet chapter 10
        .spics_io_num = -1,
        .flags = SPI_DEVICE_NO_DUMMY
    };

    ret = spi_bus_add_device(dev->bus->host, &devcfg, &dev->handle);
    if (ret != ESP_OK) {
        return ret;
    }

    uint8_t partNumber;
    cc2500_read_status_reg(dev, CC2500_STATUS_PARTNUM, nullptr, &partNumber);
    if (ret != ESP_OK) {
        return ret;
    }
    if (partNumber != CC2500_PART_NUMBER) {
        ESP_LOGE(TAG,
                 "Did not get correct Partnum, expected 0x80, got: 0x%02X.\nIs the "
                 "chip properly connected?",
                 partNumber);
        return ESP_ERR_INVALID_VERSION;
    }

    if (!dev->bus->device_count) {
        dev->bus->device_count = 1;
    } else {
        dev->bus->device_count++;
    }

    ESP_LOGI(TAG,
             "Attached CC2500 on host %d, CS pin %d",
             dev->bus->host,
             dev->cs_pin);
    return ESP_OK;
}


esp_err_t cc2500_deinit(cc2500_t* dev) {
    if (!dev || !dev->handle) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = spi_bus_remove_device(dev->handle);
    if (ret != ESP_OK) {
        return ret;
    }

    dev->handle = nullptr;
    dev->bus->device_count--;

    return ret;
}


esp_err_t cc2500_bus_deinit(cc2500_bus_t* bus) {
    if (!bus) {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t ret = spi_bus_free(bus->host);
    if (ret != ESP_OK) {
        return ret;
    }

    bus->initialised = false;

    return ret;
}


void app_main(void) {
    cc2500_bus_t bus1 = {
        .host = SPI2_HOST,
        .sclk_pin = 6,
        .mosi_pin = 7,
        .miso_pin = 2
    };

    cc2500_t dev1 = {.bus = &bus1, .cs_pin = 10, .clock_speed_hz = 5000000};

    cc2500_bus_init(&bus1);
    cc2500_init(&dev1);

    ESP_ERROR_CHECK(cc2500_reset(&dev1));

    uint8_t value;
    ESP_ERROR_CHECK(cc2500_read_reg(&dev1, CC2500_REG_PKTCTRL1, NULL, &value));
    ESP_LOGI(TAG, "Packet Control 1: %d", value);

    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FSCTRL1, NULL, 0x09));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FREQ2, NULL, 0x5D));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FREQ1, NULL, 0x93));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FREQ0, NULL, 0xB1));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_MDMCFG4, NULL, 0x2D));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_MDMCFG3, NULL, 0x3B));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_MDMCFG2, NULL, 0x73));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_CHANNR, NULL, 0x03));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_DEVIATN, NULL, 0x00));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FREND1, NULL, 0xB6));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_MCSM0, NULL, 0x18));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FOCCFG, NULL, 0x1D));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_BSCFG, NULL, 0x1C));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_AGCCTRL2, NULL, 0xC7));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_AGCCTRL1, NULL, 0x00));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_AGCCTRL0, NULL, 0xB2));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FSCAL3, NULL, 0xEA));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FSCAL2, NULL, 0x0A));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FSCAL1, NULL, 0x00));
    ESP_ERROR_CHECK(cc2500_write_reg(&dev1, CC2500_REG_FSCAL0, NULL, 0x11));

    cc2500_send_strobe(&dev1, CC2500_STROBE_SRX, NULL);

    while (1) {
        uint8_t value;
        cc2500_read_status_reg(&dev1, CC2500_STATUS_RXBYTES, NULL, &value);
        // First 7 bits
        uint8_t rx_bytes = value & 0x7F;
        ESP_LOGI(TAG, "RX bytes: %d", rx_bytes);
        esp_rom_delay_us(100000);
    }
}
