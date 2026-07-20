#include "stm32f4xx_spi.h"
#include "stm32f407xx.h"
#include "core_cm4.h"
#include <string.h>
#include "utils.h"			// Call enable_external_clock() function

SPI_Handle_t SPIHandle;

// Move buffers to global scope for easy debugging in GDB via DMA
char rcvBuffer[100];
char message[] = " Hello. My name is Nguyen Hai Nam!!!!!\r\n";

void GPIOInit()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOAEN_Pos);
	
	// Choose the function for GPIO
	// PA.4 (NSS) as output to generate control signal to slave
	GPIOA->MODER &= ~(0x03 << 8);
	GPIOA->MODER |= (0x01 << 8);
	
	// PA.5 (SCK) as alternate function
	GPIOA->MODER &= ~(0x03 << 10);
	GPIOA->MODER |= (0x02 << 10);
	
	// PA.6 (MISO) as alternate function
	GPIOA->MODER &= ~(0x03 << 12);
	GPIOA->MODER |= (0x02 << 12);
	
	// PA.7 (MOSI) as alternate function
	GPIOA->MODER &= ~(0x03 << 14);
	GPIOA->MODER |= (0x02 << 14);
	
	// Select alternate function
	GPIOA->AFR[0] &= ~(0x0F << 20);
	GPIOA->AFR[0] |= (0x05 << 20);			// AF5 for PA.5
	
	GPIOA->AFR[0] &= ~(0x0F << 24);
	GPIOA->AFR[0] |= (0x05 << 24);			// AF5 for PA.6
	
	GPIOA->AFR[0] &= ~(0x0F << 28);
	GPIOA->AFR[0] |= (0x05 << 28);    		// AF5 for PA.7
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOA->OTYPER &= ~((1 << 4) | (1 << 5) | (1 << 6) | (1 << 7));
	
	// Speed: Low speed (to prevent ringing/reflections on jumper wires)
	GPIOA->OSPEEDR &= ~((0x03 << 8) | (0x03 << 10) | (0x03 << 12) | (0x03 << 14));
	
	// No pull-up, pull-down
	GPIOA->PUPDR &= ~((0x03 << 8) | (0x03 << 10) | (0x03 << 12) | (0x03 << 14));
	GPIOA->PUPDR |= (0x01 << 8) | (0x01 << 10) | (0x01 << 12) | (0x01 << 14);
}

void SPIInit()
{
	SPIHandle.pSPIx = SPI1;
	SPIHandle.SPI_Config.SPI_DeviceMode = SPI_MODE_MASTER;
	SPIHandle.SPI_Config.SPI_BusConfig = SPI_BUS_CONFIG_FD;
	SPIHandle.SPI_Config.SPI_SclkSpeed = SPI_SCLK_SPEED_DIV4;	// Reduce speed for stable breadboard transmission
	SPIHandle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
	SPIHandle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
	SPIHandle.SPI_Config.SPI_CPHA = SPI_CPHA_LOW;
	SPIHandle.SPI_Config.SPI_SSM = SPI_SSM_EN;			// Software slave management enabled for NSS pin
	
	// Init the SPI configuration
	SPI_Init(&SPIHandle);
	
	// Configure DMA peripheral to transfer data
	SPI_DMA_Init(&SPIHandle);
}

void DMA2_Stream3_IRQHandler()
{
	SPI_DMA_IRQHandling(&SPIHandle);
}

void DMA2_Stream2_IRQHandler()
{
	SPI_DMA_IRQHandling(&SPIHandle);
}

void SPI1_IRQHandler()
{
	SPI_IRQHandling(&SPIHandle);
}

int main()
{
	/***************Init********************/	
	message[0] = strlen((char*)message);
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the GPIO to choose SPI1 peripheral
	GPIOInit();
	
	// Configure the SPI1 peripheral
	SPIInit();
	
	// Enable the interrupt for SPI1_DMA
	NVIC_SetPriority(DMA2_Stream3_IRQn, 2);			// Tx
	NVIC_SetPriority(DMA2_Stream2_IRQn, 1);			// Rx
	NVIC_SetPriority(SPI1_IRQn, 0);					// Error interrupt
	NVIC_EnableIRQ(DMA2_Stream3_IRQn);
	NVIC_EnableIRQ(DMA2_Stream2_IRQn);

	/*****************Loop******************/
	uint8_t txState, rxState;
	
	// Reset buffer before receiving new data
	memset(rcvBuffer, 0, sizeof(rcvBuffer));
			
	GPIOA->ODR &= ~(1 << GPIO_ODR_OD4_Pos);				// Pull NSS to LOW
	// Configure Receive first so DMA is ready before TX starts clocking data out
	SPI_Receive_Data_DMA(&SPIHandle, (uint8_t*)rcvBuffer, strlen((char*)message));
	SPI_Send_Data_DMA(&SPIHandle, (uint8_t*)message, strlen((char*)message));
	while(1)
	{
		txState = SPI_Get_State(&SPIHandle, SPI_TX_MODE);
		rxState = SPI_Get_State(&SPIHandle, SPI_RX_MODE);
		if (txState == SPI_STATE_IDLE && rxState == SPI_STATE_IDLE)
		{
			GPIOA->ODR |= (1 << GPIO_ODR_OD4_Pos);		// Pull NSS to HIGH (End of previous frame)
			delay(1000);	
			
			// Reset buffer before receiving new data
			memset(rcvBuffer, 0, sizeof(rcvBuffer));
			
			GPIOA->ODR &= ~(1 << GPIO_ODR_OD4_Pos);		// Pull NSS to LOW (Start of new frame)
			SPI_Receive_Data_DMA(&SPIHandle, (uint8_t*)rcvBuffer, strlen((char*)message));
			SPI_Send_Data_DMA(&SPIHandle, (uint8_t*)message, strlen((char*)message));
		}
	}
	
}