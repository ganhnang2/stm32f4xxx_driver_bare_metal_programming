#include "stm32f4xx_adc.h"

/************************************************************************************************************************/
/*												Inits																	*/
/************************************************************************************************************************/

/**
 * @brief  						- Initializes the ADC peripheral according to the specified parameters in the ADC_Handle_t.
 *
 * @note   						- This function configures the ADC clock, resolution, scan mode, alignment, channels, and sampling time.
 *
 * @param pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC. 
 *
 * @return 						- None
 */
void ADC_Init(ADC_Handle_t* pADCHandle)
{
	// ADC clock enable
	if (pADCHandle->ADCx == ADC1)	
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_ADC1EN_Pos);
	}
	else if (pADCHandle->ADCx == ADC2)
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_ADC2EN_Pos);
	}
	else
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_ADC3EN_Pos);
	}
	
	// Select TIM3_TRGO event (1000) as external trigger for regular channels 
	if (pADCHandle->externalTrigEn == ENABLE)
	{
		pADCHandle->ADCx->CR2 &= ~(0x0F << ADC_CR2_EXTSEL_Pos);
		pADCHandle->ADCx->CR2 |= (0x08 << ADC_CR2_EXTSEL_Pos);
		
		// Select rising edges of hardware triggers
		// 00: Trigger detection disabled
		// 01: Trigger detection on the rising edge
		// 10: Trigger detection on the falling edge
		// 11: Trigger detection on both the rising and falling edges
		pADCHandle->ADCx->CR2 &= ~(0x03 << ADC_CR2_EXTEN_Pos);
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_EXTEN_Pos);
	}
	
	// Choose the frequency of the clock to the ADC
	// 00: PCLK2 divided by 2
	// 01: PCLK2 divided by 4
	// 10: PCLK2 divided by 6
	// 11: PCLK2 divided by 8
	// NOTE: PCLK2 = fAPB2
	ADC->CCR &= ~(0x03 << ADC_CCR_ADCPRE_Pos);
	
	// Configure all ADCs as independent (clear ADC_CCR_MULTI bits) 
	ADC->CCR &= ~(0x0F << ADC_CCR_MULTI_Pos);
	
	// Configure RES bits in pADCHandle->ADCx->CR1 to set the resolution as 12 bits. 
	pADCHandle->ADCx->CR1 &= ~(0x03 << ADC_CR1_RES_Pos);
	
	// Select right alignment in the pADCHandle->ADCx->CR2 register by setting ALIGN bit
	pADCHandle->ADCx->CR2 &= ~(1 << ADC_CR2_ALIGN_Pos);
	
	// Specify the channel numbers as the cardinal conversion in regular sequence
	uint8_t LBitVal;
	if (pADCHandle->numberOfChannels > 0)
	{
		LBitVal = pADCHandle->numberOfChannels - 1UL;		// L = numberOfChannels - 1
	}
	else
	{
		LBitVal = 0;
	}
	pADCHandle->ADCx->SQR1 &= ~(0x0F << ADC_SQR1_L_Pos);	// Clear L bits
	pADCHandle->ADCx->SQR1 |= (LBitVal << ADC_SQR1_L_Pos);	
	
	// Configure the channel number
	uint8_t rank, channel;
	uint8_t shift;
	for (uint8_t i = 0; i < pADCHandle->numberOfChannels; i++)
	{
		rank = pADCHandle->pConfig[i].rank;
		channel = pADCHandle->pConfig[i].channel;
		if (rank <= 6)
		{
			shift = (rank - 1) * 5;
			// Clear the SQx bits in the SQRx register
			pADCHandle->ADCx->SQR3 &= ~(0x1F << shift);
			
			// Configure the regular channel
			pADCHandle->ADCx->SQR3 |= (channel << shift);
		}
		else if (rank <= 12)
		{
			shift = (rank - 7) * 5;
			// Clear the SQx bits in the SQRx register
			pADCHandle->ADCx->SQR2 &= ~(0x1F << shift);
			
			// Configure the regular channel
			pADCHandle->ADCx->SQR2 |= (channel << shift);
		}
		else
		{
			shift = (rank - 13) * 5;
			// Clear the SQx bits in the SQRx register
			pADCHandle->ADCx->SQR1 &= ~(0x1F << shift);
			
			// Configure the regular channel
			pADCHandle->ADCx->SQR1 |= (channel << shift);
		}
	}
	
	// Select the ADC sample time to perform the ADC conversion for each channel.
	// Default: 84 cycles
	for (uint8_t i = 0; i < pADCHandle->numberOfChannels; i++)
	{
		channel = pADCHandle->pConfig[i].channel;
		if (channel < 10)
		{
			shift = channel * 3;
			// Clear the SMPx bits in the SMPRx register
			pADCHandle->ADCx->SMPR2 &= ~(0x07 << shift);
			
			// 100: 84 cycles
			pADCHandle->ADCx->SMPR2 |= (0x04 << shift);
		}
		else
		{
			shift = (channel - 10) * 3;
			// Clear the SMPx bits in the SMPRx register
			pADCHandle->ADCx->SMPR1 &= ~(0x07 << shift);
			
			// 100: 84 cycles
			pADCHandle->ADCx->SMPR1 |= (0x04 << shift);
		}
	}
	
	// Select ADC as scan mode (single conversion) by setting the ADC_CR1_SCAN bit in pADCHandle->ADCx->CR1.
	if (pADCHandle->scanModeEn == ENABLE)
	{
		pADCHandle->ADCx->CR1 |= (1 << ADC_CR1_SCAN_Pos);
	}
	else
	{
		pADCHandle->ADCx->CR1 &= ~(1 << ADC_CR1_SCAN_Pos);
	}
	
	// Disable continuous conversion: one conversion per external trigger  
	if (pADCHandle->continuousModeEn == ENABLE)
	{
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_CONT_Pos);
	}
	else
	{
		pADCHandle->ADCx->CR2 &= ~(1 << ADC_CR2_CONT_Pos);
	}
	
	// Enable Direct memory access mode (DMA)
	if (pADCHandle->DMAEn == ENABLE)
	{
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_DMA_Pos);
	
		// DMA requests are issued as long as data are converted and DMA = 1
		// (i.e: If DDS bit is set after last transfer data, ADC peripheral will automatically generate DMA
		// request again. Otherwises, ADC peripheral will stop requesting to DMA.)
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_DDS_Pos);
		
		// Enable OVR bit to detect data lost
		pADCHandle->ADCx->CR1 |= (1 << ADC_CR1_OVRIE_Pos);
		
		// Map the DMA_Stream_TypeDef object to the ADC peripheral in use (ADC1, ADC2, ADC3).
		if (pADCHandle->ADCx == ADC1)
		{
			pADCHandle->DMAStream = DMA2_Stream0;
		}
		else if (pADCHandle->ADCx == ADC2)
		{
			pADCHandle->DMAStream = DMA2_Stream2;
		}
		else
		{
			pADCHandle->DMAStream = DMA2_Stream1;
		}
	}
	
	// ADC is free
	pADCHandle->state = ADC_STATE_IDLE;
	
	// A/D Converter ON
	pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_ADON_Pos);
	
	// Wait until ADC is active
	while ((pADCHandle->ADCx->CR2 & (1 << ADC_CR2_ADON_Pos)) == 0);
}

/**
 * @brief  						- Initializes the DMA peripheral for ADC data transfer.
 *
 * @note   						- Configures the DMA stream mapped to the ADC for circular buffer, memory/peripheral sizes, and interrupts.
 *
 * @param pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC. 		
 *
 * @return 						- None
 */
void ADC_DMA_Init(ADC_Handle_t* pADCHandle)
{	
	/*******************************DMA Peripheral****************************/
	// Enable DMA2 clock
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA2EN_Pos);
	
	// Disable DMA channel
	// NOTE: Only configure the DMA peripheral when DMA is disabled
	pADCHandle->DMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
	while (pADCHandle->DMAStream->CR & (1 << DMA_SxCR_EN_Pos));
	
	// Peripheral data size 01 = 16 bits
	pADCHandle->DMAStream->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_PSIZE_Pos);
	
	// Memory data size: 01 = 16 bits
	pADCHandle->DMAStream->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_MSIZE_Pos);
	
	// Disable peripheral increment mode
	pADCHandle->DMAStream->CR &= ~(1 << DMA_SxCR_PINC_Pos);
	
	// Enable memory increment mode
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_MINC_Pos);
	
	// Circular mode (0 = disabled, 1 = enabled) 
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_CIRC_Pos); 
	
	// Interrupt enable 	
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
	
	// DMA Stream Selection 
	// Map DMA stream 0 to ADC1
	if (pADCHandle->ADCx == ADC1)
	{
		pADCHandle->DMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
	}
	else if (pADCHandle->ADCx == ADC2)
	{
		pADCHandle->DMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		pADCHandle->DMAStream->CR |= (0x01 << DMA_SxCR_CHSEL_Pos);
	}
	else
	{
		pADCHandle->DMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		pADCHandle->DMAStream->CR |= (0x02 << DMA_SxCR_CHSEL_Pos);
	}
}

/************************************************************************************************************************/
/*											Transfer Data																*/
/************************************************************************************************************************/
/**
 * @brief  						- Reads ADC data using polling mode.
 *
 * @note   						- This function blocks until the ADC conversion is complete for each channel.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the ping-pong buffer where converted data will be stored.
 * @param  length				- Number of data elements (per half buffer) to be transferred.
 *
 * @return 						- None
 */
// Polling
void ADC_Transfer_Data(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length)
{
	// Set EOCS bit to indicate that EOC bit = 1 at the end of each regular conversion
	// This helps prevent data loss when multiple channels simultaneously share a common DR register.
	pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_EOCS_Pos);
	
	for (int i = 0; i < length; i++)
	{
		// Start conversion of regular channels if triggering ADC conversion by software
		if (pADCHandle->externalTrigEn == DISABLE)
		{
			pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_SWSTART_Pos);
		}
		
		// Wait the completion of ADC conversion by checking whether ADC_SR_EOC 
		// in the ADC1->SR register has been set by the hardware.
		while ((pADCHandle->ADCx->SR & (1 << ADC_SR_EOC_Pos)) == 0);
		
		// Read the data
		*(buffer + i) = pADCHandle->ADCx->DR;
		
		// Increment the pointer
		buffer++;
	}
}

/**
 * @brief  						- Starts the ADC conversion in interrupt mode.
 *
 * @note   						- To prevent resource contention, user will implement double buffer (Ping-pong buffer) to read ADC conversion from ADC peripheral
 *								- This function must be called only once and placed before the main loop if external trigger is enabled.
 *								
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the ping-pong buffer where converted data will be stored.
 * @param  length				- Number of data elements (per half buffer) to be transferred.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_IT_Start(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length)
{
	// Start conversion of regular channels if triggering ADC conversion by software
	if (pADCHandle->externalTrigEn == DISABLE)
	{
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_SWSTART_Pos);
	}
	
	// Set EOCS bit to indicate that EOC bit = 1 at the end of each regular conversion
	// This helps prevent data loss when multiple regular channels simultaneously share a common DR register.
	pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_EOCS_Pos);

	pADCHandle->pBuffer = buffer;
	
	pADCHandle->bufferLen = length * 2;
	
	pADCHandle->currentLen = length * 2;
	
	// Interrupt enable for EOC
	pADCHandle->ADCx->CR1 |= (1 << ADC_CR1_EOCIE_Pos);
}
 
/**
 * @brief  						- Starts the ADC conversion in interrupt mode.
 *
 * @note   						- This function disables the EOC interrupt and turns off the ADC peripheral.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_IT_Stop(ADC_Handle_t* pADCHandle)
{
	// Interrupt disable
	pADCHandle->ADCx->CR1 &= ~(1 << ADC_CR1_EOCIE_Pos);
	
	// Disable ADC peripheral
	// A/D Converter OFF
	pADCHandle->ADCx->CR2 &= ~(1 << ADC_CR2_ADON_Pos);
	
	// ADC conversion is free
	pADCHandle->state = ADC_STATE_IDLE;
}

/**
 * @brief  						- Starts ADC data exchange in DMA mode.
 *
 * @note   						- By default, Circular mode is used to enable continuous data transfer between the DMA Controller and the ADC peripheral.
 *         						  This function must be called only once and placed before the main loop if external trigger is enabled.
 *         						  Otherwise, user must call this function continuously in main loop.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the ping-pong buffer where converted data will be stored.
 * @param  length				- Number of data elements (per half buffer) to be transferred.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_DMA_Start(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length)
{
	// Start conversion of regular channels if triggering ADC conversion by software
	if (pADCHandle->externalTrigEn == DISABLE)
	{
		pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_SWSTART_Pos);
	}
	
	pADCHandle->pBuffer = buffer;
	pADCHandle->bufferLen = length;
	
	// The length of data to be transferred from ADC peripheral to memory.
	pADCHandle->DMAStream->NDTR = pADCHandle->bufferLen * 2;
	
	// Peripheral address register
	pADCHandle->DMAStream->PAR = (uint32_t) &(pADCHandle->ADCx->DR);
	
	// Memory address register
	pADCHandle->DMAStream->M0AR = (uint32_t) pADCHandle->pBuffer;	
	
	// Interrupt enable
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);	
	
	// Enable DMA peripheral
	pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_EN_Pos);
}

/**
 * @brief  						-  Stops ADC data exchange in DMA mode.
 *
 * @note   						- This function disables DMA interrupts, disables the DMA peripheral, and turns off the ADC.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_DMA_Stop(ADC_Handle_t* pADCHandle)
{	
	// Interrupt disable
	pADCHandle->DMAStream->CR &= ~((1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos));	
	
	// Disable DMA peripheral
	pADCHandle->DMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
	
	// Disable ADC peripheral
	// A/D Converter OFF
	pADCHandle->ADCx->CR2 &= ~(1 << ADC_CR2_ADON_Pos);
	
	// ADC conversion is free
	pADCHandle->state = ADC_STATE_IDLE;
}

/**
 * @brief  						- Gets the current state of the ADC.
 *
 * @note   						- Updates the internal state to BUSY if a data transfer was recently completed (HT or TC ready).
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
uint8_t ADC_Get_State(ADC_Handle_t *pADCHandle)
{
	uint8_t state = pADCHandle->state;
	
	if (state == ADC_STATE_HT_READY || state == ADC_STATE_TC_READY)
	{
		// Set a flag to indicate that data transfer is in progress
		pADCHandle->state = ADC_STATE_BUSY;
	}
	
	return state;
}

/************************************************************************************************************************/
/*											Interrupt Handling															*/
/************************************************************************************************************************/
/**
 * @brief  						- Handles ADC interrupts (EOC, OVR).
 *
 * @note   						- This function reads converted data into the buffer and manages the ping-pong buffer states.
 *        						  It also handles Overrun (OVR) errors by clearing the flag and restarting DMA if enabled.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_IRQHandling(ADC_Handle_t *pADCHandle)
{
	uint8_t temp1, temp2;
	
	// Check whether EOC flag is set by hardware
	temp1 = pADCHandle->ADCx->SR & (1 << ADC_SR_EOC_Pos);
	temp2 = pADCHandle->ADCx->CR1 & (1 << ADC_CR1_EOCIE_Pos);
	if (temp1 && temp2)
	{
		// Read the data of ADC conversion
		*pADCHandle->pBuffer = pADCHandle->ADCx->DR;
		pADCHandle->pBuffer++;
		pADCHandle->currentLen--;
		
		if (pADCHandle->currentLen == 0)
		{
			// Transfer Complete: Pong buffer (pBuffer[N..2N-1]) is ready
			pADCHandle->state = ADC_STATE_TC_READY;
			
			// Reset the index of the data currently being processed
			pADCHandle->currentLen = pADCHandle->bufferLen;
			
			// Reset the pointer back to the base address
			pADCHandle->pBuffer -= pADCHandle->bufferLen;
		}
		else if (pADCHandle->currentLen == (pADCHandle->bufferLen / 2))
		{
			// Half Transfer Complete: Ping buffer (pBuffer[0..N-1]) is ready
			pADCHandle->state = ADC_STATE_HT_READY;
		}
		else
		{
			// Start conversion of regular channels if triggering ADC conversion by software
			if (pADCHandle->externalTrigEn == DISABLE)
			{
				pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_SWSTART_Pos);
			}
		}
	}
	
	// Check whether OVR flag is set by hardware
	temp1 = pADCHandle->ADCx->SR & (1 << ADC_SR_OVR_Pos);
	temp2 = pADCHandle->ADCx->CR1 & (1 << ADC_CR1_OVRIE_Pos);
	if (temp1 && temp2)
	{
		// 1. Clear OVR flag
		pADCHandle->ADCx->SR &= ~(1 << ADC_SR_OVR_Pos);
		
		// 2. Check whether DMA mode is enabled
		if (pADCHandle->ADCx->CR2 & (1 << ADC_CR2_DMA_Pos))
		{
			// Clear DMAEN bit in the used DMA stream
			pADCHandle->DMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
			while (pADCHandle->DMAStream->CR & (1 << DMA_SxCR_EN_Pos));
			
			// Reset bit DMA in ADC
			pADCHandle->ADCx->CR2 &= ~(1 << ADC_CR2_DMA_Pos);
			pADCHandle->ADCx->CR2 |= (1 << ADC_CR2_DMA_Pos);
			
			// Re-init DMA peripheral
			ADC_DMA_Init(pADCHandle);
			
			// The length of data to be transferred from ADC peripheral to memory.
			pADCHandle->DMAStream->NDTR = pADCHandle->bufferLen * 2;
			
			// Peripheral address register
			pADCHandle->DMAStream->PAR = (uint32_t) &(pADCHandle->ADCx->DR);
			
			// Memory address register
			pADCHandle->DMAStream->M0AR = (uint32_t) pADCHandle->pBuffer;
			
			// Enable DMA peripheral
			pADCHandle->DMAStream->CR |= (1 << DMA_SxCR_EN_Pos);
		}
		
		// 3. Reset the state flag
		pADCHandle->state = ADC_STATE_IDLE;
	}
}


/**
 * @brief  						- Handles DMA interrupts for ADC data transfer.
 *
 * @note   						- This function must be called from the DMA2_StreamX_IRQHandler that corresponds
 *        						  to the ADC peripheral in use (Stream0 = ADC1, Stream1 = ADC3, Stream2 = ADC2).
 *
 *         						  Ping-Pong (Double Buffer) principle with Circular DMA:
 *
 *        						  pBuffer  [  Ping (index 0 .. N-1)  |  Pong (index N .. 2N-1)  ]
 *                              					↑                           ↑
 *                         						HTIF fires                  TCIF fires
 *                   						DMA finished first half      DMA finished second half
 *                   						→ CPU reads Ping            → CPU reads Pong
 * 
 *        						- pBuffer must point to an array of size (2 * numberOfChannels) and must
 *           					  NOT be changed while DMA is running (it matches DMA M0AR).
 *         						- pReadyBuffer is marked volatile because it is written in the ISR and
 *           					  read from the main loop / task context.
 *         						- The NDTR value in ADC_DMA_Init must be set to (2 * numberOfChannels).
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_DMA_IRQHandling(ADC_Handle_t *pADCHandle)
{
	if (pADCHandle->DMAStream == DMA2_Stream0)
	{
		/* ---- ADC1: DMA2 Stream 0 (LISR/LIFCR) ---- */
		uint32_t isr = DMA2->LISR;

		// Half Transfer Complete: Ping buffer (pBuffer[0..N-1]) is ready
		if (isr & DMA_LISR_HTIF0)
		{
			DMA2->LIFCR |= DMA_LIFCR_CHTIF0;
			
			pADCHandle->state = ADC_STATE_HT_READY;
		}

		// Transfer Complete: Pong buffer (pBuffer[N..2N-1]) is ready
		if (isr & DMA_LISR_TCIF0)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTCIF0;
			
			pADCHandle->state = ADC_STATE_TC_READY;
		}

		// Transfer Error
		if (isr & DMA_LISR_TEIF0)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTEIF0;
		}
	}
	else if (pADCHandle->DMAStream == DMA2_Stream1)
	{
		/* ---- ADC3: DMA2 Stream 1 (LISR/LIFCR, offset 6) ---- */
		uint32_t isr = DMA2->LISR;

		// Half Transfer Complete: Ping buffer ready
		if (isr & DMA_LISR_HTIF1)
		{
			DMA2->LIFCR |= DMA_LIFCR_CHTIF1;
			
			pADCHandle->state = ADC_STATE_HT_READY;
		}

		// Transfer Complete: Pong buffer ready
		if (isr & DMA_LISR_TCIF1)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTCIF1;
			
			pADCHandle->state = ADC_STATE_TC_READY;
		}

		// Transfer Error
		if (isr & DMA_LISR_TEIF1)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTEIF1;
		}
	}
	else if (pADCHandle->DMAStream == DMA2_Stream2)
	{
		/* ---- ADC2: DMA2 Stream 2 (LISR/LIFCR, offset 16) ---- */
		uint32_t isr = DMA2->LISR;

		// Half Transfer Complete: Ping buffer ready
		if (isr & DMA_LISR_HTIF2)
		{
			DMA2->LIFCR |= DMA_LIFCR_CHTIF2;
			
			pADCHandle->state = ADC_STATE_HT_READY;
		}

		// Transfer Complete: Pong buffer ready
		if (isr & DMA_LISR_TCIF2)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTCIF2;
			
			pADCHandle->state = ADC_STATE_TC_READY;
		}

		// Transfer Error
		if (isr & DMA_LISR_TEIF2)
		{
			DMA2->LIFCR |= DMA_LIFCR_CTEIF2;
		}
	}
}