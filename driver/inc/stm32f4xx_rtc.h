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

/**
 * @brief  						- Time configuration structure for RTC
 */
typedef struct {
	uint8_t hour;					/*!< Hour value */
    uint8_t minute;					/*!< Minute value */
    uint8_t second;					/*!< Second value */
}RTC_TimeConfig_t;

/**
 * @brief  						- Date configuration structure for RTC
 */
typedef struct {
	uint8_t weekday;				/*!< Weekday value */
    uint8_t day;					/*!< Day value */
    uint8_t month;					/*!< Month value */
    uint16_t year;					/*!< Year value */
}RTC_DateConfig_t;

/**
 * @brief  						- RTC Handle Structure definition
 */
typedef struct {
    RTC_TypeDef* pRTCx;				/*!< Pointer to RTC registers base address */
	RTC_TimeConfig_t* time;			/*!< Pointer to RTC time configuration */
	RTC_DateConfig_t* date;			/*!< Pointer to RTC date configuration */
    uint8_t alarmEnable;			/*!< Enable or disable alarm */
    uint8_t wakeupEnable;			/*!< Enable or disable wakeup */
}RTC_Handle_t; 

/**********************************Inits*****************************************/

/**
 * @brief  						- Choose LSE as clock source for RTC peripheral.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Clock_Enable(void);

/**
 * @brief  						- Initialize RTC peripheral.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 *
 * @return 						- None
 */
void RTC_Init(RTC_Handle_t* pRTCHandle);

/**********************************API******************************************/

/**
 * @brief  						- Set the time of calendar.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 * @param  hour 				- Hour value to set.
 * @param  minute 				- Minute value to set.
 * @param  second 				- Second value to set.
 *
 * @return 						- None
 */
void RTC_Set_Time(RTC_Handle_t* pRTCHandle, uint8_t hour, uint8_t minute, uint8_t second);

/**
 * @brief  						- Set the date of calendar.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 * @param  weekday 				- Weekday value to set.
 * @param  day 					- Day value to set.
 * @param  month 				- Month value to set.
 * @param  year 				- Year value to set.
 *
 * @return 						- None
 */
void RTC_Set_Date(RTC_Handle_t* pRTCHandle, uint8_t weekday, uint8_t day, uint8_t month, uint8_t year);

/**
 * @brief  						- Set off the alarm time to execute a task at a scheduled time.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 * @param  weekday 				- Weekday to alarm (pass -1 to ignore).
 * @param  hour 				- Hour to alarm (pass -1 to ignore).
 * @param  minute 				- Minute to alarm (pass -1 to ignore).
 * @param  second 				- Second to alarm (pass -1 to ignore).
 *
 * @return 						- None
 */
void RTC_Set_Alarm(RTC_Handle_t* pRTCHandle, int8_t weekday, int8_t hour, int8_t minute, int8_t second);

/**
 * @brief  						- Wake up the CPU after specified seconds.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 * @param  second 				- The number of seconds after which the CPU will be woken up.
 *
 * @return 						- None
 */
void RTC_Set_Wake_Up(RTC_Handle_t* pRTCHandle, uint16_t second);

/******************************SET MODE*****************************************/

/**
 * @brief  						- Enable Alarm mode in RTC.
 *
 * @note   						- Connects RTC alarm interrupt to EXTI_17.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Alarm_Enable(void);

/**
 * @brief  						- Enable Wakeup mode in RTC.
 *
 * @note   						- Connects RTC wake up interrupt to EXTI_22.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_WakeUp_Enable(void);

/*************************INTERRUPT HANDLING***********************************/

/**
 * @brief  						- Interrupt handling for RTC Alarm mode.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Alarm_IRQHandling(void);

/**
 * @brief  						- Interrupt handling for RTC Wakeup mode.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_WKUP_IRQHandling(void);

#endif