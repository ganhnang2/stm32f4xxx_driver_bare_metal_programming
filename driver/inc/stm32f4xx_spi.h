/*
 * @file 					- stm32f4xx_spi.h
 * @author 					- Nguyen Hai Nam
 * @brief 					- Header file for STM32F4xx SPI driver.
 *
 * @note
 * 1. This driver supports SPI full-duplex communication using Polling, Interrupt, and DMA modes.
 * 2. When using DMA, ensure that the RX DMA stream is properly configured to avoid overrun errors.
 */

#ifndef STM32F4XX_SPI_DRIVER_H_
#define STM32F4XX_SPI_DRIVER_H_

#include "stm32f407xx.h"
#include "core_cm4.h"

#define ENABLE			1
#define DISABLE 		0

/**
 * @brief Configuration structure for SPIx peripheral
 */
typedef struct
{
	uint8_t SPI_DeviceMode;
	uint8_t SPI_BusConfig;
	uint8_t SPI_SclkSpeed;
	uint8_t SPI_DFF;
	uint8_t SPI_CPOL;
	uint8_t SPI_CPHA;
	uint8_t SPI_SSM;
}SPI_Config_t;

/**
 * @brief Handle structure for SPIx peripheral
 */
typedef struct
{
	SPI_TypeDef* pSPIx;			// This hold the base address of SPIx (x: 0, 1, 2)
	SPI_Config_t SPI_Config;
	DMA_Stream_TypeDef* pTxDMAStream;
	DMA_Stream_TypeDef* pRxDMAStream;
	uint8_t *pTxBuffer;			// TxBuffer address
	uint8_t *pRxBuffer;			// RxBuffer address
	uint32_t TxLen;				// Store Tx len
	uint32_t RxLen;				// Store Rx len
	uint8_t TxState;			// Store Rx state
	uint8_t RxState;			// Store Tx state
}SPI_Handle_t;

/** @defgroup SPI_DeviceMode SPI Device Mode */
#define SPI_MODE_MASTER						1
#define SPI_MODE_SLAVE						0

/** @defgroup SPI_BusConfig SPI Bus Configuration */
#define SPI_BUS_CONFIG_FD					0
#define SPI_BUS_CONFIG_HD					1
#define SPI_BUS_CONFIG_SIMPLEX_ONLY			2

/** @defgroup SPI_SclkSpeed SPI Clock Speed */
#define SPI_SCLK_SPEED_DIV2						0
#define SPI_SCLK_SPEED_DIV4						1
#define SPI_SCLK_SPEED_DIV8						2
#define SPI_SCLK_SPEED_DIV16					3
#define SPI_SCLK_SPEED_DIV32					4
#define SPI_SCLK_SPEED_DIV64					5
#define SPI_SCLK_SPEED_DIV128					6
#define SPI_SCLK_SPEED_DIV256					7

/** @defgroup SPI_DFF SPI Data Frame Format */
#define SPI_DFF_8BITS		0
#define SPI_DFF_16BITS		1

/** @defgroup SPI_CPOL SPI Clock Polarity */
#define SPI_CPOL_HIGH		1
#define SPI_CPOL_LOW		0

/** @defgroup SPI_CPHA SPI Clock Phase */
#define SPI_CPHA_HIGH		1
#define SPI_CPHA_LOW		0

/** @defgroup SPI_SSM SPI Software Slave Management */
#define SPI_SSM_EN			ENABLE
#define SPI_SSM_DI			DISABLE

/** @defgroup SPI_Application_States SPI Application States */
#define SPI_STATE_IDLE			0
#define SPI_STATE_BUSY			1

/** @defgroup SPI_Communication_Mode SPI Communication Mode */
#define SPI_TX_MODE				0
#define SPI_RX_MODE				1

/** @defgroup SPI_Application_Events SPI Application Events */
#define SPI_EVENT_TX_CMPLT		1
#define SPI_EVENT_RX_CMPLT		2
#define SPI_EVENT_OVR_ERR		3
#define SPI_EVENT_CRC_ERR		4

/**
 * @defgroup SPI_APIs SPI Driver APIs
 * @brief    API functions for SPI driver
 * @{
 */

/** @name Initialization and De-initialization functions */
/** @{ */
void SPI_Init(SPI_Handle_t *pSPIHandle);
void SPI_DMA_Init(SPI_Handle_t *pSPIHandle);
void SPI_DeInit(SPI_Handle_t *pSPIHandle);
/** @} */

/** @name Data send and receive functions */
/** @{ */
void SPI_Send_Data(SPI_Handle_t *pSPIHandle, uint8_t* pTxBuffer, uint32_t len);
void SPI_Receive_Data(SPI_Handle_t *pSPIHandle, uint8_t* pRxBuffer, uint8_t len);

void SPI_Send_Data_IT(SPI_Handle_t *pSPIHandle, uint8_t* pTxBuffer, uint32_t len);
void SPI_Receive_Data_IT(SPI_Handle_t *pSPIHandle, uint8_t* pRxBuffer, uint8_t len);

void SPI_Send_Data_DMA(SPI_Handle_t *pSPIHandle, uint8_t* buffer, uint32_t len);
void SPI_Receive_Data_DMA(SPI_Handle_t *pSPIHandle, uint8_t* buffer, uint32_t len);

uint8_t SPI_Get_State(SPI_Handle_t *pSPIHandle, uint8_t mode);
/** @} */

/** @name IRQ handling functions */
/** @{ */
void SPI_IRQHandling(SPI_Handle_t* pHandle);
void SPI_DMA_IRQHandling(SPI_Handle_t* pHandle);
/** @} */

/** @name Other peripheral Control APIs */
/** @{ */
void SPI_SSI_Config(SPI_Handle_t *pSPIHandle, uint8_t EnorDi);
void SPI_SSOE_Config(SPI_Handle_t *pSPIHandle, uint8_t EnorDi);
/** @} */

/** @} */ // End of SPI_APIs

#endif /* INC_STM32F407XXX_SPI_DRIVER_H_ */
