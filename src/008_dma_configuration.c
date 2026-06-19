/*
	This program guides the configuration of the DMA peripheral on STM32F4xxx. We will configure the USART1 
	receive buffer not empty (RXNE) event as the trigger signal for stream 5 of DMA2 by programming the channel 
	selection register (CSELR).
	-> When USART receives a byte, hardware sets the RXNE flag. If the channel enable bit (EN) 
	is set in the SxCR register, each RXNE event triggers one DMA transfer request.
*/

#include "stm32f407xx.h"
#include "core_cm4.h"

#define MAX_BUFFER		6
uint8_t buffer[MAX_BUFFER];

void DMA2_Init()
{
	// Enable DMA clock
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA2EN_Pos);
	
	// Disable DMA channel
	// NOTE: Only configure the DMA peripheral when DMA is disabled
	DMA2_Stream5->CR &= ~(1 << DMA_SxCR_EN_Pos);
	
	// Peripheral data size 00 = 8bits
	DMA2_Stream5->CR &= (0x03 << DMA_SxCR_PSIZE_Pos);
	
	// Memory data size: 00 = 8 bits
	DMA2_Stream5->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
	
	// Disable peripheral increment mode
	DMA2_Stream5->CR &= ~(1 << DMA_SxCR_PINC_Pos);
	
	// Enable memory increment mode
	DMA2_Stream5->CR |= (1 << DMA_SxCR_MINC_Pos);
	
	// Transfer direction: to memory
	DMA2_Stream5->CR &= ~(0x03 << DMA_SxCR_DIR_Pos);
	
	// Number of data to transfer 
	DMA2_Stream5->NDTR = 6;
	
	// Peripheral address 
	DMA2_Stream5->PAR = (uint32_t)&(USART1->DR);
	
	// Receive buffer address 
	DMA2_Stream5->M0AR = (uint32_t)buffer;
	
	// Choose the channel selection (Channel 4 - USART1_RX)
	DMA2_Stream5->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
	DMA2_Stream5->CR |= (0x04 << DMA_SxCR_CHSEL_Pos);
	
	// Enable DMA2 Stream 5
	DMA2_Stream5->CR |= (1 << DMA_SxCR_EN_Pos);
	
	// Enable interrupt 
	DMA2_Stream5->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
	
	// Set the priority as the most urgent 
	NVIC_SetPriority(DMA2_Stream5_IRQn, 0); 
	
	// Enable NVIC interrupt 
	NVIC_EnableIRQ(DMA2_Stream5_IRQn);
}

void DMA2_Stream5_IRQHandler(void)
{
	// Transfer complete
	if (DMA2->HISR & (1 << DMA_HISR_TCIF5_Pos))		
	{
		// Clear this flag CTCIF5 by writing 1 to this bit 
		DMA2->HIFCR |= (1 << DMA_HIFCR_CTCIF5_Pos);
		
		// Implementation section to be written by the user here
		// ...
	}
	
	// Half-transfer complete
	if (DMA2->HISR & (1 << DMA_HISR_HTIF5_Pos))
	{
		// Clear this flag CHTIF by writing 1 to this bit 
		DMA2->HIFCR |= (1 << DMA_HIFCR_CHTIF5_Pos);
		
		// Implementation section to be written by the user here
		// ...
	}
	
	// transfer error
	if (DMA2->HISR & (1 << DMA_HISR_TEIF5_Pos))
	{
		// Clear this flag CTEIF by writing 1 to this bit 
		DMA2->HIFCR |= (1 << DMA_HIFCR_CTEIF5_Pos);
		
		// Implementation section to be written by the user here
		// ...
	}
}

int main()
{
	// Initialize DMA2 peripheral
	DMA2_Init();
	
	// Implementation section to be written by the user here
	
	while(1)
	{
	}
}