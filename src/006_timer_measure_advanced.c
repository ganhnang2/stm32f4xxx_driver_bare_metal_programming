/*
	Measure the pulse width, the period, and the duty cycle of the input waveform by using
	input capture of Timerx peripheral
	
	This program is implemented through the following steps:
	1. Configure the alternate function for GPIO to choose Timer peripheral
	2. Choose the clock source to drive the timer (Recommend: External clock)
	and generate the clock to drive time by setting ARR and PSC register
					fCLOCK_PCS
	fCLOCK_INT = --------------------
					Prescaler + 1
	3. Configure the frequency of timer counter and load the value to ARR register. 
	In this program, i have created a tick for each 10 microseconds (i.e: frequency = 100kHz)
	and ARR = 2^(16) - 1
	4. Select the active inputs. 
	At the same time, both channel 1 and channel 2 are connected to the input source TI1
	5. Configure the capture event on channel 1 and channel 2
	I have selected two channels to capture two events: 
	+) Channel 1: Rising edge -> Measure the period
	+) Channel 2: Falling edge -> Measure the pulse width
	Whenever the edges configured for each channelx occur, the TIM4 hardware will automatically store them into CCMRx.
	6. Set the input prescaler
	Default: 00 -> no prescaler, capture is done each time an edge is detected on the capture input
	7. Select the input trigger source
	Choose Filtered Timer Input 1 as the trigger input to be used to synchronize the counter
	-> In this sketch, the trigger input is the rising edge of channel 1
	8. Select slave mode with reset
	Choose Reset mode - Any rising edge triggers which is created by input trigger source will reset the counter to zero
	-> In this sketch, the rising edge of channel 1 will reset the counter to 0
	9. Enable the input capture for channel 1, 2
	10. Only enable capture/compare 1 interrupt
	Explain: Whenever the rising edge of channel 1 is detected, it will create the interrupt. At that time, 
	CCR1 stores the counted pulses of period and CCR2 stores the counted pulses of pulse width
	11. Enable counter
	
	Author: Nguyen Hai Nam
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"		// Call enable_external_clock() function
#include <stdio.h>

volatile uint32_t overflow = 0;

extern void initialise_monitor_handles(void);

volatile uint32_t period = 0;
volatile uint32_t pulse_width = 0;
volatile uint32_t duty_cycle = 0;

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
	RCC->APB1ENR |= (1 << 2);
	
	// Clock prescaler (16 bits, up to 65,535) 
	// I have set the timer counter to 100kHz. Therefore, prescaler = 79
	TIM4->PSC = 79;		// 1 count = 10us
	
	// Auto-reload: up-counting (0-->ARR), down-counting (ARR-->e) 
	TIM4->ARR = 0xFFFF;
	
	// Select the active input
	// Configure the channel 1 to map to TI1
	// 01: CC1 is mapped on timer input 1 -> Choose TI1F1 as the capture signal to the capture module
	TIM4->CCMR1 &= ~(0x03 << TIM_CCMR1_CC1S_Pos);
	TIM4->CCMR1 |= (0x01 << TIM_CCMR1_CC1S_Pos);
	
	// Configure the channel 2 to cross-map to TI1
	// 10: CC2 is mapped on timer input 1
	TIM4->CCMR1 &= ~(0x03 << TIM_CCMR1_CC2S_Pos);
	TIM4->CCMR1 |= (0x02 << TIM_CCMR1_CC2S_Pos);
	
	// Set the input filter
	// No filtering
	TIM4->CCMR1 &= ~(0x0F << TIM_CCMR1_IC1F_Pos);
	
	// Set the active transition as both rising and falling edges 
	// CC1NP:CC1P bits = 00 -> rising edges -> channel 1 to measure the period
	TIM4->CCER &= ~((1 << TIM_CCER_CC1NP_Pos) | (1 << TIM_CCER_CC1P_Pos));
	
	// CCP2NP:CC2P bits= 01 -> falling edge -> channel 2 to measure the pulse width
	TIM4->CCER &= ~((1 << TIM_CCER_CC2P_Pos) | (1 << TIM_CCER_CC2NP_Pos));
	TIM4->CCER |= (1 << TIM_CCER_CC2P_Pos);
	
	// Set the input prescaler
	// 00: no prescaler, capture is done each time an edge is detected on the capture input
	TIM4->CCMR1 &= ~(0x03 << TIM_CCMR1_IC1PSC_Pos);
	TIM4->CCMR1 &= ~(0x03 << TIM_CCMR1_IC2PSC_Pos);
	
	// Select the input trigger source
	TIM4->SMCR &= ~(0x07 << TIM_SMCR_TS_Pos);		// Clear the trigger selection bits
	TIM4->SMCR |= (0x05 << TIM_SMCR_TS_Pos); 		// 101: Filtered Timer Input 1 (TI1FP1) 
	
	// Select slave mode with reset
	TIM4->SMCR &= ~(0x07 << TIM_SMCR_SMS_Pos);		// Clear slave mode bits
	TIM4->SMCR |= (0x04 << TIM_SMCR_SMS_Pos);		// 100 Slave mode with reset
	
	// Enable the input capture for channel 1, 2
	TIM4->CCER |= (1 << TIM_CCER_CC1E_Pos);
	TIM4->CCER |= (1 << TIM_CCER_CC2E_Pos);
	
	// Enable update and capture/compare 1 interrupt
	TIM4->DIER |= (1 << TIM_DIER_CC1IE_Pos) | (1 << TIM_DIER_UIE_Pos);
	
	// Set URS bit: Only allow the UIF interrupt when the Counter actually overflows naturallys
	TIM4->CR1 |= (1 << TIM_CR1_URS_Pos);
	
	// Enable counter
	TIM4->CR1 |= (1 << TIM_CR1_CEN_Pos);
	
	// Set priority of timer 4 interrupt to 0 (highest urgency)
	NVIC_SetPriority(TIM4_IRQn, 0);
	
	// Enable Timer 4 intterupt in the intterupt controller (NVIC)
	NVIC_EnableIRQ(TIM4_IRQn);
}

void TIM4_IRQHandler()
{	
	if (TIM4->SR & (1 << TIM_SR_UIF_Pos))      // Overflow occurs
    {
        TIM4->SR &= ~(1 << TIM_SR_UIF_Pos);    // Clear flag
        overflow++;
    }

	// Check interrupt flag CC1IF is set (rising edge)
	if (TIM4->SR & (1 << TIM_SR_CC1IF_Pos))
	{
		// Read the CCRx register will automatically clear the flag CCIF
		// NOTE: CCR1 + 1, CCR2 + 1: Store the counted pulses and 1 pulse takes 10us. 
		// Therefore, we have to multiply both of these registers by 10 to calculate the measured time (us)
		period = 10 * (1 + TIM4->CCR1 + 65536 * (uint32_t)overflow);		
		pulse_width = 10 * (1 + TIM4->CCR2);
		overflow = 0;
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
		printf("Pulse width: %lu (us) \n", (uint32_t)pulse_width);
		if (period > 0)
		{
			duty_cycle = 100 * (uint32_t)pulse_width / (uint32_t)period;
			printf("Duty cycle: %lu %% \n", (uint32_t)duty_cycle);
		}
		printf("------------------------\n");
		delay(1000);
	}
}