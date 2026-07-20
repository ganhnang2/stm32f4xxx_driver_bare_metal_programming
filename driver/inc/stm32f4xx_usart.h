/**
 * @file stm32f4xx_usart.h
 * @author Nguyen Hai Nam
 * @brief USART Driver for STM32F4xx microcontrollers.
 *        This file contains data structure definitions, configurations, and API prototypes
 *        for interfacing with the USART (Universal Synchronous Asynchronous Receiver Transmitter) peripheral.
 * 
 * @details
 * === IMPLEMENTED FEATURES ===
 * 
 * 1. Initialization & Configuration:
 *    - USART_Init(): Configures the USART with 8 data bits, 1 stop bit, no parity, 
 *                    and supports optional Oversampling (8 or 16).
 *    - USART_Set_Baud_Rate(): Automatically calculates and configures the BRR register based on the clock frequency.
 * 
 * 2. Polling Mode (Blocking Data Transfer):
 *    - USART_Write(): Transmits a data buffer by polling the TXE flag.
 *    - USART_Read(): Receives data until a terminating character ('\r', '\n', '\0') is found by polling the RXNE flag.
 * 
 * 3. Interrupt Mode (Non-blocking Data Transfer):
 *    - USART_Write_IT(): Initiates non-blocking transmission using TXE interrupts.
 *    - USART_Read_IT(): Initiates non-blocking reception using RXNE interrupts.
 *    - USART_IRQHandling(): Central Interrupt Service Routine (ISR) to handle TX/RX interrupts.
 * 
 * 4. DMA Mode (Direct Memory Access):
 *    - USART_Write_DMA() & USART_Read_DMA(): APIs to support DMA-based transmission and reception (only implemented on USART1).
 * 
 * === USART INITIALIZATION PROCEDURE ===
 * 1. Disable USART (UE = 0 in CR1) before configuration.
 * 2. Set data length: 8-bit (M bit = 0 in CR1).
 * 3. Select Stop bits: 1 Stop bit (STOP bits = 00 in CR2).
 * 4. Configure Parity control: No parity (PCE = 0 in CR1).
 * 5. Configure Oversampling: 8 or 16 (OVER8 bit in CR1).
 * 6. Calculate Baud rate to program into the USART_BRR register:
 *    
 *                  fCK (Peripheral clock frequency)
 *    Baud rate = ----------------------------------
 *                 8 * (2 - OVER8) * USARTDIV
 * 
 *    - fCK: Typically external crystal (HSE) or system clock (e.g. 8MHz, APB Prescaler = 1).
 *    - USARTDIV: Unsigned fixed-point number coded in the USART_BRR register:
 *      + When OVER8 = 0: Fractional part is coded on 4 bits (DIV_Fraction[3:0]).
 *      + When OVER8 = 1: Fractional part is coded on 3 bits (DIV_Fraction[2:0]).
 * 
 *    Example: Configuring Baud rate = 9600 with fCK = 8MHz:
 *    - OVER8 = 0:
 *      USARTDIV = 8MHz / (16 * 9600) = 52.0833
 *      DIV_Mantissa = 52 = 0x034
 *      DIV_Fraction = 0.0833 * 16 = 1.33 ≈ 1 = 0x1
 *    - OVER8 = 1:
 *      USARTDIV = 8MHz / (8 * 9600) = 104.1667
 *      DIV_Mantissa = 104 = 0x068
 *      DIV_Fraction = 0.1667 * 8 = 1.33 ≈ 1 = 0x1
 * 
 * 7. Configure DMA (if used): Enable DMA request in CR3 (only implemented on USART1).
 * 8. Enable Transmitter (TE) and Receiver (RE) in CR1.
 * 9. Enable USART (UE = 1 in CR1).
 */
#ifndef STM32F4XX_USART_H_
#define STM32F4XX_USART_H_

#include "stm32f407xx.h"
#include "core_cm4.h"

/**
 * @defgroup USART_State_Flags USART State Flags
 * @brief    The flag state of USART peripheral
 * @{
 */
#define USART_STATE_IDLE        		0  					/*!< USART is free */
#define USART_STATE_BUSY        		1  					/*!< USART is busy */
/**
 * @}
 */
 
#define USART_TX_MODE					0
#define USART_RX_MODE					1

/**
 * @brief  						- USART Handle Structure definition
 */
typedef struct {
	USART_TypeDef* USARTx;					/*!< Pointer to USART registers base address */
	uint8_t* pTxBuffer;						/*!< Pointer to TX buffer */
	uint8_t* pRxBuffer;						/*!< Pointer to RX buffer */
	uint32_t TxLen;							/*!< Length of data to be transmitted */
	uint32_t RxLen;							/*!< Length of data to be received */
	uint8_t TxState;						/*!< Current TX state */
	uint8_t RxState;						/*!< Current RX state */
	struct {
		uint32_t baudrate;					/*!< Baud rate configuration */
		uint32_t frequency;					/*!< Clock frequency */
		uint8_t oversampling8;				/*!< Oversampling mode (8 or 16) */
	} config;								/*!< USART configuration structure */
}USART_Handle_t;

/**********************************Inits*****************************************/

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
void USART_Set_Baud_Rate(USART_Handle_t* pUSARTHandle, uint32_t baudrate);

/**
 * @brief  						- Initialize the USART peripheral.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART_Init(USART_Handle_t* pUSARTHandle);

/**
 * @brief  						- Configure DMA mode only for USART1.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART1_DMA_Init(USART_Handle_t* pUSARTHandle);

/****************************Transfer data**************************************/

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
void USART_Write(USART_TypeDef *USARTx, uint8_t *buffer, uint32_t nBytes);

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
void USART_Read(USART_TypeDef *USARTx, uint8_t *buffer, uint32_t nBytes);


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
void USART_Write_IT(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes);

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
void USART_Read_IT(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes);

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
void USART_Write_DMA(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes);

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
void USART_Read_DMA(USART_Handle_t *pUSARTHandle, uint8_t *buffer, uint32_t nBytes);

/**
 * @brief  						- Get the state of USART conversion.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 * @param  mode					- Tx/Rx mode (e.g., USART_TX_MODE, USART_RX_MODE)
 *
 * @return 						- The current state of the USART (e.g., USART_STATE_IDLE, USART_STATE_BUSY)
 */
uint8_t USART_Get_State(USART_Handle_t *pUSARTHandle, uint8_t mode);

/******************************Interrupt Handling******************************/

/**
 * @brief  						- Interrupt handling for USART TX/RX.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART_IRQHandling(USART_Handle_t *pUSARTHandle);

/**
 * @brief  						- Interrupt handling for USART1 DMA.
 *
 * @note   						- None.
 *
 * @param  pUSARTHandle 		- Pointer to a USART_Handle_t structure that contains the configuration information for the specified USART.
 *
 * @return 						- None
 */
void USART1_DMA_IRQHandling(USART_Handle_t *pUSARTHandle);

#endif