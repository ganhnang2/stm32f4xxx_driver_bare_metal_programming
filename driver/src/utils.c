#include "utils.h"

// Use basic timer Timer 7 to generate the delay funtion
void delay(uint16_t ms)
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

// Use basic timer Timer 6 to generate the delay microseconds funtion
void delay_us(uint16_t us)
{
	if (us == 0)
		return;
	
	// Enable timer 4 clock
	RCC->APB1ENR |= (1 << 4);
	
	// Disable timer 7
	TIM6->CR1 &= ~(1 << 0);
	
	// 8MHz / 1MHz - 1 = 7
	TIM6->PSC = 7;
	
	// ARR + 1 cycles
	TIM6->ARR = us - 1;
	
	// Clear status register
	TIM6->SR = 0;
	
	// Clear counter
	TIM6->CNT = 0;
	
	// Enable counter
	TIM6->CR1 |= (1 << 0);
	
	// Loop until UIF is set
	while ((TIM6->SR & (1 << 0)) == 0);
}

// Choose external clock as system clock
void enable_external_clock(void)
{
	// Enable external clock
	RCC->CR |= RCC_CR_HSEON;
	
	// Wait until HSE clock is ready 
	while(!(RCC->CR & RCC_CR_HSERDY));
	
	// System clock switch to external clock
	RCC->CFGR |= RCC_CFGR_SW_HSE;
	
	// Wait until system clock is ready
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE);
}

void enter_sleep_mode(void)
{
	// Cortex system control register
	// 0: sleep
	// 1: deep sleep (Depending on bit PDDS in PWR_CR, it will be Standby or Stop mode)
	SCB->SCR &= ~(1 << SCB_SCR_SLEEPDEEP_Pos);			

	// SLEEPONEXIT: Indicates sleep-on-exit when returning from handler
	// mode to thread mode:
	// 0: do not sleep when returning to thread mode. 
	// 1: enter sleep, or deep sleep, on return from an ISR.
	SCB->SCR &= ~(1 << SCB_SCR_SLEEPONEXIT_Pos); 

	__DSB (); 	// Ensure that the Last store takes effect 
	__WFI (); 	// Switch processor into the sleep mode 
}