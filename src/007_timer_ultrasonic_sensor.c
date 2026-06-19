/*
	In this program, we have implemented the ultrasonic sensor library. This will make us
	measure the distance from 2 cm to 400 cm.
	
	Implementation:
	1. Use the Timer 4 and GPIOB8
	- GPIOB8 - Trigger Pin	: Generate a high pulse signal (~3.2V) with a width of 10 µs to the trig pin
	- Timer 1 - Echo Pin	: The Echo pin stays HIGH for a duration proportional to the round-trip travel time of the ultrasonic wave.
	The pulse width is linearly proportional to the distance to the nearest detected object.
	proportional to the distance of the nearest objects
					Pulse Width (us)
	Distance = ---------------------------	cm
							58
	2. The following shows the calculation of the period and pulse width of sensor trigger signal.
	- The clock to drive time by setting PSC register
	Assume TIM4 input clock = 8 MHz and I have choosed a tick which takes 1us. Therefore, fCLOCK_INT = 1MHz
					fCLOCK_PCS									8MHz
	fCLOCK_INT = -------------------- = 1MHz -> Prescaler = ----------- - 1 = 7
					Prescaler + 1								1MHz
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"			// Call enable_external_clock() function
#include <stdio.h>

volatile uint32_t overflow = 0;

extern void initialise_monitor_handles(void);

volatile uint32_t pulse_width = 0;
volatile uint32_t period = 0;
volatile uint8_t echo_captured = 0;  

void GPIOTimer_Init()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << 1);
	
	// Choose alternate function for GPIO
	// PB6 - TIM4 channel 1 - > Input capture
	GPIOB->MODER &= ~(0x03 << 12);
	GPIOB->MODER |= (0x02 << 12);
	
	// Select alternate function
	GPIOB->AFR[0] &= ~(0x0F << 24);
	GPIOB->AFR[0] |= (0x02 << 24);    	// AF2 for PB6
	
	// Configure PB8 as output to generate the 10us pulse width
	GPIOB->MODER &= ~(0x03 << 16);
	GPIOB->MODER |= (0x01 << 16);
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOB->OTYPER &= ~((1 << 6) | (1 << 8));
	
	// Speed: Fast
	GPIOB->OSPEEDR &= ~((0x03 << 12) | (0x03 << 16));
	GPIOB->OSPEEDR |= (0x02 << 12) | (0x02 << 16);
	
	// No pull-up, pull-down
	GPIOB->PUPDR &= ~((0x03 << 12) | (0x03 << 16));
}

void Timer4_Init()
{
	/**********************Configure Timer 4*************************/
	// Enable Timer 4 clock
	RCC->APB1ENR |= (1 << 2);
	
	// Clock prescaler (16 bits, up to 65,535) 
	// I have set the timer counter to 1MHz. Therefore, prescaler = 7
	TIM4->PSC = 7;			// 1 count = 1us
	
	// Auto-reload: up-counting (0-->ARR), down-counting (ARR-->e) 
	// PWM period = 65536us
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
	
	/***************TIMER4 CHANNEL 1 - Input Capture**********************/
	
	// Set the input filter
	// No filtering
	TIM4->CCMR1 &= ~(0x0F << TIM_CCMR1_IC1F_Pos);
	
	// Set the active transition as both rising and falling edges 
	// CC1NP:CC1P bits = 00 -> rising edges -> channel 1 to reset the counter when detecting the rising edge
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
	
	// Enable update and capture/compare 2 interrupt
	TIM4->DIER |= (1 << TIM_DIER_CC2IE_Pos) | (1 << TIM_DIER_UIE_Pos);
	
	// Set URS bit: Only allow the UIF interrupt when the Counter actually overflows naturally
	TIM4->CR1 |= (1 << TIM_CR1_URS_Pos);
	
	// Enable counter
	TIM4->CR1 |= (1 << TIM_CR1_CEN_Pos);
	
	/*********************Configure interrupt*********************/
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

	// Check interrupt flag CC2IF is set (falling edge)
	if (TIM4->SR & (1 << TIM_SR_CC2IF_Pos))
	{
		// Read the CCRx register will automatically clear the flag CCIF
		// NOTE: CCR2 + 1: Store the counted pulses and 1 pulse takes 1us. 
		// Therefore, we have to multiply both of these registers by 1 to calculate the measured time (us)
		pulse_width = 1 * (1 + TIM4->CCR2 + overflow * 65536);
		overflow = 0;
		echo_captured = 1;
	}
}

uint32_t HCSR04_Measure_Distance()
{
	echo_captured = 0;
	uint32_t distance;
	
	// Generate the 10us pulse width
	GPIOB->ODR &= ~(1 << GPIO_ODR_OD8_Pos);
	delay_us(2);
	
	GPIOB->ODR |= (1 << GPIO_ODR_OD8_Pos);
	delay_us(10);
	GPIOB->ODR &= ~(1 << GPIO_ODR_OD8_Pos);
	
	uint32_t timeout = 30000;
	while(!echo_captured && timeout > 0)
	{
		delay_us(1);
		timeout--;
	}
	
	if (timeout == 0)
		return 0;
	
	// Calculate the measured distance
	distance = (uint32_t)pulse_width / 58; 
	
	return distance;
}

int main()
{	
	uint32_t distance = 0;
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
		// Display the measured distance on terminal
		distance = HCSR04_Measure_Distance();
		printf("Pulse width: %lu us\n", (uint32_t)pulse_width);
		printf("Distance: %lu cm\n", (uint32_t)distance);
		printf("------------------------\n");
		delay(1000);
	}
}