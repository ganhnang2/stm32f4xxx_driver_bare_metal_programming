/*
	This sketch has been implemented to configure the ADC peripheral. I have intialized the single conversion and 
	only used one channel (PA6 - ADC12_IN6) to measure the analog signals.
	Procedure:
	- Initialization:
	1. Configure the TIM3 as master mode to trigger ADC conversion. In this program, i have choosed the PWM mode as input trigger to active
	ADC conversion. Trigger frequency (PWM frequency) is 10kHz (i.e: 10000 ADC conversions per second)
	2. Choose PA6 as analog input to ADC1 peripheral
	3. Select TIM3_TRGO event as external trigger and the rising edge of this trigger (PWM signal from TIM3) to start ADC conversion
	4. Configure all ADCs as independent (clear ADC_CCR_MULTI bits) 
	5. Configure RES bits in ADC1->CR1 to set the resolution as 12 bits. 
	6. Select right alignment in the ADC1->CR2 register by setting ALIGN bit
	7. Specify the channel number 6 as the 1st conversion in regular sequence (ADC1->SQR1) 
	8. Select ADC sample time in ADC1->SMPR1.
	9. Select ADC as discontinuous mode (single conversion) by clearing the ADC_CR2_CONT bits in ADC1->CR2. 
	10. Enable ADC1 converter by setting ADCON bit
	11. Wait until ADC is active (i.e., wait until ADC_CR2_ADON bit in ADC1->CR2 is set by hardware)
	
	- Using the software to trigger one ADC conversion:
	1. Software can start one ADC conversion by setting the ADC_CR2_SWSTART bit in the ADC1->CR2 register
	NOTE: Only write this statement when triggering ADC conversion by software
	2. Software has to wait the completion of ADC conversion by checking whether ADC_SR_EOC in the 
	ADC1->SR register has been set by the hardware.
	3. The conversion result is saved in register ADC1->DR.
	
	Author: Nguyen Hai Nam
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock()
#include <stdio.h>
#include "stm32f4xx_rtc.h"

extern void initialise_monitor_handles(void);

// Configure OCxREF as trigger output (TRGO) to ADC peripheral
void ADC1_Timer3_Init()
{
	// Enable the TIM3 clock
	RCC->APB1ENR |= (1 << RCC_APB1ENR_TIM3EN_Pos);
	
	// Choose the Edge-aligned mode
	TIM3->CR1 &= ~(0x03 << TIM_CR1_CMS_Pos);
	
	// Up-counting mode
	TIM3->CR1 &= ~(1 << TIM_CR1_DIR_Pos);
	
	// Master mode selection
	// 000: UG bit from the EGR register is used as trigger output (TRGO). 
	// 001: Enable - the Counter Enable signal is used as trigger output (TRGO). 
	// 010: Update - The update event is selected as trigger output (TRGO). 
	// 011: Compare Pulse - The trigger output sends a positive pulse when the 
	// CC1IF flag is to be set (even if it was already high). 
	// 100: Compare - OC1REF signal is used as trigger output (TRGO) 
	// 101: Compare - OC2REF signal is used as trigger output (TRGO) 
	// 110: Compare - OC3REF signal is used as trigger output (TRGO) 
	// 111: Compare - OC4REF signal is used as trigger output (TRGO)
	// Select OC1REF signal is used as trigger output (TRGO) 
	TIM3->CR2 &= ~(0x07 << TIM_CR2_MMS_Pos);
	TIM3->CR2 |= (0x04 << TIM_CR2_MMS_Pos);
	
	// OC1M: Output Compare 1 mode
	TIM3->CCMR1 &= ~(0x07 << TIM_CCMR1_OC1M_Pos);
	TIM3->CCMR1 |= (0x06 << TIM_CCMR1_OC1M_Pos);
	
	// Timer driving frequency = 8 MHz / (1 + PSC) = 8 MHz / (1+7) = 1MHz
	// PWM frequency (i.e: trigger frequency) = 1MHz / (1 + ARR) = 1MHz / (1 + 99) = 10kHz
	// -> Trigger the ADC conversion 10,000 times per second.
	TIM3->PSC = 7;
	TIM3->ARR = 100 - 1;
	TIM3->CCR1 = 50;				// Duty cycle: 50%
	
	// Enable output for channel 1 output
	TIM3->CCER |= (1 << TIM_CCER_CC1E_Pos);
	
	// Enable counter
	TIM3->CR1 |= (1 << TIM_CR1_CEN_Pos);
}

void ADC1_Init()
{
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOAEN_Pos);
	
	// GPIO initialization to choose ADC functionality
	// PORTA6 (ADC12_IN6)
	GPIOA->MODER &= ~(0x03 << GPIO_MODER_MODER6_Pos);
	GPIOA->MODER |= (0x03 << GPIO_MODER_MODER6_Pos);		// Analog mode
	
	// GPIO Push pull
	GPIOA->PUPDR &= ~(3U << GPIO_PUPDR_PUPD6_Pos); 		// No pull-up, no pull-down 
	
	// ADC clock enable (ADC1)
	RCC->APB2ENR |= (1 << RCC_APB2ENR_ADC1EN_Pos);

	// Select TIM3_TRGO event (1000) as external trigger for regular channels 
	ADC1->CR2 &= ~(0x0F << ADC_CR2_EXTSEL_Pos);
	ADC1->CR2 |= (0x08 << ADC_CR2_EXTSEL_Pos);
	
	// Select rising edges of hardware triggers
	// 00: Trigger detection disabled
	// 01: Trigger detection on the rising edge
	// 10: Trigger detection on the falling edge
	// 11: Trigger detection on both the rising and falling edges
	ADC1->CR2 &= ~(0x03 << ADC_CR2_EXTEN_Pos);
	ADC1->CR2 |= (1 << ADC_CR2_EXTEN_Pos);
	
	// Choose the frequency of the clock to the ADC
	// 00: PCLK2 divided by 2
	// 01: PCLK2 divided by 4
	// 10: PCLK2 divided by 6
	// 11: PCLK2 divided by 8
	// NOTE: PCLK2 = fAPB2
	ADC->CCR &= ~(0x03 << ADC_CCR_ADCPRE_Pos);
	
	// Configure all ADCs as independent (clear ADC_CCR_MULTI bits) 
	ADC->CCR &= ~(0x0F << ADC_CCR_MULTI_Pos);
	
	// Configure RES bits in ADC1->CR1 to set the resolution as 12 bits. 
	ADC1->CR1 &= ~(0x03 << ADC_CR1_RES_Pos);
	
	// Select right alignment in the ADC1->CR2 register by setting ALIGN bit
	ADC1->CR2 &= ~(1 << ADC_CR2_ALIGN_Pos);
	
	// Specify the channel number 6 as the 1st conversion in regular sequence (ADC1->SQR1) 
	ADC1->SQR1 &= ~(0x0F << ADC_SQR1_L_Pos);	// 1 conversion
	ADC1->SQR1 &= ~(0x1F << ADC_SQR3_SQ1_Pos);	// Clear SQ1 bit
	ADC1->SQR3 |= (6UL << ADC_SQR3_SQ1_Pos);
	
	// Select ADC sample time in ADC1->SMPR2. The sampling time must be long enough for the input voltage source to charge the 
	// embedded capacitor to the input voltage level.
	ADC1->SMPR2 &= ~(0x07 << ADC_SMPR2_SMP6_Pos);			// Clear SMP6 bits
	ADC1->SMPR2 |= (0x03 << ADC_SMPR2_SMP6_Pos);			// 011: 56 cycles
	
	// Disable continuous conversion: one conversion per external trigger  
	ADC1->CR2 &= ~(1 << ADC_CR2_CONT_Pos);
	
	// A/D Converter ON
	ADC1->CR2 |= (1 << ADC_CR2_ADON_Pos);
	
	// Wait until ADC is active
	while ((ADC1->CR2 & (1 << ADC_CR2_ADON_Pos)) == 0);
}

uint16_t ADC_Receive_Data()
{
	uint16_t value;
	
	// Start conversion of regular channels
	// ADC1->CR2 |= (1 << ADC_CR2_SWSTART_Pos);
	
	// Wait the completion of ADC conversion by checking whether ADC_SR_EOC 
	// in the ADC1->SR register has been set by the hardware.
	while ((ADC1->SR & (1 << ADC_SR_EOC_Pos)) == 0);
	
	// Read the data
	value = ADC1->DR;
	
	return value;
}

int main(void)
{
	initialise_monitor_handles();
	/***************Init********************/	
	uint16_t value;
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the TIM3 peripheral as external trigger to ADC peripheral
	ADC1_Timer3_Init();
	
	// Initalize ADC1 peripheral
	ADC1_Init();
	
	/*****************Loop******************/
	while(1)
	{
		value = ADC_Receive_Data();
		printf("Value: %d\n", value);
		delay(10);
	}
}