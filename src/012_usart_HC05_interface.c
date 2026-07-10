/*
	In this sketch, i have programmed the HC05 module in slave mode
*/
#include "stm32f4xx_usart.h"
#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock() function
#include <string.h>
#include <stdio.h>

USART_Handle_t USARTHandle;

void GPIOPin_Init()
{
	/***********************GPIO Initialization for USART 1*********************/
	// PB.6 = AF7 (USART1_TX), PB.7 = AF7 (USART1_RX)
	// Enable peripheral clock
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOBEN_Pos);
	
	// Choose alternate function for GPIO
	GPIOB->MODER &= ~(0x03 << 12);
	GPIOB->MODER |= (0x02 << 12);
	GPIOB->MODER &= ~(0x03 << 14);
	GPIOB->MODER |= (0x02 << 14);
	
	// Select alternate function
	GPIOB->AFR[0] &= ~(0x0F << 24);
	GPIOB->AFR[0] |= (0x07 << 24);		// AF7 for PB6
	
	GPIOB->AFR[0] &= ~(0x0F << 28);
	GPIOB->AFR[0] |= (0x07 << 28);    	// AF7 for PB7
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOB->OTYPER &= ~((1 << 6) | (1 << 7));
	
	// Speed: Very High
	GPIOB->OSPEEDR &= ~((0x03 << 12) | (0x03 << 14));
	GPIOB->OSPEEDR |= (0x03 << 12) | (0x03 << 14);
	
	// No pull-up, pull-down
	GPIOB->PUPDR &= ~((0x03 << 12) | (0x03 << 14));	
	
	/***********************GPIO Initialization for KEY PIN*********************/
	// PB.8 (KEY)
	// Choose PB.8 as output mode
	GPIOB->MODER &= ~(0x03 << 16);
	GPIOB->MODER |= (0x01 << 16);
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOB->OTYPER &= ~(1 << 8);
	
	// Speed: Very High
	GPIOB->OSPEEDR &= ~(0x03 << 16);
	GPIOB->OSPEEDR |= (0x03 << 16);
	
	// No pull-up, pull-down
	GPIOB->PUPDR &= ~(0x03 << 16);	 
}

void USART1_Init(USART_Handle_t* pUSARTHandle)
{
	// Enable UART 1 clock
	RCC->APB2ENR |= (1 << RCC_APB2ENR_USART1EN_Pos);
	
	pUSARTHandle->USARTx = USART1;
	pUSARTHandle->config.baudrate = 9600;
	pUSARTHandle->config.oversampling8 = 0;
	pUSARTHandle->config.frequency = 8000000UL;
	USART_Init(pUSARTHandle);
}

void HC05_Command_Mode(USART_Handle_t* pUSARTHandle)
{
	// Pull the KEY pin high to put the Bluetooth master device in command mode 
	GPIOB->ODR |= (1 << 8);
	
	// Set the baud rate to 38400
	USART_Set_Baud_Rate(pUSARTHandle, 38400);
	delay(10);		// Wait until the USART configures completely
}

void HC05_Data_Mode(USART_Handle_t* pUSARTHandle)
{
	// Pull the KEY pin low to put the Bluetooth master device in data mode 
	GPIOB->ODR &= ~(1 << 8);
}

void HC05_Init(USART_Handle_t* pUSARTHandle)
{
	// Enter the AT command mode
	HC05_Command_Mode(pUSARTHandle);
	
	// Reset the configuration
	const char* cmd;
	cmd = "AT+ORGL\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Set the Slave mode
	cmd = "AT+ROLE=0\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Connect to any address 
	cmd = "AT+CMODE=1\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Configure the device name and password
	cmd = "AT+NAME=Sensor_Node\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	cmd = "AT+PSWD=HaiNamUET\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Change the baudrate to 9600 to interface with STM32
	cmd = "AT+UART=9600,0,0\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Reset the module to apply new configuration
	cmd = "AT+RESET\r\n";
	USART_Write(pUSARTHandle->USARTx, (uint8_t*)cmd, strlen((char*)cmd));
	delay(5);
	
	// Enter the Data mode
	HC05_Data_Mode(pUSARTHandle);
	
	// Change the baudrate of USART in STM32 to 9600
	USART_Set_Baud_Rate(pUSARTHandle, 9600);
	delay(10);			// Wait until the USART configures completely
}


void USART1_IRQHandler(void)
{
	USART_IRQHandling(&USARTHandle);
}

int main()
{
	/******************************Inits*************************/
	const char* buffer = "Hello. This is a message from STM32!";
	
	// Select system clock (SYSCLK) USART clock source of USART1
	enable_external_clock();
	
	// Configre the GPIO pin, USART1 peripheral and HC05-module
	GPIOPin_Init();
	USART1_Init(&USARTHandle);
	HC05_Init(&USARTHandle);
	
	// Enable the interrupt
	NVIC_SetPriority(USART1_IRQn, 0);
	NVIC_EnableIRQ(USART1_IRQn);

	/****************************Loop*************************/
	uint8_t txState;
	txState = USART_Write_IT(USARTHandle.USARTx, (uint8_t*)buffer, strlen((char*)buffer));
	while(1)
	{
		if (txState == 0)
		{
			delay(1000);
		}
		txState = USART_Write_IT(pUSARTHandle->USARTx, (uint8_t*)buffer, strlen((char*)buffer));
	}
}