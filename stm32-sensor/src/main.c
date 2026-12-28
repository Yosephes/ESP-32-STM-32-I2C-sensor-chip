#include "stm32f1xx.h"


// Set up the ADC to measure pin A1.
static void adc_init(void) {
    GPIOA->CRL &= ~(0xFu << 4);          // A1: 0000 = analog input
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;  // wake up the ADC
    ADC1->SMPR2 = (0x7u << 3);           // take its time, for a steadier reading
    ADC1->SQR3 = 1;                      // measure channel 1, which is A1
    ADC1->CR2 = ADC_CR2_ADON;            // switch on
    for (volatile int i = 0; i < 1000; i++) {}
    ADC1->CR2 |= ADC_CR2_CAL;            // let it calibrate itself
    while (ADC1->CR2 & ADC_CR2_CAL) {}   // wait until it's done
}

// Take one reading, from 0 to 4095.
static uint16_t adc_read(void) {
    ADC1->CR2 |= ADC_CR2_ADON;           // start measuring
    while (!(ADC1->SR & ADC_SR_EOC)) {}  // wait for "finished"
    return (uint16_t)ADC1->DR;           // hand back the result
}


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

    adc_init();

    while (1) {
        // Look at bit 0 only. Pressed = 1.
        if (GPIOA->IDR & (1u << 0)) {
            GPIOB->BSRR = (1u << 2);   // LED on
        } else {
            GPIOB->BRR = (1u << 2);    // LED off
        }
    }
}