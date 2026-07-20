#ifndef INC_STM32F407XXX_I2C_DRIVER_H_
#define INC_STM32F407XXX_I2C_DRIVER_H_

#include "stm32f407xx.h"

/*
 * Configuration structure for I2Cx peripheral
 */
typedef struct 
{
	uint32_t I2C_SCLSpeed;			/* Specifies the clock frequency */
	uint32_t I2C_FMDutyCycle;		/* Specifies the I²C fast mode duty cycle. */
	uint8_t I2C_AckControl;			/* Specifies the Acknowledge enable	*/
	uint32_t I2C_DeviceAddr;		/* Specifies the device own address. */
	uint32_t I2C_AddrMode;			/* Specifies if 7-bit or 10-bit addressing mode is selected. */
	uint32_t I2C_NoStretchMode;		/* Specifies if nostretch mode is selected. */
} I2C_Config_t;

/*
 * Handle structure for I2Cx peripheral
 */
typedef struct
{
	I2C_RegDef_t *pI2Cx;			
	I2C_Config_t I2C_Config;
	uint8_t *pTxBuffer;				/* Store the app. Tx buffer address */
	uint8_t* pRxBuffer;				/* Store the app. Rx buffer address */
	uint32_t TxLen;					/* Store Tx Len */
	uint32_t RxLen;					/* Store Rx Len */
	uint8_t TxState;				/* Store Tx state */
	uint8_t RxState					/* Store Rx state */
	uint8_t devAddr;				/* Store the slave/ device address */
	uint32_t RxSize;				/* Store Rx size */
	uint8_t stopEnable;				/* Store the stop value*/
} I2C_Handle_t;

/*
 * I2C_SCLSpeed
 */
#define I2C_SCL_SPEED_SM			100000
#define I2C_SCL_SPEED_FM4K			400000
#define I2C_SCL_SPEED_FM2K			200000

/*
 * I2C_DeviceMode
 */
#define I2C_MODE_MASTER				1
#define I2C_MODE_SLAVE				0

/*
 * I2C_FMDUTYCYCLE
 */
#define I2C_FM_DUTY_2				0
#define I2C_FM_DUTY_16_9			1

/*
 * I2C_AckControl
 */
#define	I2C_ACK_ENABLE				1
#define I2C_ACK_DISABLE				0

/*
 * I2C_AddrMode
 */
#define I2C_ADDRESS_MODE_7_BITS			0
#define I2C_ADDRESS_MODE_10_BITS		1

/*
 * I2C_NoStretchMode
 */
#define I2C_NOSTRETCH_ENABLE				0
#define I2C_NOSTRETCH_DISABLE				1

/*
 * I2C stop generation
 */
#define I2C_STOP_ENABLE				ENABLE
#define I2C_STOP_DISABLE			DISABLE

/*
 * I2C state 
 */
#define I2C_STATE_IDLE		0
#define I2C_STATE_BUSY		1
#define I2C_STATE_ERROR		2

#define I2C_READY			0
#define I2C_BUSY_IN_RX		1
#define I2C_BUSY_IN_TX		2

#define I2C_RX_MODE			0
#define I2C_TX_MODE			1

/*
 * I2C Event Interrupt Marcos
 */
#define I2C_EV_RX_CMPLT		0
#define I2C_EV_TX_CMPLT		1
#define I2C_EV_STOP			2
#define I2C_EV_DATA_RQ		3
#define I2C_EV_DATA_RCV		4

/*
 * I2C Error Interrupt Marcos
 */
#define I2C_ER_BERR			5
#define I2C_ER_ARLO			6
#define I2C_ER_AF			7
#define I2C_ER_OVR			8
#define I2C_ER_TIMEOUT		9

/*
 * The number of bytes per page in EEPROM 24C64
 */
#define I2C_EEPROM_32_BYTES_PER_PAGE  	32
#define I2C_EEPROM_64_BYTES_PER_PAGE	64

/***************************************************************************************
 *						APIs support by this driver
 *		For more information about the APIs check the function definitions
 ***************************************************************************************/

/*	
 * Peripheral clock	
 */
void I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi);

/*	
 * Init and De-init	
 */
void I2C_Init(I2C_Handle_t *pI2CHandle);
void I2C_DMA_Init(I2C_Handle_t *pI2CHandle);
void I2C_DeInit(I2C_Handle_t *pI2CHandle);

/*
 *
 */
void I2C_ManageAck(I2C_RegDef_t* pI2Cx, uint8_t EnorDi);
void I2C_GenerateStartCondition(I2C_RegDef_t* pI2Cx);
void I2C_GenerateStopCondition(I2C_RegDef_t* pI2Cx);
void I2C_CloseSendData(I2C_Handle_t* pI2CHandle);
void I2C_CloseReceiveData(I2C_Handle_t* pI2CHandle);

void I2C_EnableDisableCallBackEvents(I2C_Handle_t* pI2CHandle, uint8_t EnorDi);

/*
 * IRQ Configurattion and ISR handling
 */
void I2C_EV_IRQHandling(I2C_Handle_t* pI2CHandle);
void I2C_ER_IRQHandling(I2C_Handle_t* pI2CHandle);
void I2C_DMA_IRQHandling(I2C_Handle_t* pI2CHandle);

/*
 * Data send and receive
 */
void I2C_Master_Send_Data(I2C_Handle_t* pI2CHandle, uint8_t* pTxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);
void I2C_Master_Receive_Data(I2C_Handle_t* pI2CHandle, uint8_t* pRxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);
uint8_t I2C_Master_Send_Data_IT(I2C_Handle_t* pI2CHandle, uint8_t* pTxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);
uint8_t I2C_Master_Receive_Data_IT(I2C_Handle_t* pI2CHandle, uint8_t* pRxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);
uint8_t I2C_Master_Send_Data_DMA(I2C_Handle_t* pI2CHandle, uint8_t* pTxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);
uint8_t I2C_Master_Receive_Data_DMA(I2C_Handle_t* pI2CHandle, uint8_t* pRxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable);

uint8_t I2C_Get_State(I2C_Handle_t* pI2CHandle, uint8_t mode);

void I2C_Slave_Send_Data(I2C_RegDef_t* pI2C, uint8_t data);
uint8_t I2C_Slave_Receive_Data(I2C_RegDef_t* pI2C);

/*
 * Other peripheral Control APIs
 */
uint8_t I2C_GetFlagStatus(I2C_RegDef_t* pI2Cx, uint32_t FlagName);

#endif