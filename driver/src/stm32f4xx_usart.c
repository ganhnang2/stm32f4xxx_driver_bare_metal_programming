#include "stm32f4xx_usart.h"

static void __USART_Send(USART_Handle_t *pUSARTHandle);
static void __USART_Receive(USART_Handle_t *pUSARTHandle);

/**
 * @brief  						- Configure the Baud Rate register.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  baudrate 			- Baud rate value.
 *
 * @return 						- None
 */
void USART_Set_Baud_Rate(USART_Handle_t* pUSARTHandle, uint32_t baudrate)
{
	uint32_t mantissa, fraction;
	uint32_t usartdiv;
	uint32_t PCLKx = pUSARTHandle->config.frequency;
	
	pUSARTHandle->config.baudrate = baudrate;
	// OVER8 = 0
	if (pUSARTHandle->config.oversampling8 == 0)
	{
		// Multiply to 100 to take the fraction part
		usartdiv = ((100 * PCLKx) / (16 * baudrate));
	}
	// OVER8 = 1
	else
	{
		// Multiply to 100 to take the fraction part
		usartdiv = ((100 * PCLKx) / (8 * baudrate));
	}
	
	// Calculate the mantissa and fraction part
	mantissa = usartdiv / 100;
	fraction = (usartdiv - (mantissa * 100));
	
	// OVER8 = 0
	if (pUSARTHandle->config.oversampling8 == 0)
	{
		fraction = (((fraction * 16) + 50) / 100) & (uint8_t)0x0F;
	}
	// OVER8 = 1
	else
	{
		fraction = (((fraction * 8) + 50) / 100) & (uint8_t)0x07;
	}
	
	// Set the value to BRR register
	pUSARTHandle->USARTx->BRR = 0;
	pUSARTHandle->USARTx->BRR |= (mantissa << USART_BRR_DIV_Mantissa_Pos);
	pUSARTHandle->USARTx->BRR |= (fraction << USART_BRR_DIV_Fraction_Pos);
}

/**
 * @brief  						- Initialize the USART peripheral.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART_Init(USART_Handle_t* pUSARTHandle)
{
	/******************************USART*********************************/
	// USART clock enable
	if (pUSARTHandle->USARTx == USART1)
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_USART1EN_Pos);
	}
	else if (pUSARTHandle->USARTx == USART2)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_USART2EN_Pos);
	}
	else if (pUSARTHandle->USARTx == USART3)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_USART3EN_Pos);
	}
	else if (pUSARTHandle->USARTx == UART4)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_UART4EN_Pos);
	}
	else if (pUSARTHandle->USARTx == UART5)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_UART5EN_Pos);
	}
	else if (pUSARTHandle->USARTx == USART6)
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_USART6EN_Pos);
	}
	
	// Disable USART
	pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_UE_Pos);
	
	// Set data Length to 8 bits 
	// 0: 1 Start bit, 8 Data bits, 1: 1 Start bit, 9 Data Bits
	pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_M_Pos);
	
	// Select 1 stop bit
	// 00: 1 bit, 01: 0.5 bit, 10: 2 bits, 11: 1.5 bit
	pUSARTHandle->USARTx->CR2 &= ~(0x03 << USART_CR2_STOP_Pos);
	
	// Set parity control as no parity 
	// 0 = no parity, 
	// 1 = parity enabled (then, program PS bit to select Even or Odd parity)
	pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_PCE_Pos);
	
	// Oversampling8
	// 0 = oversampling by 16, 1 = oversampling by 8 
	if (pUSARTHandle->config.oversampling8 == 1)
	{
		pUSARTHandle->USARTx->CR1 |= 1 << USART_CR1_OVER8_Pos;
	}
	else
	{
		pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_OVER8_Pos);
	}
	
	// USART is free
	pUSARTHandle->TxState = USART_STATE_IDLE;
	pUSARTHandle->RxState = USART_STATE_IDLE;
	
	// Set baud rate value to BRR register
	USART_Set_Baud_Rate(pUSARTHandle, pUSARTHandle->config.baudrate);
	
	// Enable transmission and reception 
	pUSARTHandle->USARTx->CR1 |= (1 << USART_CR1_TE_Pos) | (1 << USART_CR1_RE_Pos);
	
	// Enable USART 
	pUSARTHandle->USARTx->CR1 |= (1 << USART_CR1_UE_Pos);
}

/**
 * @brief  						- Configure DMA mode only for USART1.
 *
 * @note   						- Only use DMA for USART1.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART1_DMA_Init(USART_Handle_t* pUSARTHandle)
{
	// NOTE: Only use DMA for USART1
	if (pUSARTHandle->USARTx == USART1)
	{
		
		/********************************DMA USART*********************************/
		pUSARTHandle->USARTx->CR3 |= (1 << USART_CR3_DMAT_Pos);  // Enable DMA Transmit request
		pUSARTHandle->USARTx->CR3 |= (1 << USART_CR3_DMAR_Pos);  // Enable DMA Receive request
		
		/*******************************DMA Peripheral****************************/
		// Enable DMA2 clock
		RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA2EN_Pos);
		
		//======USART1_RX========//
		// Disable DMA channel
		// NOTE: Only configure the DMA peripheral when DMA is disabled
		DMA2_Stream5->CR &= ~(1 << DMA_SxCR_EN_Pos);
		while (DMA2_Stream5->CR & (1 << DMA_SxCR_EN_Pos));
		
		// Peripheral data size 00 = 8bits
		DMA2_Stream5->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
		
		// Memory data size: 00 = 8 bits
		DMA2_Stream5->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
		
		// Disable peripheral increment mode
		DMA2_Stream5->CR &= ~(1 << DMA_SxCR_PINC_Pos);
		
		// Enable memory increment mode
		DMA2_Stream5->CR |= (1 << DMA_SxCR_MINC_Pos);
		
		// Choose the channel selection (Steam 5 & Channel 4 - USART1_RX)
		DMA2_Stream5->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		DMA2_Stream5->CR |= (0x04 << DMA_SxCR_CHSEL_Pos);
		
		//======USART1_TX========//
		DMA2_Stream7->CR &= ~(1 << DMA_SxCR_EN_Pos);
		while (DMA2_Stream7->CR & (1 << DMA_SxCR_EN_Pos));
		
		// Peripheral data size 00 = 8bits
		DMA2_Stream7->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
		
		// Memory data size: 00 = 8 bits
		DMA2_Stream7->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
		
		// Disable peripheral increment mode
		DMA2_Stream7->CR &= ~(1 << DMA_SxCR_PINC_Pos);
		
		// Enable memory increment mode
		DMA2_Stream7->CR |= (1 << DMA_SxCR_MINC_Pos);
		
		// Choose the channel selection (Steam 7 & Channel 4 - USART1_TX)
		DMA2_Stream7->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		DMA2_Stream7->CR |= (0x04 << DMA_SxCR_CHSEL_Pos);
	}
}

/**
 * @brief  						- Write data by using Polling method.
 *
 * @note   						- Blocks until all bytes are sent.
 *
 * @param  USARTx 				- Pointer to USART registers base address.
 * @param  buffer 				- Pointer to the data buffer to be transmitted.
 * @param  nBytes 				- Number of bytes to be transmitted.
 *
 * @return 						- None
 */
void USART_Write(USART_TypeDef *USARTx, uint8_t *buffer, uint32_t nBytes)
{
	int i;
	for (i = 0; i < nBytes; i++)
	{
		while (!(USARTx->SR & (1 << USART_SR_TXE_Pos))); 		// Wait until hardware sets TXE 
		USARTx->DR = buffer[i] & 0xFF; 							// Writing to DR clears TXE flag 
	}
	
	// Wait until TC bit is set. TC is set by hardware and cleared by software.
	while (!(USARTx->SR & (1 << USART_SR_TC_Pos))); 		// TC: Transmission complete flag
	
	// Clear the flag TC by software
	USARTx->SR &= ~(1 << USART_SR_TC_Pos);
}

/**
 * @brief  						- Read data by using Polling method.
 *
 * @note   						- Blocks until bytes are received or termination character is found.
 *
 * @param  USARTx 				- Pointer to USART registers base address.
 * @param  buffer 				- Pointer to the data buffer where received data will be stored.
 * @param  nBytes 				- Maximum number of bytes to receive.
 *
 * @return 						- None
 */
void USART_Read(USART_TypeDef *USARTx, uint8_t *buffer, uint32_t nBytes)
{
	int i;
	
	for (i = 0; i < nBytes - 1; i++)
	{
		while (!(USARTx->SR & (1 << USART_SR_RXNE_Pos))); 		// Wait until hardware sets RXNE 
		buffer[i] = USARTx->DR; 								// Reading DR clear RXNE flags
		
		if (buffer[i] == '\r' || buffer[i] == '\0' || buffer[i] == '\n')
			break;
	}
	
	// Add the NULL character
	buffer[i] = '\0';
}

/**
 * @brief  						- Write data by using Interrupt-driven method.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  buffer 				- Pointer to the data buffer to be transmitted.
 * @param  nBytes 				- Number of bytes to be transmitted.
 *
 * @return 						- None
 */
void USART_Write_IT(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes)
{
	uint8_t txState = pUSARTHandle->TxState;
	if (txState != USART_STATE_BUSY)
	{
		pUSARTHandle->TxState = USART_STATE_BUSY;						// Set state to busy
		pUSARTHandle->pTxBuffer = buffer;
		pUSARTHandle->TxLen = nBytes;
	
		// Transmit register empty interrupt 
		pUSARTHandle->USARTx->CR1 |= (1 << USART_CR1_TXEIE_Pos);
		
		// Write to Transmit Data Register (DR) to start transmission 
		// An interrupt will be initiated after data in DR has been sent. 
		pUSARTHandle->USARTx->DR = *buffer;
	}
}

/**
 * @brief  						- Read data by using Interrupt-driven method.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  buffer 				- Pointer to the data buffer where received data will be stored.
 * @param  nBytes 				- Maximum number of bytes to receive.
 *
 * @return 						- None
 */
void USART_Read_IT(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes)
{
	uint8_t rxState = pUSARTHandle->RxState;
	
	if (rxState != USART_STATE_BUSY)
	{
		pUSARTHandle->RxState = USART_STATE_BUSY;						// Set state to busy
		pUSARTHandle->USARTx->CR1 |= (1 << USART_CR1_RXNEIE_Pos);		// Receive Register not empty interrupt
		pUSARTHandle->pRxBuffer = buffer;
		pUSARTHandle->RxLen = nBytes;
	}
}

/**
 * @brief  						- Write data by using DMA (Direct Memory Access).
 *
 * @note   						- Only USART1 is supported for DMA in this driver.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  buffer 				- Pointer to the data buffer to be transmitted.
 * @param  nBytes 				- Number of bytes to be transmitted.
 *
 * @return 						- None
 */
void USART_Write_DMA(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes)
{
	uint8_t txState = pUSARTHandle->TxState;
	
	// NOTE: Only use DMA for USART1
	if (txState != USART_STATE_BUSY)
	{
		pUSARTHandle->TxState = USART_STATE_BUSY;	
		pUSARTHandle->TxLen = nBytes;
		pUSARTHandle->pTxBuffer = buffer;
		
		// Number of data to transfer 
		DMA2_Stream7->NDTR = nBytes;
		
		// Peripheral address 
		DMA2_Stream7->PAR = (uint32_t)&(pUSARTHandle->USARTx->DR);
		
		// Transmit buffer address 
		DMA2_Stream7->M0AR = (uint32_t)pUSARTHandle->pTxBuffer;
		
		// Transfer direction: to peripheral
		DMA2_Stream7->CR &= ~(0x03 << DMA_SxCR_DIR_Pos);
		DMA2_Stream7->CR |= (0x01 << DMA_SxCR_DIR_Pos);
		
		// Enable interrupt 
		DMA2_Stream7->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
		
		// Enable DMA2 Stream 7
		DMA2_Stream7->CR |= (1 << DMA_SxCR_EN_Pos);
	}
}

/**
 * @brief  						- Read data by using DMA (Direct Memory Access).
 *
 * @note   						- Only USART1 is supported for DMA in this driver.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  buffer 				- Pointer to the data buffer where received data will be stored.
 * @param  nBytes 				- Maximum number of bytes to receive.
 *
 * @return 						- None
 */
void USART_Read_DMA(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes)
{
	uint8_t rxState = pUSARTHandle->RxState;
	
	// NOTE: Only use DMA for USART1
	if (rxState != USART_STATE_BUSY)
	{	
		pUSARTHandle->RxState = USART_STATE_BUSY;	
		pUSARTHandle->RxLen = nBytes;
		pUSARTHandle->pRxBuffer = buffer;
		
		// Transfer direction: to memory
		DMA2_Stream5->CR &= ~(0x03 << DMA_SxCR_DIR_Pos);
		
		// Number of data to transfer 
		DMA2_Stream5->NDTR = nBytes;
		
		// Peripheral address 
		DMA2_Stream5->PAR = (uint32_t)&(pUSARTHandle->USARTx->DR);
		
		// Receive buffer address 
		DMA2_Stream5->M0AR = (uint32_t)pUSARTHandle->pRxBuffer;
		
		// Enable interrupt
		DMA2_Stream5->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
		
		// Enable DMA2 Stream 5
		DMA2_Stream5->CR |= (1 << DMA_SxCR_EN_Pos);
	}
}

/**
 * @brief  						- Get the state of USART conversion.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- The current state of the USART (e.g., ADC_STATE_IDLE, ADC_STATE_BUSY)
 */
uint8_t USART_Get_State(USART_Handle_t *pUSARTHandle, uint8_t mode)
{	
	if (mode == USART_TX_MODE)
	{
		return pUSARTHandle->TxState;
	}
	else
	{
		return pUSARTHandle->RxState;
	}
}

/**
 * @brief  						- Internal helper to handle receiving data in Interrupt-driven mode.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure.
 *
 * @return 						- None
 */
static void __USART_Receive(USART_Handle_t *pUSARTHandle)
{
	if (pUSARTHandle->USARTx->SR & (1 << USART_SR_RXNE_Pos))						// Check RXNE flag 	
	{
		*pUSARTHandle->pRxBuffer = pUSARTHandle->USARTx->DR;						// Reading DR clears the RXNE flag 
		
		// Check buffer overflow and the received character
		if (pUSARTHandle->RxLen > 0)
		{
			if (*pUSARTHandle->pRxBuffer == '\r' || *pUSARTHandle->pRxBuffer == '\n')
			{
				// Add the NULL character
				*pUSARTHandle->pRxBuffer = '\0';
				pUSARTHandle->RxState = USART_STATE_IDLE;							// Clear the flag RxState to indicate that RX is free
				pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_RXNEIE_Pos);			// Disable RXNEIE interrupt
			}
		}
		else
		{
			*pUSARTHandle->pRxBuffer = '\0';										// Add the NULL character
			pUSARTHandle->RxState = USART_STATE_IDLE;								// Clear the flag RxState to indicate that RX is complete
			pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_RXNEIE_Pos);				// Disable RXNEIE interrupt
		}
		
		(pUSARTHandle->pRxBuffer)++;
		pUSARTHandle->RxLen--;
	}
}

/**
 * @brief  						- Internal helper to handle transmitting data in Interrupt-driven mode.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure.
 *
 * @return 						- None
 */
static void __USART_Send(USART_Handle_t *pUSARTHandle)
{
	if (pUSARTHandle->USARTx->SR & (1 << USART_SR_TXE_Pos))					// Check TXE flag 	
	{
		(pUSARTHandle->pTxBuffer)++;			// Bytes that have been sent 
		if (pUSARTHandle->TxLen > 0)			// Transmit the next byte
		{
			pUSARTHandle->USARTx->DR = (*pUSARTHandle->pTxBuffer) & 0xFF;	// Writing to DR clears TXE 
		}
		else				// Transmission completes
		{
			pUSARTHandle->TxState = USART_STATE_IDLE;						// Clear the flag TxState to indicate that TX is free
			pUSARTHandle->USARTx->CR1 &= ~(1 << USART_CR1_TXEIE_Pos);		// Disable TXE interrupt
		}
		
		pUSARTHandle->TxLen--;
	}
}

/**
 * @brief  						- Interrupt handling for USART TX/RX.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART_IRQHandling(USART_Handle_t *pUSARTHandle)
{
	uint32_t temp1, temp2;
	
	/**********************************Interrupt-driven******************************/
	// Let's check TXE flag
	temp1 = pUSARTHandle->USARTx->SR & (1 << USART_SR_TXE_Pos);
	temp2 = pUSARTHandle->USARTx->CR1 & (1 << USART_CR1_TXEIE_Pos);
	if (temp1 && temp2)
	{
		__USART_Send(pUSARTHandle);
	}
	
	// Let's check RXNE flag
	temp1 = pUSARTHandle->USARTx->SR & (1 << USART_SR_RXNE_Pos);
	temp2 = pUSARTHandle->USARTx->CR1 & (1 << USART_CR1_RXNEIE_Pos);
	if (temp1 && temp2)
	{
		__USART_Receive(pUSARTHandle);
	}
}

/**
 * @brief  						- Interrupt handling for USART1 DMA.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART1_DMA_IRQHandling(USART_Handle_t *pUSARTHandle)
{
	uint32_t temp1, temp2;
	/**************************************USART1_TX***************************************/
	// Let's check Transfer complete (TCIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_TCIF7_Pos);
	temp2 = DMA2_Stream7->CR & (1 << DMA_SxCR_TCIE_Pos); 
	if (temp1 && temp2)
	{
		pUSARTHandle->TxState = USART_STATE_IDLE;		// Clear the flag TxState to indicate that TX is free
		DMA2->HIFCR |= 1 << DMA_HIFCR_CTCIF7_Pos;		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
		DMA2_Stream7->CR &= ~((1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos));		// Disable interrupt
		DMA2_Stream7->CR &= ~(1 << DMA_SxCR_EN_Pos);	// Disable DMA2_Stream7
	}
	
	// Let's check Transfer complete (HTIIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_HTIF7_Pos);
	temp2 = DMA2_Stream7->CR & (1 << DMA_SxCR_HTIE_Pos); 
	if (temp1 && temp2)
	{
		DMA2->HIFCR |= 1 << DMA_HIFCR_CHTIF7_Pos; 		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
	}
	
	// Let's check Transfer Error (HTIIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_TEIF7_Pos);
	temp2 = DMA2_Stream7->CR & (1 << DMA_SxCR_TEIE_Pos); 
	if (temp1 && temp2)
	{
		DMA2->HIFCR |= 1 << DMA_HIFCR_CTEIF7_Pos;		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
		
		// Transfer data again
		if (pUSARTHandle->TxState == USART_STATE_BUSY)
		{
			pUSARTHandle->TxState = USART_STATE_IDLE;	// Clear the flag TxState to indicate that TX is free
			USART_Write_DMA(pUSARTHandle, pUSARTHandle->pTxBuffer, pUSARTHandle->TxLen);
		}
	}
	
	/**************************************USART1_RX***************************************/
	// Let's check Transfer complete (TEIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_TCIF5_Pos);
	temp2 = DMA2_Stream5->CR & (1 << DMA_SxCR_TCIE_Pos); 
	if (temp1 && temp2)
	{
		pUSARTHandle->RxState = USART_STATE_IDLE;		// Clear the flag TxState to indicate that TX is free
		DMA2->HIFCR |= 1 << DMA_HIFCR_CTCIF5_Pos;		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
		DMA2_Stream5->CR &= ~((1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos));		// Disable interrupt
		DMA2_Stream5->CR &= ~(1 << DMA_SxCR_EN_Pos);	// Disable DMA2_Stream5
	}
	
	// Let's check Half Transfer complete (HTIIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_HTIF5_Pos);
	temp2 = DMA2_Stream5->CR & (1 << DMA_SxCR_HTIE_Pos); 
	if (temp1 && temp2)
	{
		DMA2->HIFCR |= 1 << DMA_HIFCR_CHTIF5_Pos; 		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
	}
	
	// Let's check Transfer Error (TIIE)
	temp1 = DMA2->HISR & (1 << DMA_HISR_TEIF5_Pos);
	temp2 = DMA2_Stream5->CR & (1 << DMA_SxCR_TEIE_Pos); 
	if (temp1 && temp2)
	{
		DMA2->HIFCR |= 1 << DMA_HIFCR_CTEIF5_Pos;		// writing 1 to the corresponding bit in the DMA_HIFCR register to clear the corresponding TCIF flag 
		
		// Transfer data again
		if (pUSARTHandle->RxState == USART_STATE_BUSY)
		{
			pUSARTHandle->RxState = USART_STATE_IDLE;	// Clear the flag TxState to indicate that TX is free
			USART_Read_DMA(pUSARTHandle, pUSARTHandle->pRxBuffer, pUSARTHandle->RxLen);
		}
	}
}