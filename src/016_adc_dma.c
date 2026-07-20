/*
	In this section, DMA controller has been implemented to automatically saves the results in the memory buffer ADC_Results.
	I have tied Scan mode, Interrupt and DMA controller together to optimize the performance of CPU. I also uses a technique
	called ping-pong buffer (i.e: doubler buffering) - which is a software technique that uses two 
	buffers to overlap data transfer and data processing.
	
	Description: 
	1. While the OMA controller is filling the ping buffer with ADC data, the processor is processing the data stored in the pong buffer. 
	Once the ping buffer is full, the processor starts to process the pong buffer while new data is being filled into the pong buffer. 
	Therefore, data transfer and data processing are performed in parallel.
	2. When OMA completes its data transfer, an interrupt request can be generated, and the DMA interrupt handler swaps the OMA source memory 
	address between these buffers
	
	Procedure:
	- Initialization:
	+) ADC1 peripheral
	1. Configure the trigger source to ADC conversion (Internal trigger such as TIMER or external such as EXTIx)
	2. Choose multiple analog inputs to ADC1/ADC2/ADC3 peripheral. Setting the L[3:0] bits in ADC_SQR1 register to
	define the total number of conversions in the regular channel conversion sequence.
	3. Configure all ADCs as independent (clear ADC_CCR_MULTI bits) 
	4. Configure all ADCs as independent (clear ADC_CCR_MULTI bits) 
	5. Configure RES bits in ADC1->CR1 to set the resolution as 12 bits. 
	6. Select right alignment in the ADC1->CR2 register by setting ALIGN bit
	7. Specify the channel number for each conversion in regular sequence by filling the SQx bits in ADC_SQRx register.
	8. Select ADC sample time in ADC1->SMPR1.
	9. Select ADC as scan mode (single conversion) by setting the ADC_CR1_SCAN bit in ADC1->CR1.	
	10. Enable Direct memory access mode (DMA)
	11. Set EOCS bit in ADC_CR2 register to indicate that only enable EOC bit at the end of each regular conversion.
	12. Enable OVR bit to detect data lost
	13. Enable ADC1 converter by setting ADCON bit
	14. Wait until ADC is active (i.e., wait until ADC_CR2_ADON bit in ADC1->CR2 is set by hardware)
	+) DMA peripheral
	1. Choose the peripheral to memory mode
	2. Configure peripheral size = 16-bit, memory size = 16-bit
	3. Don't allow the peripheral address to automatically increment. In contrast to peripheral, enable memory address to increment
	4. Configure the Circular mode by setting CIRC bit in the DMA_CCR register.
	5. Choose the number of data to transfer
	6. Write the peripheral and memory address sequentially to DMA1_Streamx_CPAR and DMA1_Streamx_CMAR register.
	7. Map DMA stream 1 to ADC1
	8. Enable DMA peripheral
	
	Author: Nguyen Hai Nam
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock()
#include <stdio.h>
#include <string.h>
#include "stm32f4xx_usart.h"

#define SAMPLE_LENGTH 	4

extern void initialise_monitor_handles(void);

volatile uint16_t ADC_Buffer[2 * SAMPLE_LENGTH]; 
volatile uint16_t* pReady_to_Process = (ADC_Buffer + 4); 
volatile uint8_t ADC_DMA_Done = 0; 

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

// 
void ADC1_DMA_Init()
{
	/*******************************DMA Peripheral****************************/
	// Enable DMA2 clock
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA2EN_Pos);
	
	// Disable DMA channel
	// NOTE: Only configure the DMA peripheral when DMA is disabled
	DMA2_Stream0->CR &= ~(1 << DMA_SxCR_EN_Pos);
	while (DMA2_Stream0->CR & (1 << DMA_SxCR_EN_Pos));
	
	// Peripheral data size 01 = 16 bits
	DMA2_Stream0->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
	DMA2_Stream0->CR |= (1 << DMA_SxCR_PSIZE_Pos);
	
	// Memory data size: 01 = 16 bits
	DMA2_Stream0->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
	DMA2_Stream0->CR |= (1 << DMA_SxCR_MSIZE_Pos);
	
	// Disable peripheral increment mode
	DMA2_Stream0->CR &= ~(1 << DMA_SxCR_PINC_Pos);
	
	// Enable memory increment mode
	DMA2_Stream0->CR |= (1 << DMA_SxCR_MINC_Pos);
	
	// Circular mode (0 = disabled, 1 = enabled) 
	DMA2_Stream0->CR |= (1 << DMA_SxCR_CIRC_Pos);
	
	// Data transfer direction (0: Read from peripheral, 1: Read from memory)
	DMA2_Stream0->NDTR = 8;		// 4 conversions
	
	// Peripheral address register
	DMA2_Stream0->PAR = (uint32_t) &(ADC1->DR);
	
	// Memory address register
	DMA2_Stream0->M0AR = (uint32_t) ADC_Buffer; 
	
	// Interrupt enable 	
	DMA2_Stream0->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
	
	// DMA Stream Selection 
	// Map DMA stream 0 to ADC1
	DMA2_Stream0->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
	
	// Enable DMA peripheral
	DMA2_Stream0->CR |= (1 << DMA_SxCR_EN_Pos);
}

void ADC1_Init()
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
	
	// Specify the channel numbers as the cardinal conversion in regular sequence (ADC1->SQR1) 
	ADC1->SQR1 &= ~(0x0F << ADC_SQR1_L_Pos);	// Clear L bits
	ADC1->SQR1 |= (0x03 << ADC_SQR1_L_Pos);		// 4 conversion = L + 1
	
	// Clear SQ1, SQ2, SQ3, SQ4 bit
	ADC1->SQR3 &= ~((0x1F << ADC_SQR3_SQ1_Pos) | (0x1F << ADC_SQR3_SQ2_Pos) | (0x1F << ADC_SQR3_SQ3_Pos) | (0x1F << ADC_SQR3_SQ4_Pos));		
	
	// 1st conversion: ADC12_IN6 (PA6)
	// 2nd conversion: ADC12_IN7 (PA7)
	// 3th conversion: ADC12_IN14 (PC4)
	// 4th conversion: ADC12_IN15 (PC5)
	ADC1->SQR3 |= (6UL << ADC_SQR3_SQ1_Pos) | (7UL << ADC_SQR3_SQ2_Pos) | (14UL << ADC_SQR3_SQ3_Pos) | (15UL << ADC_SQR3_SQ4_Pos);
	
	// Select ADC sample time in ADC1->SMPR2. The sampling time must be long enough for the input voltage source to charge the 
	// embedded capacitor to the input voltage level.
	// ADC12_IN6, ADC12_IN7
	ADC1->SMPR2 &= ~((0x07 << ADC_SMPR2_SMP6_Pos) | (0x07 << ADC_SMPR2_SMP7_Pos));			// Clear SMP6, SMP7 bits
	ADC1->SMPR2 |= (0x04 << ADC_SMPR2_SMP6_Pos) | (0x04 << ADC_SMPR2_SMP7_Pos);				// 100: 84 cycles
	
	// ADC12_IN14, ADC12_IN15
	ADC1->SMPR1 &= ~((0x07 << ADC_SMPR1_SMP14_Pos) | (0x07 << ADC_SMPR1_SMP15_Pos));		// Clear SMP14, SMP15 bits
	ADC1->SMPR1 |= (0x04 << ADC_SMPR1_SMP14_Pos) | (0x04 << ADC_SMPR1_SMP15_Pos);			// 100: 84 cycles
	
	// Select ADC as scan mode (single conversion) by setting the ADC_CR1_SCAN bit in ADC1->CR1.	
	ADC1->CR1 |= (1 << ADC_CR1_SCAN_Pos);
	
	// Set EOCS bit in ADC_CR2 register to indicate that only enable EOC bit at the end of each regular conversion.
	ADC1->CR2 |= (1 << ADC_CR2_EOCS_Pos);
	
	// Disable continuous conversion: one conversion per external trigger  
	ADC1->CR2 &= ~(1 << ADC_CR2_CONT_Pos);
	
	// Enable Direct memory access mode (DMA)
	ADC1->CR2 |= (1 << ADC_CR2_DMA_Pos);
	
	// Enable OVR bit to detect data lost
	ADC1->CR1 |= (1 << ADC_CR1_OVRIE_Pos);
	
	// DMA requests are issued as long as data are converted and DMA = 1
	// (i.e: If DDS bit is set after last transfer data, ADC peripheral will automatically generate DMA
	// request again. Otherwises, ADC peripheral will stop requesting to DMA.)
	ADC1->CR2 |= (1 << ADC_CR2_DDS_Pos);
	
	// A/D Converter ON
	ADC1->CR2 |= (1 << ADC_CR2_ADON_Pos);
	
	// Wait until ADC is active
	while ((ADC1->CR2 & (1 << ADC_CR2_ADON_Pos)) == 0);
}

uint8_t ADC1_Receive_Data_DMA()
{
	uint8_t status = ADC_DMA_Done;
	if (status == 1)
	{
		ADC_DMA_Done = 0;
	}
	return status;
}

void DMA2_Stream0_IRQHandler(void)
{
	if (DMA2->LISR & (1 << DMA_LISR_HTIF0_Pos))
	{
		// Write 1 to clear CHTIF1 flag
		DMA2->LIFCR |= (1 << DMA_LIFCR_CHTIF0_Pos);
		
		// ADC Buffer [0..3] is full
		pReady_to_Process = (ADC_Buffer + 0);
		
		ADC_DMA_Done = 1;
	}
	
	if (DMA2->LISR & (1 << DMA_LISR_TCIF0_Pos))
	{
		// Write 1 to clear CTCIF1 flag
		DMA2->LIFCR |= (1 << DMA_LIFCR_CTCIF0_Pos);
		
		// ADC Buffer [4..7] is full
		pReady_to_Process = (ADC_Buffer + 4);
		
		ADC_DMA_Done = 1;
	}
	
	if (DMA2->LISR & (1 << DMA_LISR_TEIF0_Pos))
	{
		// Write 1 to clear CTEIF0 flag
		DMA2->LIFCR |= (1 << DMA_LIFCR_CTEIF0_Pos);
	}
}

// Handling OVR flag 
void ADC_IRQHandler(void)
{
	if (ADC1->SR & (1 << ADC_SR_OVR_Pos))
	{
		// 1. Clear OVR flag
		ADC1->SR &= ~(1 << ADC_SR_OVR_Pos);
		
		// 2. Clear DMAEN bit in the used DMA stream
		DMA2_Stream0->CR &= ~(1 << DMA_SxCR_EN_Pos);
		while (DMA2_Stream0->CR & (1 << DMA_SxCR_EN_Pos));
		
		// 3. Reset bit DMA in ADC
		ADC1->CR2 &= ~(1 << ADC_CR2_DMA_Pos);
		ADC1->CR2 |= (1 << ADC_CR2_DMA_Pos);
		
		// 4. Re-init DMA peripheral
		ADC1_DMA_Init();
	}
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
	
	// Configure DMA peripheral for ADC conversion
	ADC1_DMA_Init();
	
	// Initalize ADC1 peripheral
	ADC1_Init();
	
	NVIC_EnableIRQ(DMA2_Stream0_IRQn); 
	NVIC_SetPriority(DMA2_Stream0_IRQn, 0);
	
	NVIC_EnableIRQ(ADC_IRQn);
	NVIC_SetPriority(ADC_IRQn, 1);
	
	/*****************Loop******************/
	while(1)
	{
		flag = ADC1_Receive_Data_DMA();
		
		if (flag == 1)
		{
			for (uint8_t i = 0; i < 4; i++)
			{
				printf("Value %d: %u\n", i, (uint16_t)pReady_to_Process[i]);
			}
		}
	}
}