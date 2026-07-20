
#include "stm32f4xx_adc.h"
#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock()
#include <stdio.h>
#include <string.h>

#define SAMPLE_LENGTH 	4

extern void initialise_monitor_handles(void);

ADC_Handle_t adcHandle;
volatile uint16_t ADC_Buffer[2 * SAMPLE_LENGTH]; 
volatile uint16_t* pReady_to_Process = ADC_Buffer;
volatile uint8_t stateMachine = 1;			// 1: DMA mode, 2: Interrupt mode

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
	// 		CC1IF flag is to be set (even if it was already high). 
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
	// PWM frequency (i.e: trigger frequency) = 1MHz / (1 + ARR) = 1MHz / (1 + 999) = 1kHz
	// -> Trigger the ADC conversion 10,000 times per second.
	TIM3->PSC = 7;
	TIM3->ARR = 1000 - 1;
	TIM3->CCR1 = 500;				// Duty cycle: 50%
	
	// Enable output for channel 1 output
	TIM3->CCER |= (1 << TIM_CCER_CC1E_Pos);
	
	// Enable counter
	TIM3->CR1 |= (1 << TIM_CR1_CEN_Pos);
}

void ADC_GPIO_Init()
{
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOAEN_Pos) | (1 << RCC_AHB1ENR_GPIOCEN_Pos);
	
	// GPIO initialization to choose ADC functionality
	// PORTA6 (ADC12_IN6), PORTA7 (ADC12_IN7)
	GPIOA->MODER &= ~((0x03 << GPIO_MODER_MODER6_Pos) | (0x03 << GPIO_MODER_MODER7_Pos));
	GPIOA->MODER |= (0x03 << GPIO_MODER_MODER6_Pos);		// Analog mode
	GPIOA->MODER |= (0x03 << GPIO_MODER_MODER7_Pos);		// Analog mode
	
	// PORTC4 (ADC12_IN14), PORTC5 (ADC12_IN15)
	GPIOC->MODER &= ~((0x03 << GPIO_MODER_MODER4_Pos) | (0x03 << GPIO_MODER_MODER5_Pos));
	GPIOC->MODER |= (0x03 << GPIO_MODER_MODER4_Pos);		// Analog mode
	GPIOC->MODER |= (0x03 << GPIO_MODER_MODER5_Pos);		// Analog mode
	
	// GPIO Push pull
	GPIOA->PUPDR &= ~((0x03 << GPIO_PUPDR_PUPD6_Pos) | (0x03 << GPIO_PUPDR_PUPD7_Pos)); 		// No pull-up, no pull-down 
	GPIOC->PUPDR &= ~((0x03 << GPIO_PUPDR_PUPD4_Pos) | (0x03 << GPIO_PUPDR_PUPD5_Pos)); 		// No pull-up, no pull-down 
}

void ADC_Config()
{
	// Configure the ADC peripheral
	adcHandle.ADCx = ADC1;					// Select ADC1 peripheral
	adcHandle.pBuffer = ADC_Buffer;			
	adcHandle.bufferLen = SAMPLE_LENGTH;	
	adcHandle.scanModeEn = ENABLE;			// Select ADC as scan mode by setting the ADC_CR1_SCAN bit in CR1 register
	adcHandle.continuousModeEn = DISABLE;	// Disable continuous conversion: one conversion per external trigger 
	adcHandle.externalTrigEn = ENABLE;		// Select TIM3_TRGO event (1000) as external trigger for regular channels 
	adcHandle.numberOfChannels = 4;			// The ADC performs conversions on four channels
	
	if (stateMachine == 1)
	{
		adcHandle.DMAEn = ENABLE;				// Enable Direct memory access mode (DMA)
	}
	else
	{
		adcHandle.DMAEn = DISABLE;
	}
	
	// Set up ADC channels
	adcHandle.pConfig[0].channel = 6;
	adcHandle.pConfig[0].rank = 1;
	adcHandle.pConfig[1].channel = 7;
	adcHandle.pConfig[1].rank = 2;
	adcHandle.pConfig[2].channel = 14;
	adcHandle.pConfig[2].rank = 3;
	adcHandle.pConfig[3].channel = 15;
	adcHandle.pConfig[3].rank = 4;
	
	ADC_Init(&adcHandle);
	
	if (adcHandle.DMAEn == ENABLE)
	{
		ADC_DMA_Init(&adcHandle);
	}
}

void DMA2_Stream0_IRQHandler(void)
{
	ADC_DMA_IRQHandling(&adcHandle);
}

void ADC_IRQHandler(void)
{
	ADC_IRQHandling(&adcHandle);
}

int main(void)
{
	initialise_monitor_handles();
	/***************Init********************/	
	uint8_t flag;
	
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the TIM3 peripheral as external trigger to ADC peripheral
	ADC1_Timer3_Init();
	ADC_GPIO_Init();
	
	// Initalize ADC1 peripheral
	ADC_Config();
	
	NVIC_EnableIRQ(DMA2_Stream0_IRQn); 
	NVIC_SetPriority(DMA2_Stream0_IRQn, 0);
	
	NVIC_EnableIRQ(ADC_IRQn);
	NVIC_SetPriority(ADC_IRQn, 1);
	
	if (stateMachine == 1)
	{
		ADC_Transfer_Data_DMA_Start(&adcHandle, (uint16_t*)ADC_Buffer, SAMPLE_LENGTH);
	}
	else if (stateMachine == 2)
	{
		ADC_Transfer_Data_IT_Start(&adcHandle, (uint16_t*)ADC_Buffer, SAMPLE_LENGTH);
	}		
	
	/*****************Loop******************/
	while(1)
	{
		flag = ADC_Get_State(&adcHandle);
		
		// Half Transfer Complete: Ping buffer (ADC_Buffer[0..N-1]) is ready
		if (flag == ADC_STATE_HT_READY)
		{
			pReady_to_Process = ADC_Buffer + 0;
		}
		// Transfer Complete: Pong buffer (ADC_Buffer[N..2N-1]) is ready
		else if (flag == ADC_STATE_TC_READY)
		{
			pReady_to_Process = ADC_Buffer + adcHandle.numberOfChannels;
		}
		
		if (flag == ADC_STATE_HT_READY || flag == ADC_STATE_TC_READY)
		{
			for (uint8_t i = 0; i < 4; i++)
			{
				printf("Value %d: %u\n", i, (uint16_t)pReady_to_Process[i]);
			}
		}
	}
}