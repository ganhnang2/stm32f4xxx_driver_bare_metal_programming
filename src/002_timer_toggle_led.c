/*
	This sketch has programmed to toggle LED after each 1 second. 
	The following produces are followed:
	1. Configure the alternate function for GPIO to choose Timer peripheral
	2. Choose the clock source to drive the timer (Recommend: External clock)
	3. Calculate the clock to drive the timer counter (CLOCK_CNT) by setting the prescaler in PSC register
					fCLOCK_PCS
	fCLOCK_INT = --------------------
					Prescaler + 1
	In that:
	+) fCLOCK_PCS: The clock source we have choosed (Internal Clocks or External Clocks or Internal Trigger Input)
	+) Prescaler: Generate output that spans over a long period
	4. Calculate the value of the ARR register to generate the desired counting Period
										1
	Counting Period = (1 + ARR) * ---------------
									fCLOCK_INT
	In this sketch, we have toggled LED after each 1 second. Therefore, Counting Period = 1Hz and T = 2s.
	5.If you have used the Advanced Timer (TIM1/8), you must enable bit MOE in BDTR register. Others timer won't need to do that
	6. Select the mode for Timer through bit OCxM in CCMRx register
	We choose toggle mode (OCxM = 0b0011)
	7. Select the polarity bit: 0 = active high, 1 = active Low
	Default: 0 = active high
	8. For advanced timers, there are two output pins for OC and OCN. Therefore, when using these advanced timers, we must configure 
	which output pin to use. For other timers, the default output is OC, so no configuration is required.
	Set the correspondint bit in CCER register 
	9. Finally, enable the counter
	
	Author: Nguyen Hai Nam
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"			// Call enable_external_clock() function

void GPIOTimer_Init()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << 0);
	
	// Choose alternate function for GPIO
	// Connect to the OC of Timer1
	GPIOA->MODER &= ~(0x03 << 16);
	GPIOA->MODER |= (0x02 << 16);
	
	// Connect to the OCN of Timer1
	GPIOA->MODER &= ~(0x03 << 14);
	GPIOA->MODER |= (0x02 << 14);
	
	// Select alternate function
	GPIOA->AFR[1] &= ~0x0F;
	GPIOA->AFR[1] |= (1 << 0);			// AF1 for PA8
	
	GPIOA->AFR[0] &= ~(0x0F << 28);
	GPIOA->AFR[0] |= (0x01 << 28);    	// AF1 for PA7
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOA->OTYPER &= ~((1 << 7) | (1 << 8));
	
	// Speed: Fast
	GPIOA->OSPEEDR &= ~((0x03 << 16) | (0x03 << 14));
	GPIOA->OSPEEDR |= (0x02 << 16) | (0x02 << 14);
	
	// No pull-up, pull-down
	GPIOA->PUPDR &= ~((0x03 << 16) | (0x03 << 14));
}

void Timer1_Init()
{
	// Enable Timer1 clock
	RCC->APB2ENR |= (1 << 0);
	
	// Counting direction: up-counting
	TIM1->CR1 &= ~(1 << 4);
	
	// Clock prescaler (16 bits, up to 65,535) 
	// I have set the timer counter to 2kHz. Therefore, prescaler = 3999
	TIM1->PSC = 3999;
	
	// Auto-reload: up-counting (0-->ARR), down-counting (ARR-->e) 
	// Counting period = 1s
	TIM1->ARR = 2000 - 1;
	
	// Can be any value between 0 and 1999. 
	TIM1->CCR1 = 500; 
	
	// Enable bit MOE (Only in Timer1/8)
	TIM1->BDTR |= (1 << 15);
	
	// Select the mode: Toggle mode (011)
	TIM1->CCMR1 &= ~(0x07 << 4);
	TIM1->CCMR1 |= (0x03 << 4);
	
	// Select output polarity: 0 = active high, 1 = active Low
	TIM1->CCER &= ~(1 << 3);			// active high
	
	// Enable output for channel 1 complementary output (Only in Timer1/8)
	TIM1->CCER |= (1 << 2);
	
	// Enable output for channel 1 output
	TIM1->CCER |= (1 << 0);
	
	// Enable Timer1
	TIM1->CR1 |= (1 << 0);
}

int main()
{
	/***************Init********************/
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the GPIO to choose Timer peripheral
	GPIOTimer_Init();
	
	// Configure the TIM1 peripheral
	Timer1_Init();
	
	/*****************Loop******************/
	while(1);
}