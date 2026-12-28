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
        // Flip bit 2: on becomes off, off becomes on.
        GPIOB->ODR ^= (1u << 2);

        // Count to 200,000 to waste time, so your eyes can see it.
        for (volatile int i = 0; i < 200000; i++) {
        }
    }
}