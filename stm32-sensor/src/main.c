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

#define MY_ADDRESS 0x42
#define MY_ID      0xA5

static void i2c_init(void) {
    // B6 and B7: hand them to the I2C hardware (0xE = open-drain).
    GPIOB->CRL &= ~(0xFFu << 24);
    GPIOB->CRL |=  (0xEEu << 24);

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;          // wake up I2C
    I2C1->CR1 = I2C_CR1_SWRST;                   // reset it
    I2C1->CR1 = 0;
    I2C1->CR2 = 8 | I2C_CR2_ITEVTEN | I2C_CR2_ITBUFEN | I2C_CR2_ITERREN;
    I2C1->OAR1 = (1u << 14) | (MY_ADDRESS << 1); // our address
    I2C1->CR1 = I2C_CR1_PE;                      // switch on
    I2C1->CR1 |= I2C_CR1_ACK;                    // answer when called

    NVIC_EnableIRQ(I2C1_EV_IRQn);                // allow the interrupts
    NVIC_EnableIRQ(I2C1_ER_IRQn);
}

static volatile uint16_t joystick = 0;   // latest reading, set by main
static volatile uint8_t message[3];      // what we'll send
static volatile uint8_t next = 0;        // which byte is next
static volatile uint8_t led = 0;         // the ESP32's order: 1 = on, 0 = off
static volatile uint32_t ms = 0;          // milliseconds since we started
static volatile uint32_t last_order = 0;  // when the last order came in

// The chip runs this by itself, 1000 times a second.
void SysTick_Handler(void) {
    ms++;
}

void I2C1_EV_IRQHandler(void) {
    uint32_t sr1 = I2C1->SR1;                // what happened?

    if (sr1 & I2C_SR1_ADDR) {                // we were called
        uint16_t x = joystick;
        message[0] = MY_ID;
        message[1] = (uint8_t)(x >> 8);      // top half
        message[2] = (uint8_t)(x & 0xFF);    // bottom half
        next = 0;                            // start from the first byte
        (void)I2C1->SR2;                     // tell the hardware to go ahead
        return;
    }
    if (sr1 & I2C_SR1_RXNE)  { led = (uint8_t)I2C1->DR; last_order = ms; }
    if (sr1 & I2C_SR1_TXE)   { I2C1->DR = (next < 3) ? message[next++] : 0; }
    if (sr1 & I2C_SR1_STOPF) { I2C1->CR1 |= I2C_CR1_PE; }
}

// Runs when the ESP32 says "that's enough". It's normal, so just clear it.
void I2C1_ER_IRQHandler(void) {
    I2C1->SR1 &= ~(I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR);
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
    i2c_init();
    SysTick_Config(8000000 / 1000);
        while (1) {
        joystick = adc_read();         // measure and share
        // Light on only if we were told to, and the order is still fresh.
        uint32_t last = last_order;
        if (led == 1 && ms - last < 1000) {
            GPIOB->BSRR = (1u << 2);
        } else {
            GPIOB->BRR = (1u << 2);
        }
    }
}