/*
	Measure tthe period of the input waveform by using input capture of Timerx peripheral
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"		// Call enable_external_clock() function
#include <stdio.h>

extern void initialise_monitor_handles(void);

volatile uint32_t overflow = 0;
volatile uint32_t last_rising_capture = 0;
volatile uint32_t new_rising_capture = 0;
volatile uint32_t period = 0;

void GPIOTimer_Init()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << 1);
	
	// Choose alternate function for GPIO (PB6)
	GPIOB->MODER &= ~(0x03 << 12);
	GPIOB->MODER |= (0x02 << 12);
	
	// Select alternate function
	GPIOB->AFR[0] &= ~(0x0F << 24);
	GPIOB->AFR[0] |= (0x02 << 24);    	// AF2 for PB6
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOB->OTYPER &= ~(1 << 6);
	
	// Speed: Fast
	GPIOB->OSPEEDR &= ~(0x03 << 12);
	GPIOB->OSPEEDR |= (0x02 << 12);
	
	// No pull-up, pull-down
	GPIOB->PUPDR &= ~(0x03 << 12);
}

void Timer4_Init()
{
	// Enable Timer 4 clock
	RCC->APB1ENR |= (1 << RCC_APB1ENR_TIM4EN_Pos);
	
	// Clock prescaler (16 bits, up to 65,535) 
	// I have set the timer counter to 100kHz. Therefore, prescaler = 79
	TIM4->PSC = 79;		// 1 count = 10us
	
	// Auto-reload: up-counting (0-->ARR), down-counting (ARR-->e) 
	TIM4->ARR = 0xFFFF;
	
	// Select the active input
	// Configure the channel 1 to map to TI1
	// 01: CC1 is mapped on timer input 1 -> Choose TI1F1 as the capture signal to the capture module
	TIM4->CCMR1 &= ~(0x03 << 0);
	TIM4->CCMR1 |= (0x01 << 0);
	
	// Configure the channel 2 to cross-map to TI1
	// 10: CC2 is mapped on timer input 1
	TIM4->CCMR1 &= ~(0x03 << 8);
	TIM4->CCMR1 |= (0x02 << 8);
	
	// Set the input filter
	// No filtering
	TIM4->CCMR1 &= ~(0x0F << 4);
	
	// Set the active transition as both rising and falling edges 
	// CC1NP:CC1P bits = 00 -> rising edges -> channel 1 to measure the period
	TIM4->CCER &= ~((1 << 1) | (1 << 3));
	
	// Set the input prescaler
	// 00: no prescaler, capture is done each time an edge is detected on the capture input
	TIM4->CCMR1 &= ~(0x03 << 2);
	
	// Enable the input capture for channel 1
	TIM4->CCER |= (1 << 0);
	
	// Enable update and capture/compare 1 interrupt
	TIM4->DIER |= (1 << 1) | (1 << 0);
	
	// Enable counter
	TIM4->CR1 |= (1 << 0);
	
	// Set priority of timer 4 interrupt to 0 (highest urgency)
	NVIC_SetPriority(TIM4_IRQn, 0);
	
	// Enable Timer 4 intterupt in the intterupt controller (NVIC)
	NVIC_EnableIRQ(TIM4_IRQn);
}

void TIM4_IRQHandler()
{	
	// Overflow occurs
	if (TIM4->SR & (1 << 0))
	{
		overflow++;		// Increment overflow
		TIM4->SR &= ~(1 << 0);  // Clear UIF flag to prevent re-entering 
	}

	// Check interrupt flag CC1IF is set (rising edge)
	if (TIM4->SR & (1 << 1))
	{
		// Read the CCRx register will automatically clear the flag CCIF
		new_rising_capture = TIM4->CCR1;		
		
		// 1 tick takes 10us -> period (us) = number_of_ticks * time/1 ticks
		period = 10 * (new_rising_capture + (1 + TIM4->ARR) * overflow - last_rising_capture);
		last_rising_capture = new_rising_capture;
		overflow = 0;			// Reset the overflow
	}
}

int main()
{	
	/***************Init********************/	
	initialise_monitor_handles();
	
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the GPIO to choose Timer peripheral
	GPIOTimer_Init();
	
	// Configure the TIM4 peripheral
	Timer4_Init();
	
	/*****************Loop******************/
	while(1)
	{
		// Display the period on terminal
		printf("Period: %lu (us) \n", (uint32_t)period);
		
		delay(1000);
	}
}

