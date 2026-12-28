#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "lcd.h"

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

    if (lcd_init() != ESP_OK) {
        printf("LCD not found. Carrying on without it.\n");
    }

    int count = 0;
        int failures = 0;                  // failed reads in a row
    while (1) {
        uint8_t data[3] = {0};
        esp_err_t result = i2c_master_receive(stm32, data, 3, 100);
        count++;

        if (result == ESP_OK && data[0] == 0xA5) {
            int joystick = (data[1] << 8) | data[2];   // join the two halves
            failures = 0;
            // Decide: light on only when the stick is near the low end.
            uint8_t led = (joystick < 1000) ? 1 : 0;
            esp_err_t sent = i2c_master_transmit(stm32, &led, 1, 100);

            printf("%d: Joystick: %d  LED: %d  (%s)\n",
                   count, joystick, led, esp_err_to_name(sent));

            // Show it on the LCD. %4d keeps the number 4 characters wide,
            // so old digits get covered up.
            char line[24];                          // room for the text + a hidden 0
            snprintf(line, sizeof line, "Joystick: %4d  ", joystick);
            lcd_print(0, 0, line);
            lcd_print(0, 1, led ? "LED: on         " : "LED: off        ");
                } else {
            failures++;

            // Show exactly what went wrong, then restart the I2C bus.
            printf("%d: %s  (failures in a row: %d)\n",
                   count, esp_err_to_name(result), failures);
            i2c_master_bus_reset(bus);
            lcd_print(0, 0, "Sensor problem! ");
            if (failures >= 5) {       // about 1 second with no contact
                lcd_print(0, 1, "LED: off (safe) ");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(200));   // 5 times a second
    }
}