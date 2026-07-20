/*
	This program has instructed to configure UART protocol to interface with computer through CH340
	Programming method: DMA
	
	Source: Nguyen Hai Nam
*/

#include <string.h>
#include "stm32f407xx.h"
#include "stm32f4xx_usart.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock() function
#include <stdio.h>

extern void initialise_monitor_handles(void);

#define MAX_BUFFER 		100UL
volatile uint8_t buffer[] = "Hello. This is a message from STM32!\r\n";
volatile uint8_t rcvBuffer[MAX_BUFFER];
USART_Handle_t USARTHandle;

void GPIOUSART_Init()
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
}

void USART1_Init()
{
	// Enable UART 1 clock
	RCC->APB2ENR |= (1 << RCC_APB2ENR_USART1EN_Pos);
	
	USARTHandle.USARTx = USART1;
	USARTHandle.config.baudrate = 9600;
	USARTHandle.config.oversampling8 = 0;
	USARTHandle.config.frequency = 8000000UL;
	USART_Init(&USARTHandle);
	USART1_DMA_Init(&USARTHandle);
}

void USART1_IRQHandler(void)
{
	USART_IRQHandling(&USARTHandle);
}

// Interrupt for USART1_DMA2_Tx
void DMA2_Stream7_IRQHandler(void)
{
	USART1_DMA_IRQHandling(&USARTHandle);
}

// Interrupt for USART1_DMA2_Rx
void DMA2_Stream5_IRQHandler(void)
{
	USART1_DMA_IRQHandling(&USARTHandle);
}


int main()
{
	/******************************Inits*************************/
	initialise_monitor_handles();
	// Select system clock (SYSCLK) USART clock source of USART1
	enable_external_clock();
	
	GPIOUSART_Init();
	
	// Enable UART 1 clock
	RCC->APB2ENR |= (1 << RCC_APB2ENR_USART1EN_Pos);
	
	// Initialize USART
	USART1_Init();
	
	// Enable the interrupt for USART
	NVIC_SetPriority(USART1_IRQn, 0);
	NVIC_EnableIRQ(USART1_IRQn);

	// Enable the interrupt for USART1_DMA2
	NVIC_SetPriority(DMA2_Stream7_IRQn, 2);			// Tx
	NVIC_SetPriority(DMA2_Stream5_IRQn, 1);			// Rx
	NVIC_EnableIRQ(DMA2_Stream7_IRQn);
	NVIC_EnableIRQ(DMA2_Stream5_IRQn);
	
	/****************************Loop*************************/
	uint8_t txState, rxState;
	USART_Read_DMA(&USARTHandle, (uint8_t*)rcvBuffer, MAX_BUFFER);
	while(1)
	{
		rxState = USART_Get_State(&USARTHandle, USART_RX_MODE);
		if (rxState == USART_STATE_IDLE)
		{
			printf("Received data: %s", (char*)rcvBuffer);
			USART_Read_DMA(&USARTHandle, (uint8_t*)rcvBuffer, MAX_BUFFER);
		}
	}
}