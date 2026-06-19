/*
	This sketch has been implemented for illustrating SysTick Timer peripheral
	I have created a program where a LED toggles the state every xxx milliseconds
*/

#include "utils.h"

#define CTRL_ENABLE 				(1U << 0)
#define CTRL_CLKSRC					(1U << 2)		// Choose the processor clock (i.e: AHB bus)
#define CTRL_COUNTFLAG				(1U << 16)
#define CTRL_TICKINT				(1U << 1)
// External Clock as System clock 8MHz, AHB Pres = 1 -> Processor clock = 8MHz -> 8000 pulse / 1ms
#define PULSES_PER_ONE_MILLIS		((uint32_t)EXTERNAL_CLOCK / 1000)	

void led_init()
{
	// 1. Enable the peripheral clock
	RCC->AHB1ENR |= GPIOAEN;
	
	// 2. Configure the peripheral
	// Mode
	GPIO_PORT->MODER |= (1U << 10);
	GPIO_PORT->MODER &= ~(1U << 11);
	
	// Speed: Fast
	GPIO_PORT->OSPEEDR &= ~(0x03 << 10);
	GPIO_PORT->OSPEEDR |= (2 << 10);
}

void led_toggle()
{
	GPIO_PORT->ODR ^= LED_PIN;
}

void delay_ms(uint32_t delay)
{
	/* Load the number of clock pulses per millisecond */
	SysTick->LOAD = PULSES_PER_ONE_MILLIS - 1;
	
	/* Clear systick current value register */
	SysTick->VAL = 0x00;
	
	/* Select internal clock source and enable systick*/
	SysTick->CTRL |= CTRL_CLKSRC | CTRL_ENABLE;
	
	for (uint32_t i = 0; i < delay; i++)
	{
		// Wait until SysTick counts to zero. At that point, the flag CountFlag = 1.
		while ((SysTick->CTRL & CTRL_COUNTFLAG) == 0);
	}
	
	// Disable SysTick
	SysTick->CTRL = 0;
}

int main()
{
	/* Initialize LED */
	led_init();
	
	// NOTE: If we have used the internal clock as system clock, the time delay won't be accurate 
	// (ex: delay 500 milliseconds but oscilloscope has displayed 750ms)
	// Therefore, we must choose external clock to be system clock and this make system clock stable. External clock i have used is 8MHz
	enable_external_clock();
	while(1)
	{ 
		/* Toggle the LED */ 
        led_toggle(); 
		
		/* Delay for 500ms */ 
        delay_ms(500); 
    } 
}