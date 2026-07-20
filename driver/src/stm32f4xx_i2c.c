/*
*/
#include "stm32f407xxx_i2c_driver.h"
#include <stddef.h>

static void I2C_ClearAddrFlag(I2C_Handle_t* pI2CHandle);
static void I2C_ExecuteAddressPhaseWrite(I2C_Handle_t* pI2CHandle, uint32_t slaveAddr);
static void I2C_ExecuteAddressPhaseRead(I2C_Handle_t* pI2CHandle, uint32_t slaveAddr);
static void I2C_MasterHandleTXEInterrupt(I2C_Handle_t* pI2CHandle);
static void I2C_MasterHandleRXNEInterrupt(I2C_Handle_t* pI2CHandle);

static void I2C_ClearAddrFlag(I2C_Handle_t* pI2CHandle)
{
	uint32_t dummyRead;
	
	// check for device mode
	if (pI2CHandle->pI2Cx->SR2 & (1 << 0))
	{
		// device is in master mode
		if (pI2CHandle->TxRxState == I2C_BUSY_IN_RX)
		{
			if (pI2CHandle->RxSize == 1)
			{
				// 1. Disable ACK
				I2C_ManageAck(pI2CHandle->pI2Cx, DISABLE);
				
				// 2. Clear the Address Flag
				dummyRead = pI2CHandle->pI2Cx->SR1;
				dummyRead = pI2CHandle->pI2Cx->SR2;
				(void)dummyRead;
			}
		}
		else
		{
			// Clear the Address Flag
			dummyRead = pI2CHandle->pI2Cx->SR1;
			dummyRead = pI2CHandle->pI2Cx->SR2;
			(void)dummyRead;
		}
	}
	else
	{
		// Clear the Address Flag
		dummyRead = pI2CHandle->pI2Cx->SR1;
		dummyRead = pI2CHandle->pI2Cx->SR2;
		(void)dummyRead;
	}
		
}

uint16_t AHB_Prescaler[8] = {2, 4, 8, 16, 64, 128, 256, 512};
uint16_t APB1_Prescaler[4] = {2, 4, 8, 16};

uint32_t RCC_GetPCLK1Value()
{
	uint8_t clockSrc, temp;
	
	uint16_t ahbPrescal, apb1Prescal;
	
	uint32_t systemClk;
	// 1. Check the clock source
	clockSrc = (RCC->CFGR >> 2) & 0x3;
	
	if (clockSrc == 0)
	{
		// HSI: 16MHz -> Default
		systemClk = 16000000;
	}
	else if (clockSrc == 1)
	{
		// HSE: 8MHz
		systemClk = 8000000;
	}
	else if (clockSrc == 2)
	{
		systemClk = RCC_GetPLLOutputClock();
	}
	
	// AHB Prescaler
	temp = (RCC->CFGR >> 4) & 0xF;
	if (temp < 8)
	{
		ahbPrescal = 1;
	}
	else
	{
		ahbPrescal = AHB_Prescaler[temp - 8];
	}
	
	// APB1 Prescaler
	temp = (RCC->CFGR >> 10) & 0x7;
	if (temp < 4)
	{
		apb1Prescal = 1;
	}
	else
	{
		apb1Prescal = APB1_Prescaler[temp - 4];
	}
	
	return systemClk / ahbPrescal / apb1Prescal;
	
}

void I2C_GenerateStartCondition(I2C_RegDef_t* pI2Cx)
{
	pI2Cx->CR1 |= (1 << 8);
}

void I2C_GenerateStopCondition(I2C_RegDef_t* pI2Cx)
{
	pI2Cx->CR1 |= (1 << 9);
}

void I2C_EnableDisableCallBackEvents(I2C_Handle_t* pI2CHandle, uint8_t EnorDi)
{
	if (EnorDi == ENABLE)
	{
		//Implement the code to enable ITBUFEN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 10);

		//Implement the code to enable ITEVFEN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 9);

		//Implement the code to enable ITERREN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 8);
	}
	else
	{
		//Implement the code to disable ITBUFEN Control Bit
		pI2CHandle->pI2Cx->CR2 &= ~( 1 << 10);

		//Implement the code to disable ITEVFEN Control Bit
		pI2CHandle->pI2Cx->CR2 &= ~( 1 << 9);

		//Implement the code to disable ITERREN Control Bit
		pI2CHandle->pI2Cx->CR2 &= ~( 1 << 8);
	}
}

static void I2C_ExecuteAddressPhaseWrite(I2C_Handle_t* pI2CHandle, uint32_t slaveAddr)
{
	uint8_t byteSend;
	
	// 7-bit mode
	if (pI2CHandle->I2C_Config.I2C_AddrMode == I2C_ADDRESS_MODE_7_BITS)
	{
		byteSend = (uint8_t)(slaveAddr << 1);
		byteSend &= ~(1 << 0);							// Address format = slaveAddr + bit R/W (0 - Write)
		pI2CHandle->pI2Cx->DR = byteSend;				// Send the address format to slave
	}
	// 10-bit mode: Address format = Header + 8-bit address
	else
	{
		uint8_t byteSend;
		// 1. Send the header: 11110xx0 (xx: Bit 9, 8 of slaveAddress)
		byteSend = 0xF0;
		byteSend |= ((slaveAddr >> 8) & 0x03) << 1;
		pI2CHandle->pI2Cx->DR = byteSend;
		
		// 2. Wait until the flag ADD10 = 1
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_ADD10) == FLAG_RESET);
		
		// 3. Cleared by reading the SR1 register followed by a write in the DR register of the second address byte
		byteSend = (uint8_t)(slaveAddr & 0xFF);
		uint32_t dummyRead = pI2CHandle->pI2Cx->SR1;
		(void)dummyRead;
		pI2CHandle->pI2Cx->DR = byteSend;
	}
}

static void I2C_ExecuteAddressPhaseRead(I2C_Handle_t* pI2CHandle, uint32_t slaveAddr)
{
	uint8_t byteSend;
	
	// 7-bit mode
	if (pI2CHandle->I2C_Config.I2C_AddrMode == I2C_ADDRESS_MODE_7_BITS)
	{
		byteSend = (uint8_t)(slaveAddr << 1);
		byteSend |= (1 << 0);							// Address format = slaveAddr + bit R/W (1 - Read)
		pI2CHandle->pI2Cx->DR = byteSend;				// Send the address format to slave
	}
	// 10-bit mode: Address format = Header + 8-bit address
	else
	{
		uint8_t byteSend;
		// 1. Send the header: 11110xx0 (xx: Bit 9, 8 of slaveAddress)
		byteSend = 0xF0;
		byteSend |= ((slaveAddr >> 8) & 0x03) << 1;
		pI2CHandle->pI2Cx->DR = byteSend;
		
		// 2. Wait until the flag ADD10 = 1
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_ADD10) == FLAG_RESET);
		
		// 3. Clear flag ADD10 by reading the SR1 register followed by a write in the DR register of the second address byte
		byteSend = (uint8_t)(slaveAddr & 0xFF);
		uint32_t dummyRead = pI2CHandle->pI2Cx->SR1;
		(void)dummyRead;
		pI2CHandle->pI2Cx->DR = byteSend;
		
		// 4. Confirm that address phase is completed by checking ADDR flag in SR1
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_ADDR) == FLAG_RESET);
		
		// 5. Clear the ADDR flag according to its software sequence
		// 	  NOTE: Until ADDR is cleared SCL will be stretched (pulled to LOW)
		I2C_ClearAddrFlag(pI2CHandle);
		
		// 6. Send Repeated Start 
		I2C_GenerateStartCondition(pI2CHandle->pI2Cx);
		
		// 7. Wait until bit SB = 1
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_SB) == FLAG_RESET);
		
		// 8. Send a new header to signal that STM32 is in master receiver mode (header = 11110xx1)
		byteSend = 0xF1;
		byteSend |= ((slaveAddr >> 8) & 0x03) << 1;
		pI2CHandle->pI2Cx->DR = byteSend;
	}
}

void I2C_ManageAck(I2C_RegDef_t* pI2Cx, uint8_t EnorDi)
{
	if(EnorDi == I2C_ACK_ENABLE)
	{
		// Enable the Ack
		pI2Cx->CR1 |= ( 1 << 10);
	}
	else
	{
		// Disable the ack
		pI2Cx->CR1 &= ~( 1 << 10);
	}
}

/****************************************************************
 * @fn			- I2C_PeripheralControl
 *
 * @brief		- This function enables or disables peripheral clock for the given I2C
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_PeripheralControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi)
{
	if (EnorDi == ENABLE)
	{
		pI2Cx->CR1 |=  (1 << 0); 	// enable PE bit
	}
	else
	{
		pI2Cx->CR1 &= ~(1 << 0); 	// disable PE bit
	}
}

/****************************************************************
 * @fn			- I2C_Init
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_Init(I2C_Handle_t *pI2CHandle)
{
	uint32_t tempReg = 0;
	// 1. Enable peripheral clock
	I2C_PeripheralClockControl(pI2CHandle->pI2Cx, ENABLE);
	
	// 2. ACK Control Bit
	tempReg |= pI2CHandle->I2C_Config.I2C_AckControl << 10;
	pI2CHandle->pI2Cx->CR1 = tempReg;
	
	// 3. Configure the FREQ field of CR2
	tempReg = 0;
	tempReg = RCC_GetPCLK1Value() / 1000000U;
	pI2CHandle->pI2Cx->CR2 = tempReg;
	
	// 4. Program the device own address
	tempReg = 0;
	tempReg |= (1 << 14);		// Always set bit 14 = 1 (from Reference Manual)
	if (pI2CHandle->I2C_Config.I2C_AddrMode == I2C_ADDRESS_MODE_7_BITS)
	{
		// 7-bit mode
		tempReg &= ~(1 << 15);
		tempReg |= ((uint8_t)pI2CHandle->I2C_Config.I2C_DeviceAddr << 1);
	}
	else if (pI2CHandle->I2C_Config.I2C_AddrMode == I2C_ADDRESS_MODE_10_BITS)
	{
		// 10-bit mode
		tempReg |= (1 << 15);
		tempReg |= pI2CHandle->I2C_Config.I2C_DeviceAddr & 0x3FF;
	}
	pI2CHandle->pI2Cx->OAR1 = tempReg;
	
	// 5. CCR Calculations
	uint16_t ccrValue;
	tempReg = 0;
	if (pI2CHandle->I2C_Config.I2C_SCLSpeed == I2C_SCL_SPEED_SM)	// standard mode
	{
		ccrValue = RCC_GetPCLK1Value() / (2 * pI2CHandle->I2C_Config.I2C_SCLSpeed);
	}
	else		// fast mode
	{
		tempReg |= (1 << 15);
		tempReg |= (pI2CHandle->I2C_Config.I2C_FMDutyCycle << 14);
		if (pI2CHandle->I2C_Config.I2C_FMDutyCycle == I2C_FM_DUTY_2)
		{
			// Duty mode: tlow/thigh = 2
			ccrValue = RCC_GetPCLK1Value() / (3 * pI2CHandle->I2C_Config.I2C_SCLSpeed);
		}
		else
		{
			// Duty mode: tlow/thigh = 16/9
			ccrValue = RCC_GetPCLK1Value() / (25 * pI2CHandle->I2C_Config.I2C_SCLSpeed);
		}
	}
	tempReg |= (ccrValue) & 0xFFF;
	pI2CHandle->pI2Cx->CCR = tempReg;
	
	// 6. Configure the TRISE register (Calculate t_rise)
	tempReg = 0;
	if (pI2CHandle->I2C_Config.I2C_SCLSpeed == I2C_SCL_SPEED_SM)
	{
		// Standard mode: TRISE = (PCLK1 in MHz) + 1
        tempReg = (RCC_GetPCLK1Value() / 1000000U) + 1;
	}
	else
	{
		// Fast mode: TRISE = (PCLK1 in MHz * 300 / 1000) + 1
		tempReg = ((RCC_GetPCLK1Value() / 1000000U) * 300 / 1000) + 1;
	}
	pI2CHandle->pI2Cx->TRISE = (tempReg & 0x3F);
}

/****************************************************************
 * @fn			- I2C_DeInit
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_DeInit(I2C_Handle_t *pI2CHandle)
{
	
}

uint8_t I2C_GetFlagStatus(I2C_RegDef_t* pI2Cx, uint32_t FlagName)
{
	if (pI2Cx->SR1 & FlagName)
	{
		return FLAG_SET;
	}
	return FLAG_RESET;
}

/****************************************************************
 * @fn			- I2C_Master_SendData
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_Master_Send_Data(I2C_Handle_t* pI2CHandle, uint8_t* pTxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable)
{
	// Enable the I2C peripheral if not setting bit PE = 1
	if (!(pI2CHandle->pI2Cx->CR1 & (1 << 0)))
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);
	
	// 1. Generate the START condition
	I2C_GenerateStartCondition(pI2CHandle->pI2Cx);
	
	// 2. Confirm that start generation is completed bt checking the SB flag in the SR1
	// 	 	NOTE: Until SB is cleared, SCL will be stretched (pulled to LOW)
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_SB) == FLAG_RESET);
	
	// 3. Send the address of slave with r/nw bit
	I2C_ExecuteAddressPhaseWrite(pI2CHandle, slaveAddr);
	
	// 4. Confirm that address phase is completed by checking ADDR flag in SR1
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_ADDR) == FLAG_RESET);
	
	// 5. Clear the ADDR flag according to its software sequence
	// 	  NOTE: Until ADDR is cleared SCL will be stretched (pulled to LOW)
	I2C_ClearAddrFlag(pI2CHandle);
	
	// 6. Send the data until Len becomes 0
	while (len > 0)
	{
		// Wait until TXE = 1 -> DR is empty and ready to receive data
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_TXE) == FLAG_RESET); 
		pI2CHandle->pI2Cx->DR = *pTxBuffer;
		pTxBuffer++;
		len--;
	}
	
	// 7. When len becomes zero, waiting for TXE = 1 and BTF = 1 before generating the STOP condition
	//    NOTE:
	//	  1. TXE = 1, BTF = 1 means that both DR và Shift Register is empty and next tranmission should begin
	//	  2. When BTF = 1, SCL will be stretched (pulled to LOW)
	//	  3. Bit BTF is only set by hardware when DR và Shift Register is empty
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_TXE) == FLAG_RESET);
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_BTF) == FLAG_RESET); 
	
	// 8. Generate STOP condition and master not to wait for the completion of stop condition.
	//    NOTE: Generating STOP, bit BTF is automatically clear by hardware
	if (stopEnable == ENABLE)
	{
		I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
	}
}

/****************************************************************
 * @fn			- I2C_Master_ReceiveData
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_Master_Receive_Data(I2C_Handle_t* pI2CHandle, uint8_t* pRxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable)
{
	// Enable the I2C peripheral if not setting bit PE = 1
	if (!(pI2CHandle->pI2Cx->CR1 & (1 << 0)))
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);
	
	// 1. Generate the START condition
	I2C_GenerateStartCondition(pI2CHandle->pI2Cx);
	
	// 2. Confirm that start generation is completed bt checking the SB flag in the SR1
	// 	 	NOTE: Until SB is cleared, SCL will be stretched (pulled to LOW)
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_SB) == FLAG_RESET);
	
	// 3. Send the address format to slave
	I2C_ExecuteAddressPhaseRead(pI2CHandle, slaveAddr);
	
	// 4. Confirm that address phase is completed by checking ADDR flag in SR1
	while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_ADDR) == FLAG_RESET);
	
	// 5.Implement data reception corresponding to different numbers of received bytes.
	if (len == 1)
	{
		// Clear bit ACK = 0 to generate NACK signal after receiving first byte
		pI2CHandle->pI2Cx->CR1 &= ~(1 << 10);
		
		// Clear the ADDR flag according to its software sequence
		I2C_ClearAddrFlag(pI2CHandle);
		
		// Generate STOP condition to close the communication after receiving the current byte
		if (stopEnable == ENABLE)
		{
			I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
		}
		
		// Wait until RXNE = 1
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_RXNE) == FLAG_RESET); 
		
		*pRxBuffer = pI2CHandle->pI2Cx->DR;
	}
	else if (len == 2)
	{
		// Clear bit ACK = 0 and set bit POS = 1
		pI2CHandle->pI2Cx->CR1 &= ~(1 << 10);
		pI2CHandle->pI2Cx->CR1 |= (1 << 11);
		
		// Clear the ADDR flag according to its software sequence
		I2C_ClearAddrFlag(pI2CHandle);
		
		// Wait until flag BTF = 1. At this moment, data 1 is in DR and data 2 is in Shift Register
		// NOTE: SCL stretched low until a data 1 is read
		while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_BTF) == FLAG_RESET); 
		
		// Generate STOP condition to close the communication
		if (stopEnable == ENABLE)
		{
			I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
		}
		
		// Read sequentially data 1 and 2 from Data Register
		*pRxBuffer = pI2CHandle->pI2Cx->DR;
		pRxBuffer++;
		*pRxBuffer = pI2CHandle->pI2Cx->DR;
		
		// Clear bit POS
		pI2CHandle->pI2Cx->CR1 &= ~(1 << 11);
	}
	else if (len > 2)
	{	
		// Enable ACK bit
		pI2CHandle->pI2Cx->CR1 |= (1 << 10);
		
		// Clear the ADDR flag according to its software sequence
		I2C_ClearAddrFlag(pI2CHandle);
		
		while (len > 0)
		{
			// Wait until RXNE = 1
			while (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_RXNE) == FLAG_RESET); 
			
			// After we have received the byte N - 1, clear bit ACK and generate STOP condition
			if (len == 2)
			{
				// Clear bit ACK = 0 to generate NACK signal 
				pI2CHandle->pI2Cx->CR1 &= ~(1 << 10);
			
				// Generate STOP condition to close the communication
				if (stopEnable == ENABLE)
				{
					I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
				} 
			}
			
			// Read the data from DR
			*pRxBuffer = pI2CHandle->pI2Cx->DR;
			pRxBuffer++;
			
			len--;
		}
	}
	
	// 6. Re-enable the ACK bit to operate in the next transfer.
	if(pI2CHandle->I2C_Config.I2C_AckControl == I2C_ACK_ENABLE)
    {
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);
        pI2CHandle->pI2Cx->CR1 |= (1 << 10);
    }
}

/****************************************************************
 * @fn			- I2C_Slave_SendData
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
void I2C_Slave_Send_Data(I2C_RegDef_t* pI2C, uint8_t data)
{
	pI2C->DR = data;
}

/****************************************************************
 * @fn			- I2C_Slave_ReceiveData
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
uint8_t I2C_Slave_Receive_Data(I2C_RegDef_t* pI2C)
{
	return (uint8_t)pI2C->DR;
}

/****************************************************************
 * @fn			- I2C_Master_SendData_IT
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
uint8_t I2C_Master_Send_Data_IT(I2C_Handle_t* pI2CHandle, uint8_t* pTxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable)
{
	// Enable the I2C peripheral if not setting bit PE = 1
	if (!(pI2CHandle->pI2Cx->CR1 & (1 << 0)))
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);
	
	uint8_t busystate = pI2CHandle->TxRxState;
	// Enable the I2C peripheral if not setting bit PE = 1
	if (!(pI2CHandle->pI2Cx->CR1 & (1 << 0)))
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);

	if ((busystate != I2C_BUSY_IN_TX) && (busystate != I2C_BUSY_IN_RX))
	{
		pI2CHandle->pTxBuffer = pTxBuffer;
		pI2CHandle->TxLen = len;
		pI2CHandle->TxRxState = I2C_BUSY_IN_TX;
		pI2CHandle->devAddr = slaveAddr;
		pI2CHandle->stopEnable = stopEnable;

		//Implement code to Generate START Condition
		I2C_GenerateStartCondition(pI2CHandle->pI2Cx);

		//Implement the code to enable ITBUFEN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 10);

		//Implement the code to enable ITEVFEN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 9);

		//Implement the code to enable ITERREN Control Bit
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 8);

	}

	return busystate;
}

/****************************************************************
 * @fn			- I2C_Master_ReceiveData_IT
 *
 * @brief		-
 *
 *
 * @return		- none
 *
 * @note		- none
 */
uint8_t I2C_Master_Receive_Data_IT(I2C_Handle_t* pI2CHandle, uint8_t* pRxBuffer, uint32_t len, uint32_t slaveAddr, uint8_t stopEnable)
{
	// Enable the I2C peripheral if not setting bit PE = 1
	if (!(pI2CHandle->pI2Cx->CR1 & (1 << 0)))
		I2C_PeripheralControl(pI2CHandle->pI2Cx, ENABLE);
	
	uint8_t busystate = pI2CHandle->TxRxState;

	if( (busystate != I2C_BUSY_IN_TX) && (busystate != I2C_BUSY_IN_RX))
	{
		pI2CHandle->pRxBuffer = pRxBuffer;
		pI2CHandle->RxLen = len;
		pI2CHandle->TxRxState = I2C_BUSY_IN_RX;
		pI2CHandle->RxSize = len; 	//Rxsize is used in the ISR code to manage the data reception 
		pI2CHandle->devAddr = slaveAddr;
		pI2CHandle->stopEnable = stopEnable;

		//Implement code to Generate START Condition
		I2C_GenerateStartCondition(pI2CHandle->pI2Cx);

		//Implement the code to enable ITBUFEN Control Bit
		// IFBUFEN = 1: TxE = 1 or RxNE = 1 generates Event Interrupt (whatever the state of DMAEN)
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 10);

		//Implement the code to enable ITEVFEN Control Bit
		// ITEVTEN = 1: Event interrupt enabled
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 9);

		//Implement the code to enable ITERREN Control Bit
		// ITERTEN = 1: Error interrupt enabled
		pI2CHandle->pI2Cx->CR2 |= ( 1 << 8);
	}

	return busystate;
}

static void I2C_MasterHandleTXEInterrupt(I2C_Handle_t* pI2CHandle)
{
	if (pI2CHandle->TxRxState == I2C_BUSY_IN_TX)
	{
		// TXE Flag is Set
		if (pI2CHandle->TxLen > 0)
		{
			// 1. Load the data in to DR
			pI2CHandle->pI2Cx->DR = *(pI2CHandle->pTxBuffer);
			
			// 2. Decrement the Txlen
			pI2CHandle->TxLen--;
			
			// 3. Increment the buffer address
			pI2CHandle->pTxBuffer++;
		}
	}
}

static void I2C_MasterHandleRXNEInterrupt(I2C_Handle_t* pI2CHandle)
{
	// We have to do the data reception
	if (pI2CHandle->RxSize == 1)
	{
		// Read the last data byte from DR
		*pI2CHandle->pRxBuffer = pI2CHandle->pI2Cx->DR;
		pI2CHandle->RxLen--;
	}
	
	if (pI2CHandle->RxSize > 1)
	{
		if (pI2CHandle->RxLen == 2)
		{
			// Clear ACK bit
			I2C_ManageAck(pI2CHandle->pI2Cx, DISABLE);
			
			// Generate the STOP condition
			if (pI2CHandle->stopEnable == I2C_STOP_ENABLE)
			{
					I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
			}
		}
		
		// read DR
		*pI2CHandle->pRxBuffer = pI2CHandle->pI2Cx->DR;
		pI2CHandle->pRxBuffer++;
		pI2CHandle->RxLen--;
	}
	
	if (pI2CHandle->RxLen == 0)
	{
		// Generate STOP for single byte reception (RxSize == 1)
		// Note: For RxSize > 1, STOP was already generated when RxLen == 2
		if (pI2CHandle->RxSize == 1 && pI2CHandle->stopEnable == I2C_STOP_ENABLE)
		{
			I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
		}
			
		// Close the I2C data reception and notify the application
		// 1. Close the I2C rx
		I2C_CloseReceiveData(pI2CHandle);
		
		// 2. Notify the application
		I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_RX_CMPLT);
	}
}

void I2C_CloseSendData(I2C_Handle_t* pI2CHandle)
{
	// Implement the code to disable ITBUFEN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 10);
	
	// Implement the code to disable ITETVEN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 9);
	
	// Implement the code to disable ITERREN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 8);
		
	pI2CHandle->TxRxState = I2C_READY;
	pI2CHandle->pTxBuffer = NULL;
	pI2CHandle->TxLen = 0;
}

void I2C_CloseReceiveData(I2C_Handle_t* pI2CHandle)
{
	// Implement the code to disable ITBUFEN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 10);
	
	// Implement the code to disable ITETVEN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 9);
	
	// Implement the code to disable ITERREN Control Bit
	pI2CHandle->pI2Cx->CR2 &= ~(1 << 8);
	
	pI2CHandle->TxRxState = I2C_READY;
	pI2CHandle->pRxBuffer = NULL;
	pI2CHandle->RxLen = 0;
	pI2CHandle->RxSize = 0;
	
	if (pI2CHandle->I2C_Config.I2C_AckControl == I2C_ACK_ENABLE)
	{
		I2C_ManageAck(pI2CHandle->pI2Cx, ENABLE);
	}
}


void I2C_EV_IRQHandling(I2C_Handle_t* pI2CHandle)
{
	//Interrupt handling for both master and slave mode of a device
	uint32_t temp1, temp2, temp3;
	
	temp1 = pI2CHandle->pI2Cx->CR2 & (1 << 9);			// Check the ITEVFEN Control Bit
	temp2 = pI2CHandle->pI2Cx->CR2 & (1 << 10);			// Check the ITBUFEN Control Bit
	//1. Handle For interrupt generated by SB event
	//	 Note: SB flag is only applicable in Master mode
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 0);			// Check the SB Start Bit
	
	if (temp1 && temp3)
	{
		// The interrupt is generated by SB event
		// This block will not be excuted in slave mode b/c SB bit is only applicable to master mode
		// In this block lets excuted the address phase
		if (pI2CHandle->TxRxState == I2C_BUSY_IN_TX)
		{
			I2C_ExecuteAddressPhaseWrite(pI2CHandle, pI2CHandle->devAddr);
		}
		else if (pI2CHandle->TxRxState == I2C_BUSY_IN_RX)
		{
			I2C_ExecuteAddressPhaseRead(pI2CHandle, pI2CHandle->devAddr);
		}
	}	
	
	//2. Handle For interrupt generated by ADDR event 
	//	Note : When master mode : Address is sent 
	//	When Slave mode   : Address matched with own address 
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 1);			// Check the ADDR Address Bit
	if (temp1 && temp3)
	{
		// ADDR Flag is set
		I2C_ClearAddrFlag(pI2CHandle);
	}
	
	//3. Handle For interrupt generated by BTF(Byte Transfer Finished) event  
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 2);			// Check the BTF Byte Transfer Bit
	if (temp1 && temp3)
	{
		// BTF Flag is set
		if (pI2CHandle->TxRxState == I2C_BUSY_IN_TX)
		{
			// Make sure that TXE is also set
			if (I2C_GetFlagStatus(pI2CHandle->pI2Cx, I2C_FLAG_TXE) == FLAG_SET)
			{
				// BTF, TXE = 1 -> The DR and Shift Register is both empty
				if (pI2CHandle->TxLen == 0)
				{
					// 1. Generate the STOP condition
					if (pI2CHandle->stopEnable == I2C_STOP_ENABLE)
					{
						I2C_GenerateStopCondition(pI2CHandle->pI2Cx);
					}
					
					// 2. Reset all the member elements of the handle structure
					I2C_CloseSendData(pI2CHandle);
					
					// 3. Notify the application about tranmission complete
					I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_TX_CMPLT);
				}
			}
		}
		else if (pI2CHandle->TxRxState == I2C_BUSY_IN_RX)
		{
			// BTF, RXNE = 1 -> The DR and Shift Register is both full
		}
	}
	
	//4. Handle For interrupt generated by STOPF event 
	// Note : Stop detection flag is applicable only slave mode . For master this flag will never be set
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 4);
	if (temp1 && temp3)
	{
		// STOPF Flag is Set
		// Clear the STOPF by reading SR1 following with writing to CR1
		pI2CHandle->pI2Cx->CR1 |= (0x0000);
		
		// Notify the application that STOP is detected
		I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_STOP);
	}
		
	//5. Handle For interrupt generated by TXE event
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 7);
		
	// TxE event to 1 if ITBUFEN = 1 and ITEVFEN = 1
	if (temp1 && temp2 && temp3)
	{
		// Check for device mode
		if (pI2CHandle->pI2Cx->SR2 & (1 << 0))
		{
			// master mode
			I2C_MasterHandleTXEInterrupt(pI2CHandle);
		}
		else
		{
			// slave mode
			// make sure that the slave is really in transmitter mode
			if (pI2CHandle->pI2Cx->SR2 & (1 << 2))
			{
				I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_DATA_RQ);
			}
		}
		
	}
	
	//6. Handle For interrupt generated by RXNE event 
	temp3 = pI2CHandle->pI2Cx->SR1 & (1 << 6);
	if (temp1 && temp2 && temp3)
	{
		// Use TxRxState instead of SR2. MSL to check master mode,
		// because MSL bit is cleared by hardware after STOP condition,
		// which would cause the last byte's RXNE to be unhandled.
		if (pI2CHandle->TxRxState == I2C_BUSY_IN_RX)
		{
			I2C_MasterHandleRXNEInterrupt(pI2CHandle);
		}
		
		if ((pI2CHandle->pI2Cx->SR2 & (1 << 0)) == 0)
		{
			// slave mode
			// make sure that the slave is really in receiver mode
			if (!(pI2CHandle->pI2Cx->SR2 & (1 << 2)))
			{
				I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_DATA_RCV);
			}
		}
	}
}

void I2C_ER_IRQHandling(I2C_Handle_t* pI2CHandle)
{
	uint32_t temp1,temp2;

    // Know the status of ITERREN control bit in the CR2
	temp2 = (pI2CHandle->pI2Cx->CR2) & (1 << 8);


	temp1 = (pI2CHandle->pI2Cx->SR1) & (1<< 8);
	if(temp1  && temp2)
	{
		//This is Bus error (BERR)
		
		//Implement the code to clear the buss error flag 
		pI2CHandle->pI2Cx->SR1 &= ~(1 << 8);
		
		//Implement the code to notify the application about the error 
	   I2C_ApplicationEventCallback(pI2CHandle,I2C_ER_BERR);
	}

	temp1 = (pI2CHandle->pI2Cx->SR1) & (1 << 9);
	if(temp1  && temp2)
	{
		//This is arbitration lost error (ARLO)
		
		//Implement the code to clear the arbitration lost error flag
		pI2CHandle->pI2Cx->SR1 &= ~(1 << 9);
		
		//Implement the code to notify the application about the error 
		I2C_ApplicationEventCallback(pI2CHandle, I2C_ER_ARLO);
	}


	temp1 = (pI2CHandle->pI2Cx->SR1) & (1 << 10);
	if(temp1  && temp2)
	{
		//This is ACK failure error (AF)
		
	    //Implement the code to clear the ACK failure error flag
		pI2CHandle->pI2Cx->SR1 &= ~(1 << 10);
		
		//Implement the code to notify the application about the error 
		I2C_ApplicationEventCallback(pI2CHandle, I2C_ER_AF);
	}

	temp1 = (pI2CHandle->pI2Cx->SR1) & ( 1 << 11);
	if(temp1  && temp2)
	{
		//This is Overrun/underrun (OVR)
		
	    //Implement the code to clear the Overrun/underrun error flag
		pI2CHandle->pI2Cx->SR1 &= ~(1 << 11);
		
		//Implement the code to notify the application about the error 
		I2C_ApplicationEventCallback(pI2CHandle,I2C_ER_OVR);
	}

	temp1 = (pI2CHandle->pI2Cx->SR1) & (1 << 14);
	if(temp1  && temp2)
	{
		//This is Time out error (TIMEOUT)
		
	    //Implement the code to clear the Time out error flag
		pI2CHandle->pI2Cx->SR1 &= ~(1 << 14);
		
		//Implement the code to notify the application about the error 
		I2C_ApplicationEventCallback(pI2CHandle,I2C_ER_TIMEOUT);
	}
}