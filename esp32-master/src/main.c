#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

void app_main(void) {
    // Which pins the two I2C wires are on.
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = GPIO_NUM_21,
        .scl_io_num = GPIO_NUM_47,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    // Who we want to talk to: the STM32.
    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x42,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t stm32;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &device_config, &stm32));

    while (1) {
        uint8_t id = 0;
        // Ask for 1 byte. &id means "put the answer in id".
        if (i2c_master_receive(stm32, &id, 1, 100) == ESP_OK) {
            printf("STM32 answered! ID = 0x%02X\n", id);
        } else {
            printf("No answer from the STM32\n");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));   // wait 1 second
    }
}