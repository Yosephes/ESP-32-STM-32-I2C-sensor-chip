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

    int count = 0;
    while (1) {
        uint8_t data[3] = {0};
        esp_err_t result = i2c_master_receive(stm32, data, 3, 100);
        count++;

        if (result == ESP_OK && data[0] == 0xA5) {
            int joystick = (data[1] << 8) | data[2];   // join the two halves
                        // Decide: light on only when the stick is near the low end.
            uint8_t led = (joystick < 1000) ? 1 : 0;
            esp_err_t sent = i2c_master_transmit(stm32, &led, 1, 100);
            printf("%d: Joystick: %d  LED: %d  (%s)\n",
                   count, joystick, led, esp_err_to_name(sent));
        } else {
            // Show exactly what went wrong, then restart the I2C bus.
            printf("%d: %s, bytes %02X %02X %02X\n", count,
                   esp_err_to_name(result), data[0], data[1], data[2]);
            i2c_master_bus_reset(bus);
        }
        vTaskDelay(pdMS_TO_TICKS(200));   // 5 times a second
    }
}