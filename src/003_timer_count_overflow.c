/*
	Count the number of overflows and print it on the screen
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"		// Call enable_external_clock() function
#include <stdio.h>

extern void initialise_monitor_handles(void);

volatile uint32_t overflow = 0;

// Use basic timer Timer 7 to generate the delay funtion
void timer_delay(uint16_t ms)
{
	if (ms == 0)
		return;
	
	// Enable timer 7 clock
	RCC->APB1ENR |= (1 << 5);
	
	// Disable timer 7
	TIM7->CR1 &= ~(1 << 0);
	
	// Clear status register
	TIM7->SR = 0;
	
	// Clear counter
	TIM7->CNT = 0;
	
	// 8MHz / 1kHz - 1 = 7999
	TIM7->PSC = 7999;
	
	// ARR + 1 cycles
	TIM7->ARR = ms - 1;
	
	// Enable counter
	TIM7->CR1 |= (1 << 0);
	
	// Loop until UIF is set
	while ((TIM7->SR & (1 << 0)) == 0);
}

void GPIOLed_Init()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << 0);
	
	// Choose alternate function for GPIO
	// Connect to the OC of Timer1
	GPIOA->MODER &= ~(0x03 << 16);
	GPIOA->MODER |= (0x01 << 16);
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOA->OTYPER &= ~(1 << 8);
	
	// Speed: Fast
	GPIOA->OSPEEDR &= ~(0x03 << 16);
	GPIOA->OSPEEDR |= (0x02 << 16);
	
	// No pull-up, pull-down
	GPIOA->PUPDR &= ~(0x03 << 16);
}

int main()
{
	/***************Init********************/
	initialise_monitor_handles();
	
	enable_external_clock();
	
	GPIOLed_Init();
	
	// Enable Timer 4 clock
	RCC->APB1ENR |= (1 << 2);
	
	// Counting direction: up-counting
	TIM4->CR1 &= ~(1 << 4);
	
	// Enable update intterupt
	TIM4->DIER |= (1 << 0);
	
	// 8MHz / 2kHz - 1 = 3999
	TIM4->PSC = 3999;
	
	// Overflow occurs after each 500ms
	// 500ms / (1 / 2kHz) = 1000
	TIM4->ARR = 1000 - 1;
	
	// Enable TIM4 intterupt in NVIC
	NVIC_EnableIRQ(TIM4_IRQn);
	
	// Enable the counter
	TIM4->CR1 |= (1 << 0);
	
	while (1)
	{	
		// Print overflow
		// printf("The number of overflows: %lu\n", (uint32_t)overflow);
		timer_delay(1000);
		
		// Toggle the LED
		GPIOA->ODR ^= (1 << 8);
	}
}

void TIM4_IRQHandler(void)
{
	// Check whether an overflow event has taken place
	if ((TIM4->SR & (1 << 0)) != 0)
	{
		overflow++;
		
		// Clear flag UIF to prevent reentrance 
		TIM4->SR &= ~(1 << 0); 
	}
}

