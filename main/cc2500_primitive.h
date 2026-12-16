#ifndef CC2500_PRIMITIVE_H
#define CC2500_PRIMITIVE_H

#include <driver/gpio.h>
#include <driver/spi_master.h>

#define DEFAULT 0

#define LOGIC_LOW 0
#define LOGIC_HIGH 1

#define CC2500_READ_FLAG 0x80U
#define CC2500_WRITE_FLAG 0x00U
#define CC2500_BURST_FLAG 0x40U

#define CC2500_PART_NUMBER 0x80U


typedef struct {
    spi_host_device_t host;
    gpio_num_t sclk_pin;
    gpio_num_t mosi_pin;
    gpio_num_t miso_pin;
    bool initialised;
    size_t device_count;
} cc2500_bus_t;


typedef struct {
    spi_device_handle_t handle;
    cc2500_bus_t *bus;
    int clock_speed_hz;
    gpio_num_t cs_pin;
    gpio_num_t gdo0_pin;
    gpio_num_t gdo2_pin;
} cc2500_t;

esp_err_t cs_low(const cc2500_t *dev);

esp_err_t cs_high(const cc2500_t *dev);

esp_err_t cc2500_wait_chip_rdyn(cc2500_t *dev, uint32_t timeout_us);

esp_err_t spi_transfer(cc2500_t * dev, spi_transaction_t * transaction);


#endif //CC2500_PRIMITIVE_H
