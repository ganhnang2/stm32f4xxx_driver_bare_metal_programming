/*
	Use the timer to generate the PWM signal to control the brightness of LED
	The following produces are followed:
	1. Configure the alternate function for GPIO to choose Timer peripheral
	2. Choose the clock source to drive the timer (Recommend: External clock)
	and generate the clock to drive time by setting ARR and PSC register
					fCLOCK_PCS
	fCLOCK_INT = --------------------
					Prescaler + 1
	3. Select the counting direction (up/down counting or center counting)
	4. Calculate the value of the ARR register to generate the desired PWM period
	+) counting direction: up/down counting
									1									fPCLK_INT
	PWM period = (1 + ARR) * --------------- 	-> PWM frequency = -----------------
								fPCLK_INT								1 + ARR
	+) counting direction: center counting
									1									fPCLK_INT
	PWM period = 2 * ARR * -----------------	-> PWM frequency = ----------------
								fPCLK_INT								2 * ARR
	5. Set the bit OCxM to choose suitable operation mode
	OCxM = 0b0110 -> PWM mode 1
	OCxM = 0b0111 -> PWM mode 2
	6. Select output polarity: 0 = Active high, 1 = Active Low
	7. If you have used the Advanced Timer (TIM1/8), you must enable bit MOE in BDTR register. Others timer won't need to do that
	8. For advanced timers, there are two output pins for OC and OCN. Therefore, when using these timers, we must configure 
	which output pin to use. For other timers, the default output is OC, so no configuration is required.
	Set the correspondint bit in CCER register
	9. Calculate the desired duty cycle by setting the value of CCR register
	9. Finally, enable the counter
	
	Author: Nguyen Hai Nam
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h"			// Call enable_external_clock() function

void GPIOTimer_Init()
{
	// Enable the peripheral clock
	RCC->AHB1ENR |= (1 << 0);
	
	// Choose alternate function for GPIO
	// Connect to the OC of Timer1
	GPIOA->MODER &= ~(0x03 << 16);
	GPIOA->MODER |= (0x02 << 16);
	
	// Connect to the OCN of Timer1
	GPIOA->MODER &= ~(0x03 << 14);
	GPIOA->MODER |= (0x02 << 14);
	
	// Select alternate function
	GPIOA->AFR[1] &= ~0x0F;
	GPIOA->AFR[1] |= (1 << 0);			// AF1 for PA8
	
	GPIOA->AFR[0] &= ~(0x0F << 28);
	GPIOA->AFR[0] |= (0x01 << 28);    	// AF1 for PA7
	
	// Configure the speed, output type, pullup-pulldown	
	// Output push-pull
	GPIOA->OTYPER &= ~((1 << 7) | (1 << 8));
	
	// Speed: Fast
	GPIOA->OSPEEDR &= ~((0x03 << 16) | (0x03 << 14));
	GPIOA->OSPEEDR |= (0x02 << 16) | (0x02 << 14);
	
	// No pull-up, pull-down
	GPIOA->PUPDR &= ~((0x03 << 16) | (0x03 << 14));
}

void Timer1_Init()
{
	// Enable Timer1 clock
	RCC->APB2ENR |= (1 << 0);
	
	// Counting direction: up-counting
	TIM1->CR1 &= ~(1 << 4);
	
	// Clock prescaler (16 bits, up to 65,535) 
	// I have set the timer counter to 100kHz. Therefore, prescaler = 79
	TIM1->PSC = 79;
	
	// Select the counting direction as up-counting
	// Only modify bit DIR when the timer is configured in Edge-aligned mode
	TIM1->CR1 &= ~(1 << 4);
	
	// Select the mode: PWM mode 1 (011)
	TIM1->CCMR1 &= ~(0x07 << 4);
	TIM1->CCMR1 |= (0x06 << 4);
	
	// Auto-reload: up-counting (0-->ARR), down-counting (ARR-->e) 
	// PWM frequency = 100Hz -> ARR =  1000 - 1 = 999 
	TIM1->ARR = 1000 - 1;
	
	// Select output polarity: 0 = active high, 1 = active Low
	TIM1->CCER &= ~(1 << 3);			// active high
	
	// Enable output for channel 1 complementary output (Only in Timer1/8)
	TIM1->CCER |= (1 << 2);
	
	// Enable output for channel 1 output
	TIM1->CCER |= (1 << 0);
	
	// Enable bit MOE (Only in Timer1/8)
	TIM1->BDTR |= (1 << 15);
	
	// Ouput compare register
	// With PWM mode 1, edge aligned mode (up-counting) and polarity = 0
	// Duty Cycle = 100% * CCR / (ARR + 1) 
	// Duty Cycle = 50% -> CCR = (ARR + 1) / 2 = 1000 / 2 = 500
	TIM1->CCR1 = 500; 		// Initial duty cycle 50% 
	
	// Enable counter
	TIM1->CR1 |= (1 << 0);
}

int main()
{
	/***************Init********************/	
	uint32_t brightness = 0;			// Can any values between 0 and ARR value
	uint8_t stepSize = 1;
	
	// Select the external clock as system clock
	enable_external_clock();
	
	// Configure the GPIO to choose Timer peripheral
	GPIOTimer_Init();
	
	// Configure the TIM1 peripheral
	Timer1_Init();
	
	/*****************Loop******************/
	while(1)
	{
		if (brightness >= 999)
			brightness = 0;
		
		brightness += stepSize;
		
		TIM1->CCR1 = brightness;
		
		delay(10);
	}
}

