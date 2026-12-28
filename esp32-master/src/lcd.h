#pragma once
#include "esp_err.h"

// Start the LCD. Returns ESP_OK if it was found.
esp_err_t lcd_init(void);

// Write text starting at column 0-15, row 0-1.
void lcd_print(int column, int row, const char *text);