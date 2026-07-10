/**
 * @file stm32f4xx_usart.h
 * @author Nguyen Hai Nam
 * @brief RCC Driver for STM32F4xx microcontrollers.
 *        This file contains data structure definitions, configurations, and API prototypes
 *        for interfacing with the RCC peripheral
 * 
 * @details
 * === IMPLEMENTED FEATURES ===
 * 
 * 1. Initialization & Configuration:
 * 	- RTC_Clock_Enable(): Select LSE as clock source for RTC
 *	- RTC_Init(): Configure the data and time of calendar into the register and choose the fRTC = 1Hz
 * 2. API:
 *	- RTC_Set_Alarm(): Implememnt alarm function that allow processor to excute a task at a scheduled time
 *	- RTC_Alarm_Enable(): Connecting RTC alarm interrupt to EXTI_17
 *	- RTC_WakeUp_Enable(): Configure the peripheral to enable wake up mode
 * 3. Interrupt Handling:
 *	- RTC_Alarm_IRQHandling(): Handle interrupt when the RTC in alarm mode trigger the interrupt
 *  - RTC_WKUP_IRQHandling(): Handle interrupt when the RTC in wake up mode trigger the interrupt
 */

#ifndef STM32F4XX_RTC_H_
#define STM32F4XX_RTC_H_

#include "stm32f407xx.h"
#include "core_cm4.h"

typedef struct {
	uint8_t hour;
    uint8_t minute;
    uint8_t second;
}RTC_TimeConfig_t;

typedef struct {
	uint8_t weekday;
    uint8_t day;
    uint8_t month;
    uint16_t year;
}RTC_DateConfig_t;

typedef struct {
    RTC_TypeDef* pRTCx;
	RTC_TimeConfig_t* time;
	RTC_DateConfig_t* date;
    uint8_t alarmEnable;
    uint8_t wakeupEnable;
}RTC_Handle_t; 

/**********************************Intis*****************************************/
void RTC_Clock_Enable(void);						// Choose LSE as clock source for RTC peripheral
void RTC_Init(RTC_Handle_t* pRTCHandle);			// Initialize RTC peripheral

/**********************************API******************************************/
void RTC_Set_Time(RTC_Handle_t* pRTCHandle, uint8_t hour, uint8_t minute, uint8_t second);					// Set off the time of calendar
void RTC_Set_Date(RTC_Handle_t* pRTCHandle, uint8_t weekday, uint8_t day, uint8_t month, uint8_t year);		// Set off the date of calendar
void RTC_Set_Alarm(RTC_Handle_t* pRTCHandle, int8_t weekday, int8_t hour, int8_t minute, int8_t second);	// Set off the alarm time to excute a task at a scheduled time
void RTC_Set_Wake_Up(RTC_Handle_t* pRTCHandle, uint16_t second);											// Wake up the CPU after specificed seconds

/******************************SET MODE*****************************************/
void RTC_Alarm_Enable(void);						// Enable Alarm mode in RTC
void RTC_WakeUp_Enable(void);						// Enable Wakeup mode in RTC

/*************************INTERRUPT HANDLING***********************************/
void RTC_Alarm_IRQHandling(void);					// Interrupt handling for RTC Alarm mode
void RTC_WKUP_IRQHandling(void);					// Interrupt handling for RTC Wakeup mode

#endif