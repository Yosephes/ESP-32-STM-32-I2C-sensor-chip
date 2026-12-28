#include "stm32f1xx.h"

int main(void) {
    // Wake up port A (button) and port B (LED).
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    // PB2: output, for the LED.
    GPIOB->CRL &= ~(0xFu << 8);
    GPIOB->CRL |=  (0x2u << 8);

    // PA0: input with a pull resistor, for the button.
    GPIOA->CRL &= ~(0xFu << 0);
    GPIOA->CRL |=  (0x8u << 0);
    GPIOA->ODR &= ~(1u << 0);     // pull it DOWN, so not pressed = 0

    while (1) {
        // Look at bit 0 only. Pressed = 1.
        if (GPIOA->IDR & (1u << 0)) {
            GPIOB->BSRR = (1u << 2);   // LED on
        } else {
            GPIOB->BRR = (1u << 2);    // LED off
        }
    }
}