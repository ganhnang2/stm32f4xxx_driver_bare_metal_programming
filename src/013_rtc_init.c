/*
	In this sketch, we have initialized the RTC peripheral. By default, the RTC registers are write-protected 
	to prevent malicious or accidental 
	modification. Software must perform the following actions to remove write-protection. 
	1. First, the disable backup-domain protection bit (DBP) in the power controller control register  (PWR->CR)
	must be set to enable write accesses to the RTC  registers.
	2. Second, software must write the keys "0xCA" and "0x53" to the RTC write protection register (RTC- >WPR). 
*/

#include "stm32f407xx.h"
#include "core_cm4.h"
#include "utils.h" 				// Call enter_sleep_mode()
#include <stdio.h>
#include "stm32f4xx_rtc.h"

void init(RTC_Handle_t* pRTCHandle)
{
	pRTCHandle->pRTCx = RTC;	
	
	// Time
	pRTCHandle->time->hour = 10;
	pRTCHandle->time->minute = 30;
	pRTCHandle->time->second = 0;
	
	// Date
	pRTCHandle->date->weekday = 2;
	pRTCHandle->date->day = 7;
	pRTCHandle->date->month = 7;
	pRTCHandle->date->year = 26;
	
	// Enable the wakeup mode
	pRTCHandle->alarmEnable = 1;
	
	RTC_Init(pRTCHandle);
	RTC_Set_Alarm(pRTCHandle, -1, -1, -1, 2);		// Alarm CPU
}

void GPIOLed_Init()
{
	// Configure the GPIO_LED (PA6)
	RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOAEN_Pos);
	GPIOA->MODER |= (1U << 12);
	GPIOA->MODER &= ~(1U << 13);
	
	// Speed: Fast
	GPIOA->OSPEEDR &= ~(3UL << 12);
	GPIOA->OSPEEDR |= (2UL << 12);
}

// ISR 
void RTC_Alarm_IRQHandler()
{
	RTC_Alarm_IRQHandling();
	GPIOA->ODR ^= (1UL << 6);				// Toggle LED on PA6
}

int main()
{
	/*****************Inits******************/
	// Initialize the instance of RTC_Handle_t
	RTC_Handle_t pRTCHandle;
	init(&pRTCHandle);
	GPIOLed_Init();
	
	// Enable RTC interrupt
	NVIC_EnableIRQ(RTC_Alarm_IRQn); 
	
	// Set interrupt priority
	NVIC_SetPriority(RTC_Alarm_IRQn, 0);	
	
	/*******************Loop*****************/
	while(1);
}