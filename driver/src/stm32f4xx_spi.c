/*
 * stm32f4xx_spi_driver.c
 *
 *  Created on: May 22, 2026
 *      Author: ASUS
 */

#include "stm32f4xx_spi.h"
#include <stddef.h>

// helper function. Keyword static indicate that the user must not allow to call these functions.
static void spi_txe_interrupt_handle(SPI_Handle_t* pSPIHandle);
static void spi_rxne_interrupt_handle(SPI_Handle_t* pSPIHandle);
static void spi_ovr_interrupt_handle(SPI_Handle_t* pSPIHandle);
static void spi_dma_process_interrupt(SPI_Handle_t* pSPIHandle, DMA_TypeDef* pDMA, DMA_Stream_TypeDef* pStream, uint8_t stream_idx, uint8_t mode);

/**
 * @brief  				- Initializes the SPI peripheral according to the specified parameters in the SPI_Handle_t.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @retval None
 */
void SPI_Init(SPI_Handle_t *pSPIHandle)
{
	// SPI clock enable
	if (pSPIHandle->pSPIx == SPI1)
	{
		RCC->APB2ENR |= (1 << RCC_APB2ENR_SPI1EN_Pos);
	}
	else if (pSPIHandle->pSPIx == SPI2)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_SPI2EN_Pos);
	}		
	else if (pSPIHandle->pSPIx == SPI3)
	{
		RCC->APB1ENR |= (1 << RCC_APB1ENR_SPI3EN_Pos);
	}
	
	// first lets configure the SPI_CR1 register
	uint32_t tempReg = 0;

	//1. configure the device mode
	tempReg &= ~(1 << SPI_CR1_MSTR_Pos);
	tempReg |= pSPIHandle->SPI_Config.SPI_DeviceMode << SPI_CR1_MSTR_Pos;

	//2. configure the bus config
	if (pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_FD)
	{
		// bidi mode should be cleared
		tempReg &= ~(1 << SPI_CR1_BIDIMODE_Pos);
	}
	else if (pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_HD)
	{
		// bidi mode should be set
		tempReg |= (1 << SPI_CR1_BIDIMODE_Pos);
	}
	else if (pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_SIMPLEX_ONLY)
	{
		// bidi mode should be cleared
		// RXONLY bit must be set
		tempReg &= ~(1 << SPI_CR1_BIDIMODE_Pos);
		tempReg |= (1 << SPI_CR1_RXONLY_Pos);
	}

	//3. configure the spi serial clock speed (baud rate)
	tempReg &= ~(0x07 << SPI_CR1_BR_Pos);
	tempReg |= (pSPIHandle->SPI_Config.SPI_SclkSpeed << SPI_CR1_BR_Pos);
	//4. configure the DFF
	tempReg &= ~(1 << SPI_CR1_DFF_Pos);
	tempReg |= (pSPIHandle->SPI_Config.SPI_DFF << SPI_CR1_DFF_Pos);
	//5. configure the CPOL
	tempReg &= ~(1 << SPI_CR1_CPOL_Pos);
	tempReg |= (pSPIHandle->SPI_Config.SPI_CPOL << SPI_CR1_CPOL_Pos);
	//6. configure the CPHA
	tempReg &= ~(1 << SPI_CR1_CPHA_Pos);
	tempReg |= (pSPIHandle->SPI_Config.SPI_CPHA << SPI_CR1_CPHA_Pos);
	
	// 7. Configure the SSM (Software Slave Management)
	tempReg &= ~(1 << SPI_CR1_SSM_Pos);
	tempReg |= (pSPIHandle->SPI_Config.SPI_SSM << SPI_CR1_SSM_Pos);
	
	// If MCU is in master mode and SSM bit = 1, we must set SSI bit to avoid MODF error
	// Note: We check the new configuration, not the hardware register
	if ((pSPIHandle->SPI_Config.SPI_DeviceMode == SPI_MODE_MASTER) && (pSPIHandle->SPI_Config.SPI_SSM == SPI_SSM_EN))
	{
		tempReg |= (1 << SPI_CR1_SSI_Pos);
	}
	
	// 8. Reset the state flag
	pSPIHandle->TxState = SPI_STATE_IDLE;
	pSPIHandle->RxState = SPI_STATE_IDLE;
	
	// 9. Enable SPI
	tempReg |= (1 << SPI_CR1_SPE_Pos);

	pSPIHandle->pSPIx->CR1 = tempReg;
}

/**
 * @brief  					- Initializes the DMA for SPI Transmission and Reception.
 * @note   					- Pre-configured streams and channels:
 *         						+ SPI1_RX: DMA2_Stream2_Channel3
 *         						+ SPI1_TX: DMA2_Stream3_Channel3
 *         						+ SPI2_RX: DMA1_Stream3_Channel0
 *         						+ SPI2_TX: DMA1_Stream4_Channel0
 *        						+ SPI3_RX: DMA1_Stream2_Channel0
 *         						+ SPI3_TX: DMA1_Stream7_Channel0
 * @param  	pSPIHandle		-  Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @retval 	None
 */
void SPI_DMA_Init(SPI_Handle_t *pSPIHandle)
{
	/********************************DMA*********************************/
	pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_TXDMAEN_Pos);  	// Enable DMA Transmit request
	pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_RXDMAEN_Pos);  	// Enable DMA Receive request
	
	/*******************************DMA Peripheral****************************/
	// Map the DMA_Stream_TypeDef object to the SPIx peripheral in use (SPI1, SPI2, SPI3).
	if (pSPIHandle->pSPIx == SPI1)
	{
		pSPIHandle->pTxDMAStream = DMA2_Stream3;
		pSPIHandle->pRxDMAStream = DMA2_Stream2;
	}
	else if (pSPIHandle->pSPIx == SPI2)
	{
		pSPIHandle->pTxDMAStream = DMA2_Stream4;
		pSPIHandle->pRxDMAStream = DMA2_Stream3;
	}
	else
	{
		pSPIHandle->pTxDMAStream = DMA1_Stream7;
		pSPIHandle->pRxDMAStream = DMA1_Stream2;
	}
	
	// Enable DMA1 clock
	if (pSPIHandle->pSPIx == SPI1)
	{
		RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA2EN_Pos);
	}
	else
	{
		RCC->AHB1ENR |= (1 << RCC_AHB1ENR_DMA1EN_Pos);
	}
	
	//======SPIx_RX========//
	// Disable DMA channel
	// NOTE: Only configure the DMA peripheral when DMA is disabled
	pSPIHandle->pRxDMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
	while (pSPIHandle->pRxDMAStream->CR & (1 << DMA_SxCR_EN_Pos));
	
	// Peripheral data size: 00 = 8bits
	pSPIHandle->pRxDMAStream->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
	// Check DFF bit in CR1
	if (pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos))
	{
		// Peripheral data size: 01 = 16bits
		pSPIHandle->pRxDMAStream->CR |= (0x01 << DMA_SxCR_PSIZE_Pos);
	}
	
	// Memory data size: 00 = 8bits, 01 = 16bits, 10: 32bits
	pSPIHandle->pRxDMAStream->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
	// Check DFF bit in CR1
	if (pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos))
	{
		// Memory data size: 01 = 16bits
		pSPIHandle->pRxDMAStream->CR |= (0x01 << DMA_SxCR_MSIZE_Pos);
	}
	
	// Disable peripheral increment mode
	pSPIHandle->pRxDMAStream->CR &= ~(1 << DMA_SxCR_PINC_Pos);
	
	// Enable memory increment mode
	pSPIHandle->pRxDMAStream->CR |= (1 << DMA_SxCR_MINC_Pos);
	
	//======SPIx_TX========//
	pSPIHandle->pTxDMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
	while (pSPIHandle->pTxDMAStream->CR & (1 << DMA_SxCR_EN_Pos));
	
	// Peripheral data size: 00 = 8bits
	pSPIHandle->pTxDMAStream->CR &= ~(0x03 << DMA_SxCR_PSIZE_Pos);
	// Check DFF bit in CR1
	if (pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos))
	{
		// Peripheral data size: 01 = 16bits
		pSPIHandle->pTxDMAStream->CR |= (0x01 << DMA_SxCR_PSIZE_Pos);
	}
	
	// Memory data size: 00 = 8bits
	pSPIHandle->pTxDMAStream->CR &= ~(0x03 << DMA_SxCR_MSIZE_Pos);
	// Check DFF bit in CR1
	if (pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos))
	{
		// Memory data size: 01 = 16bits
		pSPIHandle->pTxDMAStream->CR |= (0x01 << DMA_SxCR_MSIZE_Pos);
	}
	
	// Disable peripheral increment mode
	pSPIHandle->pTxDMAStream->CR &= ~(1 << DMA_SxCR_PINC_Pos);
	
	// Enable memory increment mode
	pSPIHandle->pTxDMAStream->CR |= (1 << DMA_SxCR_MINC_Pos);
	
	// DMA Stream Selection 
	/*
	- SPI1_RX: DMA2_Stream2_Channel3
	- SPI1_TX: DMA2_Stream3_Channel3
	- SPI2_RX: DMA1_Stream3_Channel0
	- SPI2_TX: DMA1_Stream4_Channel0
	- SPI3_RX: DMA1_Stream2_Channel0
	- SPI3_TX: DMA1_Stream7_Channel0
	*/
	if (pSPIHandle->pSPIx == SPI1)
	{
		// SPI1_RX
		pSPIHandle->pRxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		pSPIHandle->pRxDMAStream->CR |= (0x03 << DMA_SxCR_CHSEL_Pos);
		
		// SPI1_TX
		pSPIHandle->pTxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		pSPIHandle->pTxDMAStream->CR |= (0x03 << DMA_SxCR_CHSEL_Pos);
	}
	else if (pSPIHandle->pSPIx == SPI2)
	{
		// SPI2_RX
		pSPIHandle->pRxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		
		// SPI2_TX
		pSPIHandle->pTxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
	}
	else
	{
		// SPI3_RX
		pSPIHandle->pRxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
		
		// SPI3_TX
		pSPIHandle->pTxDMAStream->CR &= ~(0x07 << DMA_SxCR_CHSEL_Pos);
	}
}

/**
 * @brief  				- De-initializes the SPI peripheral and its associated DMA streams.
 * @param  pSPIHandle  	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @retval None
 */
void SPI_DeInit(SPI_Handle_t *pSPIHandle)
{
	// Disable SPI
	pSPIHandle->pSPIx->CR1 &= ~(1 << SPI_CR1_SPE_Pos);
	
	// Disbale DMA mode
	uint8_t temp1 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_TXDMAEN_Pos);
	uint8_t temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_RXDMAEN_Pos);
	if (temp1 && temp2)
	{
		pSPIHandle->pRxDMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
		pSPIHandle->pTxDMAStream->CR &= ~(1 << DMA_SxCR_EN_Pos);	
	}
}

/**
 * @brief  Configures the Internal Slave Select (SSI) bit.
 * @param  pSPIHandle: Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  EnorDi: ENABLE or DISABLE.
 * @retval None
 */
void SPI_SSI_Config(SPI_Handle_t *pSPIHandle, uint8_t EnorDi)
{
	if (EnorDi == ENABLE)
	{
		pSPIHandle->pSPIx->CR1 |=  (1 << SPI_CR1_SSI_Pos); 	// enable SSI bit
	}
	else
	{
		pSPIHandle->pSPIx->CR1 &= ~(1 << SPI_CR1_SSI_Pos); 	// disable SSI bit
	}
}

/**
 * @brief  				- Configures the SS Output Enable (SSOE) bit.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  EnorDi		- ENABLE or DISABLE.
 * @retval None
 */
void SPI_SSOE_Config(SPI_Handle_t *pSPIHandle, uint8_t EnorDi)
{
	if (EnorDi == ENABLE)
	{
		pSPIHandle->pSPIx->CR2 |=  (1 << SPI_CR2_SSOE_Pos); // enable SSOE bit
	}
	else
	{
		pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_SSOE_Pos); // disable SSOE bit
	}
}

/**
 * @brief  				- Transmits an amount of data in blocking mode (Polling).
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  pTxBuffer	- Pointer to data buffer to be transmitted.
 * @param  len			- Amount of data to be sent.
 * @retval None
 */
void SPI_Send_Data(SPI_Handle_t *pSPIHandle, uint8_t* pTxBuffer, uint32_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
	
	while(len > 0)
	{
		//1. wait until TXE is set
		while ((pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE_Pos)) == 0);
		
		//2. check DFF bit in CR1
		if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos)) && len >= 2)
		{
			//16-bit DFF
			//1. load the data in to the DR
			pSPIHandle->pSPIx->DR = *((uint16_t*)pTxBuffer);
			len -= 2;
			pTxBuffer += 2;
		}
		else
		{
			//8-bit DFF
			pSPIHandle->pSPIx->DR = *pTxBuffer;
			len--;
			pTxBuffer++;
		}
	}
	
	// Wait until TXE is set to ensure the last byte is written to the shift register
	while ((pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE_Pos)) == 0);
	
	// Wait until BSY is clear to ensure the SPI communication is fully complete
	while (pSPIHandle->pSPIx->SR & (1 << SPI_SR_BSY_Pos));
	
	// Clear the OVR flag by doing a dummy read of DR and SR
	uint8_t temp = pSPIHandle->pSPIx->DR;
	temp = pSPIHandle->pSPIx->SR;
	(void)temp;
}

/**
 * @brief  				- Receives an amount of data in blocking mode (Polling).
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  pRxBuffer	- Pointer to data buffer to store the received data.
 * @param  len			- Amount of data to be received.
 * @retval None
 */
void SPI_Receive_Data(SPI_Handle_t *pSPIHandle, uint8_t* pRxBuffer, uint8_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
		
	while(len > 0)
	{
		// In Master mode (and not in Receive-only Simplex), we MUST generate the clock 
		// by writing dummy data to DR before we can receive data
		if ((pSPIHandle->SPI_Config.SPI_DeviceMode == SPI_MODE_MASTER) && 
		    (pSPIHandle->SPI_Config.SPI_BusConfig != SPI_BUS_CONFIG_SIMPLEX_ONLY))
		{
			// Wait until TXE is set before writing dummy byte
			while ((pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE_Pos)) == 0);
			
			if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos)) && len >= 2)
			{
				pSPIHandle->pSPIx->DR = 0xFFFF;
			}
			else
			{
				pSPIHandle->pSPIx->DR = 0xFF;
			}
		}
		
		// 1. Wait until bit RXNE = 1 (i.e: Shift Register has thrown the data into RX buffer)
		while ((pSPIHandle->pSPIx->SR & (1 << SPI_SR_RXNE_Pos)) == 0);

		// 2. Check the DFF bit in CR1
		if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos)) && len >= 2)
		{
			// 16-bit DFF
			// 1. load the data from SPI_DR
			*((uint16_t*)pRxBuffer) = pSPIHandle->pSPIx->DR;
			len -= 2;
			pRxBuffer += 2;
		}
		else
		{
			// 8-bit DFF
			*pRxBuffer = pSPIHandle->pSPIx->DR;
			len--;
			pRxBuffer++;
		}
	}
}

/**
 * @brief  				- Transmits an amount of data in non-blocking mode using Interrupt.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  pTxBuffer	- Pointer to data buffer to be transmitted.
 * @param  len			- Amount of data to be sent.
 * @retval None
 */
void SPI_Send_Data_IT(SPI_Handle_t *pSPIHandle, uint8_t* pTxBuffer, uint32_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
	
	if (pSPIHandle->TxState != SPI_STATE_BUSY)
	{	
		// 1. Save the Tx buffer address and len information
		pSPIHandle->pTxBuffer = pTxBuffer;
		pSPIHandle->TxLen = len;

		// 2. Mark the SPI state as busy in transmission so that
		//	  no other code can take over same SPI peripheral until transmission is over
		pSPIHandle->TxState = SPI_STATE_BUSY;

		// 3. Enable the TXEIE control bit to get interrupt whenever TXE flag is set in SR and SPI Error Interrupt Bit
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_TXEIE_Pos) | (1 << SPI_CR2_ERRIE_Pos);
	}
}

/**
 * @brief 				- Receives an amount of data in non-blocking mode using Interrupt.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  pRxBuffer	- Pointer to data buffer to store the received data.
 * @param  len			- Amount of data to be received.
 * @retval None
 */
void SPI_Receive_Data_IT(SPI_Handle_t *pSPIHandle, uint8_t* pRxBuffer, uint8_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
	
	if (pSPIHandle->RxState != SPI_STATE_BUSY)
	{
		// If SPE bit = 0, we must set this SPE bit again.
		if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
		{
			pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
		}
		
		// 1. Save the Rx buffer address and len information
		pSPIHandle->pRxBuffer = pRxBuffer;
		pSPIHandle->RxLen = len;

		// 2. Mark the SPI state as busy in transmission so that
		//	  no other code can take over same SPI peripheral until transmission is over
		pSPIHandle->RxState = SPI_STATE_BUSY;

		// 3. Enable the RXNEIE control bit to get interrupt whenever RXNE flag is set in SR and SPI Error Interrupt Bit
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_RXNEIE_Pos) | (1 << SPI_CR2_ERRIE_Pos);
	}
}

/**
 * @brief  				- Transmits an amount of data in non-blocking mode using DMA.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  buffer		- Pointer to data buffer to be transmitted.
 * @param  len			- Amount of data to be sent.
 * @retval None
 */
void SPI_Send_Data_DMA(SPI_Handle_t *pSPIHandle, uint8_t* buffer, uint32_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
	
	if (pSPIHandle->TxState != SPI_STATE_BUSY)
	{	
		pSPIHandle->TxState = SPI_STATE_BUSY;	
		pSPIHandle->TxLen = len;
		pSPIHandle->pTxBuffer = buffer;
		
		// Transfer direction: to peripheral
		pSPIHandle->pTxDMAStream->CR &= ~(0x03 << DMA_SxCR_DIR_Pos);
		pSPIHandle->pTxDMAStream->CR |= (0x01 << DMA_SxCR_DIR_Pos);
		
		// Number of data to transfer 
		pSPIHandle->pTxDMAStream->NDTR = len;
		
		// Peripheral address 
		pSPIHandle->pTxDMAStream->PAR = (uint32_t)&(pSPIHandle->pSPIx->DR);
		
		// Receive buffer address 
		pSPIHandle->pTxDMAStream->M0AR = (uint32_t)pSPIHandle->pTxBuffer;
		
		// Enable interrupt
		pSPIHandle->pTxDMAStream->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
		
		// Enable the SPI Error Interrupt Bit
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_ERRIE_Pos);
		
		// Enable DMA1 Stream 4
		pSPIHandle->pTxDMAStream->CR |= (1 << DMA_SxCR_EN_Pos);
		
		// Tx buffer DMA enable
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_TXDMAEN_Pos);
	}
}

/**
 * @brief  				- Receives an amount of data in non-blocking mode using DMA.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  buffer		- Pointer to data buffer to store the received data.
 * @param  len			- Amount of data to be received.
 * @retval None
 */
void SPI_Receive_Data_DMA(SPI_Handle_t *pSPIHandle, uint8_t* buffer, uint32_t len)
{
	// If SPE bit = 0, we must set this SPE bit again.
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_SPE_Pos)) == 0)
	{
		pSPIHandle->pSPIx->CR1 |= (1 << SPI_CR1_SPE_Pos);
	}
	
	// Check whether OVR flag is set and clear it
	if (pSPIHandle->pSPIx->SR & (1 << SPI_SR_OVR_Pos))
	{
		uint8_t temp;
		temp = pSPIHandle->pSPIx->DR;
		temp = pSPIHandle->pSPIx->SR;
		(void)temp;
	}
	
	if (pSPIHandle->RxState != SPI_STATE_BUSY)
	{	
		pSPIHandle->RxState = SPI_STATE_BUSY;	
		pSPIHandle->RxLen = len;
		pSPIHandle->pRxBuffer = buffer;
		
		// Transfer direction: to memory
		pSPIHandle->pRxDMAStream->CR &= ~(0x03 << DMA_SxCR_DIR_Pos);
		
		// Number of data to transfer 
		pSPIHandle->pRxDMAStream->NDTR = len;
		
		// Peripheral address 
		pSPIHandle->pRxDMAStream->PAR = (uint32_t)&(pSPIHandle->pSPIx->DR);
		
		// Receive buffer address 
		pSPIHandle->pRxDMAStream->M0AR = (uint32_t)pSPIHandle->pRxBuffer;
		
		// Enable interrupt
		pSPIHandle->pRxDMAStream->CR |= (1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos);
		
		// Enable DMA1 Stream 3
		pSPIHandle->pRxDMAStream->CR |= (1 << DMA_SxCR_EN_Pos);
		
		// Enable the SPI Error Interrupt Bit
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_ERRIE_Pos);
		
		// Rx buffer DMA enable
		pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_RXDMAEN_Pos);
	}
}

/**
 * @brief  				- Returns the state of the SPI communication.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @param  mode			- SPI_TX_MODE or SPI_RX_MODE to query the respective state.
 * @retval SPI state 	- SPI_STATE_IDLE or SPI_STATE_BUSY.
 */
uint8_t SPI_Get_State(SPI_Handle_t *pSPIHandle, uint8_t mode)
{
	if (mode == SPI_TX_MODE)
	{
		return pSPIHandle->TxState;
	}
	else
	{
		return pSPIHandle->RxState;
	}
}

/**
 * @brief  				- Handles SPI interrupt request (for non-blocking IT mode).
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @retval None
 */
void SPI_IRQHandling(SPI_Handle_t* pSPIHandle)
{
	uint8_t temp1, temp2;

	/*******************************TXE Flag***************************/
	// First lets check for TXE
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE_Pos);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_TXEIE_Pos);

	if (temp1 && temp2)
	{
		// handle TXE
		spi_txe_interrupt_handle(pSPIHandle);
	}

	/*******************************RXNE Flag***************************/
	// Lets check for RXNE
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_RXNE_Pos);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_RXNEIE_Pos);

	if (temp1 && temp2)
	{
		// handle RXNE
		spi_rxne_interrupt_handle(pSPIHandle);
	}
	
	/*******************************OVR Flag***************************/
	// Check for OVR flag
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_OVR_Pos);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_ERRIE_Pos);

	if (temp1 && temp2)
	{
		// handle TXE
		spi_ovr_interrupt_handle(pSPIHandle);
	}
}

/**
 * @brief  				- Handles DMA interrupt request for SPI communication.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure that contains the configuration information for the specified SPI module.
 * @retval None
 */
void SPI_DMA_IRQHandling(SPI_Handle_t* pSPIHandle)
{
	if (pSPIHandle->pSPIx == SPI1)
	{
		// SPI1_TX: DMA2_Stream3, SPI1_RX: DMA2_Stream2
		spi_dma_process_interrupt(pSPIHandle, DMA2, pSPIHandle->pTxDMAStream, 3, SPI_TX_MODE);
		spi_dma_process_interrupt(pSPIHandle, DMA2, pSPIHandle->pRxDMAStream, 2, SPI_RX_MODE);
	}
	else if (pSPIHandle->pSPIx == SPI2)
	{
		// SPI2_TX: DMA1_Stream4, SPI2_RX: DMA1_Stream3
		spi_dma_process_interrupt(pSPIHandle, DMA1, pSPIHandle->pTxDMAStream, 4, SPI_TX_MODE);
		spi_dma_process_interrupt(pSPIHandle, DMA1, pSPIHandle->pRxDMAStream, 3, SPI_RX_MODE);
	}
	else if (pSPIHandle->pSPIx == SPI3)
	{
		// SPI3_TX: DMA1_Stream7, SPI3_RX: DMA1_Stream2
		spi_dma_process_interrupt(pSPIHandle, DMA1, pSPIHandle->pTxDMAStream, 7, SPI_TX_MODE);
		spi_dma_process_interrupt(pSPIHandle, DMA1, pSPIHandle->pRxDMAStream, 2, SPI_RX_MODE);
	}
}

static void spi_txe_interrupt_handle(SPI_Handle_t* pSPIHandle)
{
	// check DFF bit in CR1
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos)) && pSPIHandle->TxLen >= 2)
	{
		//16-bit DFF
		//1. load the data in to the DR
		pSPIHandle->pSPIx->DR = *((uint16_t*)pSPIHandle->pTxBuffer);
		pSPIHandle->TxLen -= 2;
		pSPIHandle->pTxBuffer += 2;
	}
	else
	{
		//8-bit DFF
		pSPIHandle->pSPIx->DR = *pSPIHandle->pTxBuffer;
		pSPIHandle->TxLen -= 1;
		pSPIHandle->pTxBuffer += 1;
	}

	if (pSPIHandle->TxLen == 0)
	{
		// Txlen is zero, so close the spi transmission and inform the applicaton
		// that TX is over.
		// this prevents interrupts from setting up of TXE flag
		pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_TXEIE_Pos);
		pSPIHandle->pTxBuffer = NULL;
		pSPIHandle->TxLen = 0;
		pSPIHandle->TxState = SPI_STATE_IDLE;
		
		// Clear the OVR flag by doing a dummy read of DR and SR ONLY if RX is not ongoing
		if (pSPIHandle->RxState != SPI_STATE_BUSY)
		{
			uint8_t temp = pSPIHandle->pSPIx->DR;
			temp = pSPIHandle->pSPIx->SR;
			(void)temp;
		}
	}
}

static void spi_rxne_interrupt_handle(SPI_Handle_t* pSPIHandle)
{
	// check DFF bit in CR1
	if ((pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF_Pos)) && pSPIHandle->RxLen >= 2)
	{
		//16-bit DFF
		//1. load the data in to the DR
		*((uint16_t*)pSPIHandle->pRxBuffer)= (uint16_t) pSPIHandle->pSPIx->DR;
		pSPIHandle->RxLen -= 2;
		pSPIHandle->pRxBuffer += 2;
	}
	else
	{
		//8-bit DFF
		*(pSPIHandle->pRxBuffer)= (uint8_t) pSPIHandle->pSPIx->DR;
		pSPIHandle->RxLen -= 1;
		pSPIHandle->pRxBuffer += 1;
	}

	if (pSPIHandle->RxLen == 0)
	{
		// Rxlen is zero, so close the spi transmission and inform the applicaton
		// that RX is over.
		// this prevents interrupts from setting up of rXE flag
		pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_RXNEIE_Pos);
		pSPIHandle->pRxBuffer = NULL;
		pSPIHandle->RxLen = 0;
		pSPIHandle->RxState = SPI_STATE_IDLE;
	}
}

static void spi_ovr_interrupt_handle(SPI_Handle_t* pSPIHandle)
{
	uint8_t temp;
	// Clear the ovr flag
	temp = pSPIHandle->pSPIx->DR;
	temp = pSPIHandle->pSPIx->SR;
	(void)temp;
	
	// If OVR bit is set in Rx mode, we reset the state
	if (pSPIHandle->RxState == SPI_STATE_BUSY)
	{	
		// Reset the state
		pSPIHandle->RxState = SPI_STATE_IDLE;
	}
}

/**
 * @brief  				- Helper function to process DMA interrupts for SPI transmission and reception.
 * @param  pSPIHandle	- Pointer to a SPI_Handle_t structure.
 * @param  pDMA			- Pointer to the DMA peripheral (DMA1 or DMA2).
 * @param  pStream		- Pointer to the DMA Stream.
 * @param  stream_idx	- Index of the DMA Stream (0 to 7).
 * @param  mode			- SPI_TX_MODE or SPI_RX_MODE.
 * @retval None
 */
static void spi_dma_process_interrupt(SPI_Handle_t* pSPIHandle, DMA_TypeDef* pDMA, DMA_Stream_TypeDef* pStream, uint8_t stream_idx, uint8_t mode)
{
	volatile uint32_t* pISR;
	volatile uint32_t* pIFCR;
	
	// Determine LISR/HISR or LIFCR/HIFCR based on stream index
	if (stream_idx < 4)
	{
		pISR = &pDMA->LISR;
		pIFCR = &pDMA->LIFCR;
	}
	else
	{
		pISR = &pDMA->HISR;
		pIFCR = &pDMA->HIFCR;
	}
	
	// Determine bit shift based on stream index
	uint8_t shift = 0;
	switch(stream_idx % 4)
	{
		case 0: 
			shift = 0; 
			break;
		case 1: 
			shift = 6; 
			break;
		case 2: 
			shift = 16; 
			break;
		case 3: 
			shift = 22; 
			break;
	}
	
	uint32_t tc_mask = 1 << (shift + 5);
	uint32_t ht_mask = 1 << (shift + 4);
	uint32_t te_mask = 1 << (shift + 3);
	
	// 1. Check TCIE (Transfer Complete Interrupt)
	if ((*pISR & tc_mask) && (pStream->CR & (1 << DMA_SxCR_TCIE_Pos)))
	{
		if (mode == SPI_TX_MODE)
		{
			// Wait until TXE=1 and BSY=0 before disabling SPI or closing transmission
			while ((pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE_Pos)) == 0);
			while (pSPIHandle->pSPIx->SR & (1 << SPI_SR_BSY_Pos));
			pSPIHandle->TxState = SPI_STATE_IDLE;
			
			// Clear the OVR flag by doing a dummy read of DR and SR ONLY if RX is not ongoing
			if (pSPIHandle->RxState != SPI_STATE_BUSY)
			{
				uint8_t temp = pSPIHandle->pSPIx->DR;
				temp = pSPIHandle->pSPIx->SR;
				(void)temp;
			}
			// Disable TX DMA request
			pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_TXDMAEN_Pos);
		}
		else
		{
			pSPIHandle->RxState = SPI_STATE_IDLE;
			// Disable RX DMA request
			pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_RXDMAEN_Pos);
		}
		
		// Clear flag
		*pIFCR |= tc_mask; 
		pStream->CR &= ~((1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos));		
		pStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
	}
	
	// 2. Check HTIE (Half Transfer Interrupt)
	if ((*pISR & ht_mask) && (pStream->CR & (1 << DMA_SxCR_HTIE_Pos)))
	{
		// Clear flag
		*pIFCR |= ht_mask; 
	}
	
	// 3. Check TEIE (Transfer Error Interrupt)
	if ((*pISR & te_mask) && (pStream->CR & (1 << DMA_SxCR_TEIE_Pos)))
	{
		// Clear flag
		*pIFCR |= te_mask; 
		pStream->CR &= ~((1 << DMA_SxCR_TEIE_Pos) | (1 << DMA_SxCR_HTIE_Pos) | (1 << DMA_SxCR_TCIE_Pos));		
		pStream->CR &= ~(1 << DMA_SxCR_EN_Pos);
		
		if ((mode == SPI_TX_MODE) && (pSPIHandle->TxState == SPI_STATE_BUSY)) 
		{
			pSPIHandle->TxState = SPI_STATE_IDLE;
		}
		if ((mode == SPI_RX_MODE) && (pSPIHandle->RxState == SPI_STATE_BUSY)) 
		{
			pSPIHandle->RxState = SPI_STATE_IDLE;
		}
	}
}