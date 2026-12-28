#include "stm32f1xx.h"

int main(void) {
    // Wake up port B. Everything on the chip starts switched off.
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    // Make pin B2 an output. Each pin has 4 settings bits; B2's start at bit 8.
    GPIOB->CRL &= ~(0xFu << 8);   // clear the 4 bits
    GPIOB->CRL |=  (0x2u << 8);   // 0010 = output

    // Set pin B2 HIGH, which lights the LED.
    GPIOB->BSRR = (1u << 2);

    while (1) {
        // Stay here forever. The LED stays on.
    }
}