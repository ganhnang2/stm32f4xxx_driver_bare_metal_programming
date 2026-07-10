/*
	This program has instructed to configure UART protocol to interface with computer through CH340
	Programming method: Polling
	
	Procedure:
	1. Disbale USART to configure the peripheral
	2. Set data length (7, 8, 9 bits)
	In this sketch, the data length is 8-bit
	3. Select stop bits (0.5-,1-,1.5-,2-bit) -> 1 Stop bit is selected
	4. Set parity control as no parity 
	5. Configure the oversampling (8 or 16)
	-> Set the bits OVER8 in CR register
	6. Set baudrate to 9600 using APB frequency (8MHz)
								fCK
	Tx/Rx baud = ----------------------------------
					8 * (2 - OVER8) * USARTDIV
	
	+) fCK: 8Mhz (I have used the external clock (8MHz) as system clock and APB_Prescaler = 1)
	+) USARTDIV is an unsigned fixed point number that is coded on the USART_BRR register.
	1. When OVER8=0, the fractional part is coded on 4 bits and programmed by the 
	DIV_fraction[3:0] bits in the USART_BRR register
	2. When OVER8=1, the fractional part is coded on 3 bits and programmed by the 
	DIV_fraction[2:0] bits in the USART_BRR register, and bit DIV_fraction[3] must be kept cleared.
	Example: In this program, we have set the baudrate to 9600
	- OVER8 = 0
										8MHz
	Baud = 9600 -> USARTDIV = ---------------------------- = 52.0833
								8 * (2 - 0) * 9600
	DIV_Mantissa[15:4] = 52 = 0x034
	DIV_fraction[3:0] (OVER8=0) = 0.0833*16 ~= 1 = 0x1
	- OVER8 = 1
										8MHz
	Baud = 9600 -> USARTDIV = ---------------------------- = 104.1667
								8 * (2 - 1) * 9600
	DIV_Mantissa[15:4] = 104 = 0x068
	DIV_fraction[2:0] (OVER8=0) = 0.1667*8 ~= 1 = 0x1
	
	7. Enable transmission and reception 
	
	Source: Nguyen Hai Nam
*/

#include <string.h>
#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enable_external_clock() function
#include "stm32f4xx_usart.h"	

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
	GPIOB->OSPEEDR &= ~((0x0F << 12) | (0x03 << 14));
	GPIOB->OSPEEDR |= (0x03 << 12) | (0x03 << 14);
	
	// No pull-up, pull-down
	GPIOB->PUPDR &= ~((0x03 << 12) | (0x03 << 14));
	
	/***********************GPIO Initialization for USART 4*********************/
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
}

int main(void)
{
	// uint8_t buffer[] = "Hello. This is a message from STM32!\r\n";
	uint8_t rcvBuffer[100];
	
	// Select system clock (SYSCLK) USART clock source of USART1
	// External clock = 8MHz
	enable_external_clock();
	
	GPIOUSART_Init();
	USART1_Init();
	
	while(1)
	{
		USART_Read(USART1, rcvBuffer, 100);
		USART_Write(USART1, rcvBuffer, strlen((char*)rcvBuffer));
		delay(1000);
	}
}