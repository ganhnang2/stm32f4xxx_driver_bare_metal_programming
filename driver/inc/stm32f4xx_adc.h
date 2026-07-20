/*
 * @file 					- stm32f4xx_adc.h
 * @author 					- Nguyen Hai Nam
 * @brief 					- Header file for STM32F4xx ADC driver.
 *
 * @note
 * 1. In this driver, always map ADC1 to DMA2_Stream0, ADC2 to DMA2_Stream2, ADC3 to DMA2_Stream1 
 *    when configuring DMA controller to transfer data with ADC peripheral.
 * 2. By default, TIM3_TRGO_EVENT is used as the external trigger to request ADC conversions.
 * 3. When enabling DMA controller, continuous mode is automatically used.
 * 4. In the driver, both DMA mode and interrupt mode are implemented using the double buffer (Ping-Pong buffer) technique. 
 * 	  The user can obtain the ADC conversion status through the function ADC_Get_State() in both modes.
*/

#ifndef STM32F4XX_ADC_H_
#define STM32F4XX_ADC_H_

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"

#define MAX_NUMBER_OF_CHANNELS		16UL

/**
 * @defgroup ADC_State_Flags ADC State Flags
 * @brief    The flag state of ADC peripheral
 * @{
 */
#define ADC_STATE_IDLE        		0  					/*!< ADC Conversion is free */
#define ADC_STATE_BUSY        		1  					/*!< ADC Conversion is busy */
#define ADC_STATE_HT_READY    		2  					/*!< Only in DMA and Interrupt mode: Half Transfer Complete: Ping buffer (pBuffer[0..N-1]) is ready */
#define ADC_STATE_TC_READY			3					/*!< Only in DMA and Interrupt mode: Transfer Complete: Pong buffer (pBuffer[N..2N-1]) is ready */
/**
 * @}
 */

/**
 * @brief  						- This struct configures the channels for each ADC unit
 */
typedef struct {
	uint8_t channel;				/*!< ADC channel number */
	uint8_t rank;					/*!< ADC conversion rank */
}ADC_Channel_Config_t;

/**
 * @brief  						- This struct configures the parameters required to initialize the ADC peripheral
 */
typedef struct {
	ADC_TypeDef* ADCx;										/*!< ADC type (ADC1/ADC2/ADC3) */
	DMA_Stream_TypeDef* DMAStream;							/*!< Mapping DMA stream to ADC peripheral (ADC1,2,3) */
	volatile uint16_t* pBuffer;								/*!< This pointer holds the base memory address from which the user accesses ADC conversion data. */
	uint32_t bufferLen;										/*!< The length of user buffer */
	uint32_t currentLen;									/*!< This field indicates the index of the data currently being processed */
	uint8_t state;											/*!< 1: Busy state, 0: IDLE state */
	uint8_t scanModeEn;										/*!< Determines whether the ADC performs a sequence of multiple conversions or just a single conversion */
	uint8_t continuousModeEn;								/*!< Conversion takes place continuously if this value is set */
	uint8_t externalTrigEn;									/*!< Choose external trigger (always choose TIM3_TRGO_EVENT). If 0, user triggers ADC conversion by software */
	uint8_t DMAEn;											/*!< Enable DMA controller */
	uint8_t numberOfChannels;								/*!< The number of channels for ADC conversions */
	ADC_Channel_Config_t pConfig[MAX_NUMBER_OF_CHANNELS];	/*!< Configure the channel of ADC conversion */
}ADC_Handle_t;

/**********************************Inits*****************************************/

/**
 * @brief  						- Initializes the ADC peripheral according to the specified parameters in the ADC_Handle_t.
 *
 * @note   						- This function configures the ADC clock, resolution, scan mode, alignment, channels, and sampling time.
 *
 * @param pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC. 
 *
 * @return 						- None
 */
void ADC_Init(ADC_Handle_t* pADCHandle);

/**
 * @brief  						- Initializes the DMA peripheral for ADC data transfer.
 *
 * @note   						- Configures the DMA stream mapped to the ADC for circular buffer, memory/peripheral sizes, and interrupts.
 *
 * @param pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC. 		
 *
 * @return 						- None
 */
void ADC_DMA_Init(ADC_Handle_t* pADCHandle);		

/****************************Transfer data**************************************/

/**
 * @brief  						- Reads ADC data using polling mode.
 *
 * @note   						- This function blocks until the ADC conversion is complete for each channel.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the buffer where converted data will be stored.
 * @param  length				- Number of data elements to be transferred.
 *
 * @return 						- None
 */
void ADC_Transfer_Data(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length);


/**
 * @brief  						- Starts the ADC conversion in interrupt mode.
 *
 * @note   						- To prevent resource contention, user will implement double buffer (Ping-pong buffer) to read ADC conversion from ADC peripheral
 *								- This function must be called only once and placed before the main loop if external trigger is enabled.
 *								  Otherwise, user must call this function continuously in main loop.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the ping-pong buffer where converted data will be stored.
 * @param  length				- Number of data elements (per half buffer) to be transferred.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_IT_Start(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length);

/**
 * @brief  						- Stops the ADC conversion in interrupt mode.
 *
 * @note   						- This function disables the EOC interrupt and turns off the ADC peripheral.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_IT_Stop(ADC_Handle_t* pADCHandle);


/**
 * @brief  						- Starts ADC data exchange in DMA mode.
 *
 * @note   						- By default, Circular mode is used to enable continuous data transfer between the DMA Controller and the ADC peripheral.
 *								- This function must be called only once and placed before the main loop if external trigger is enabled.
 *								  Otherwise, user must call this function continuously in main loop.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 * @param  buffer 				- Pointer to the buffer (typically ping-pong) where DMA will store the data.
 * @param  length				- Number of data elements (half buffer size usually) for NDTR calculation.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_DMA_Start(ADC_Handle_t* pADCHandle, uint16_t* buffer, uint32_t length);

/**
 * @brief  						- Stops ADC data exchange in DMA mode.
 *
 * @note   						- This function disables DMA interrupts, disables the DMA peripheral, and turns off the ADC.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_Transfer_Data_DMA_Stop(ADC_Handle_t* pADCHandle);


/**
 * @brief  						- Gets the current state of the ADC.
 *
 * @note   						- Updates the internal state to BUSY if a data transfer was recently completed (HT or TC ready).
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- The current state of the ADC (e.g., ADC_STATE_IDLE, ADC_STATE_BUSY, ADC_STATE_HT_READY, ADC_STATE_TC_READY).
 */
uint8_t ADC_Get_State(ADC_Handle_t *pADCHandle);

/******************************Interrupt Handling******************************/

/**
 * @brief  						- Handles ADC interrupts (EOC, OVR).
 *
 * @note   						- This function reads converted data into the buffer and manages the ping-pong buffer states.
 *								- It also handles Overrun (OVR) errors by clearing the flag and restarting DMA if enabled.
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_IRQHandling(ADC_Handle_t *pADCHandle);

/**
 * @brief  						- Handles DMA interrupts for ADC data transfer.
 *
 * @note   						- This function must be called from the DMA2_StreamX_IRQHandler that corresponds
 *         						  to the ADC peripheral in use (Stream0 = ADC1, Stream1 = ADC3, Stream2 = ADC2).
 *
 * @param  pADCHandle 			- Pointer to an ADC_Handle_t structure that contains the configuration information for the specified ADC.
 *
 * @return 						- None
 */
void ADC_DMA_IRQHandling(ADC_Handle_t *pADCHandle);

#endif