#include "stm32f4xx_rtc.h"

/**
 * @brief  						- Initialize RTC peripheral.
 *
 * @note   						- None.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 *
 * @return 						- None
 */
void RTC_Init(RTC_Handle_t* pRTCHandle)
{
	// 1. Select LSE as clock source
	RTC_Clock_Enable();		
	
	// 2. Enable the clock of RTC
	RCC->BDCR |= (1 << RCC_BDCR_RTCEN_Pos);
	
	// 3. Disable write protection of RTC registers by writing disarm keys
	pRTCHandle->pRTCx->WPR = 0xCA;
	pRTCHandle->pRTCx->WPR = 0x53;
	
	// 4. Enter initialization mode
	pRTCHandle->pRTCx->ISR |= (1 << RTC_ISR_INIT_Pos);
	
	// Wait until INITF bit of in the RTC_ISR register is set
	while ((pRTCHandle->pRTCx->ISR & (1 << RTC_ISR_INITF_Pos)) == 0);
	
	// 5. Generate a 1 Hz clock for the calendar counter 
	// LSE = 32.768 kHz= 2^15 Hz 
	// NOTE: Even if only one of the two fields needs to be changed, 2 separate write accesses 
	// must be performed to the RTC_PRER register.
	pRTCHandle->pRTCx->PRER |= ((1UL << 7) - 1) << 16;			// Asynch_Prescaler = 127
	pRTCHandle->pRTCx->PRER |= ((1UL << 8) - 1);				// Synch_Prescaler = 255
	
	// 6. Load the initial time and date values in the shadow registers (RTC_TR and RTC_DR)
	// Set time (24h format, PM bit = 0 implicitly)
	uint8_t hour, minute, second;
	hour = pRTCHandle->time->hour;
	minute= pRTCHandle->time->minute;
	second = pRTCHandle->time->second;
	pRTCHandle->pRTCx->TR |= ((hour / 10) << RTC_TR_HT_Pos) | ((hour % 10) << RTC_TR_HU_Pos) | 			// hour
							((minute / 10) << RTC_TR_MNT_Pos) | ((minute % 10) << RTC_TR_MNU_Pos) | 	// minute
							((second / 10) << RTC_TR_ST_Pos) | ((second % 10) << RTC_TR_SU_Pos);		// second
	
	// Set date
	uint8_t weekday, day, month, year;
	weekday = pRTCHandle->date->weekday;
	day = pRTCHandle->date->day;
	month = pRTCHandle->date->month;
	year = pRTCHandle->date->year - 2000;
	pRTCHandle->pRTCx->DR |= ((weekday & 0x7) << RTC_DR_WDU_Pos) | 													// weekday
							((uint8_t)(year / 10) << RTC_DR_YT_Pos) | ((uint8_t)(year % 10) << RTC_DR_YU_Pos) | 	// year
							((uint8_t)(month / 10) << RTC_DR_MT_Pos) | ((uint8_t)(month % 10) << RTC_DR_MU_Pos) | 	// month
							((uint8_t)(day / 10) << RTC_DR_DT_Pos) | ((uint8_t)(day % 10) << RTC_DR_DU_Pos);		// day
	
	// 7. Exit the initialization mode by clearing the INIT bit.
	pRTCHandle->pRTCx->ISR &= ~(1 << RTC_ISR_INIT_Pos);
	
	// 8. Enable write protection for RTC registers 
	pRTCHandle->pRTCx->WPR = 0xFF;
	
	// 9. Check if the alarm mode is enabled
	if (pRTCHandle->alarmEnable != 0)
	{
		RTC_Alarm_Enable();
	}
	
	// 10. Check if the wake up mode is enabled
	if (pRTCHandle->wakeupEnable != 0)
	{
		RTC_WakeUp_Enable();
	}
}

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
void RTC_Set_Time(RTC_Handle_t* pRTCHandle, uint8_t hour, uint8_t minute, uint8_t second)
{
	pRTCHandle->time->hour = hour;
	pRTCHandle->time->minute = minute;
	pRTCHandle->time->second = second;
	
	// Disable write protection of RTC registers by writing disarm keys
	pRTCHandle->pRTCx->WPR = 0xCA;
	pRTCHandle->pRTCx->WPR = 0x53;
	
	// Enter initialization mode
	pRTCHandle->pRTCx->ISR |= (1 << RTC_ISR_INIT_Pos);
	
	// Wait until INITF bit of in the RTC_ISR register is set
	while ((pRTCHandle->pRTCx->ISR & (1 << RTC_ISR_INITF_Pos)) == 0);
	
	// Set time (24h format, PM bit = 0 implicitly)
	pRTCHandle->pRTCx->TR |= ((hour / 10) << RTC_TR_HT_Pos) | ((hour % 10) << RTC_TR_HU_Pos) | 			// hour
							((minute / 10) << RTC_TR_MNT_Pos) | ((minute % 10) << RTC_TR_MNU_Pos) | 	// minute
							((second / 10) << RTC_TR_ST_Pos) | ((second % 10) << RTC_TR_SU_Pos);		// second
							
	// Exit the initialization mode by clearing the INIT bit.
	pRTCHandle->pRTCx->ISR &= ~(1 << RTC_ISR_INIT_Pos);
	
	// 8. Enable write protection for RTC registers 
	pRTCHandle->pRTCx->WPR = 0xFF;
}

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
void RTC_Set_Date(RTC_Handle_t* pRTCHandle, uint8_t weekday, uint8_t day, uint8_t month, uint8_t year)
{
	pRTCHandle->date->weekday = weekday;
	pRTCHandle->date->day = day;
	pRTCHandle->date->month = month;
	pRTCHandle->date->year = year;
	
	// Disable write protection of RTC registers by writing disarm keys
	pRTCHandle->pRTCx->WPR = 0xCA;
	pRTCHandle->pRTCx->WPR = 0x53;
	
	// Enter initialization mode
	pRTCHandle->pRTCx->ISR |= (1 << RTC_ISR_INIT_Pos);
	
	// Wait until INITF bit of in the RTC_ISR register is set
	while ((pRTCHandle->pRTCx->ISR & (1 << RTC_ISR_INITF_Pos)) == 0);
	
	// Set date
	pRTCHandle->pRTCx->DR |= ((weekday & 0x7) << RTC_DR_WDU_Pos) | 													// weekday
							((uint8_t)(year / 10) << RTC_DR_YT_Pos) | ((uint8_t)(year % 10) << RTC_DR_YU_Pos) | 	// year
							((uint8_t)(month / 10) << RTC_DR_MT_Pos) | ((uint8_t)(month % 10) << RTC_DR_MU_Pos) | 	// month
							((uint8_t)(day / 10) << RTC_DR_DT_Pos) | ((uint8_t)(day % 10) << RTC_DR_DU_Pos);		// day
							
	// Exit the initialization mode by clearing the INIT bit.
	pRTCHandle->pRTCx->ISR &= ~(1 << RTC_ISR_INIT_Pos);
	
	// 8. Enable write protection for RTC registers 
	pRTCHandle->pRTCx->WPR = 0xFF;
}

/**
 * @brief  						- Set off the alarm time to execute a task at a scheduled time.
 *
 * @note   						- If user pass the negative value to a argument, this corresponding time component 
 *                                to this argument will be ignored during the alarm time comparison.
 *
 * @param  pRTCHandle 			- Pointer to an RTC_Handle_t structure that contains the configuration information for the RTC.
 * @param  weekday 				- Weekday to alarm (pass -1 to ignore).
 * @param  hour 				- Hour to alarm (pass -1 to ignore).
 * @param  minute 				- Minute to alarm (pass -1 to ignore).
 * @param  second 				- Second to alarm (pass -1 to ignore).
 *
 * @return 						- None
 */
void RTC_Set_Alarm(RTC_Handle_t* pRTCHandle, int8_t weekday, int8_t hour, int8_t minute, int8_t second)
{
	uint32_t alarmTimeReg = 0;
	
	// Remove write-protection of RTC registers by writing "0xCA" 
	// and then "0x53" into the WPR register
	pRTCHandle->pRTCx->WPR = 0xCA;
	pRTCHandle->pRTCx->WPR = 0x53;
	
	// Disable alarm A and its interrupt
	pRTCHandle->pRTCx->CR &= ~(1 << RTC_CR_ALRAE_Pos);
	pRTCHandle->pRTCx->CR &= ~(1 << RTC_CR_ALRAIE_Pos);
	
	// Wait until bit ALRAWF is set
	// Write flag (ALRAWF) is set by hardware if alarm A can be changed
	while((pRTCHandle->pRTCx->ISR & (1 << RTC_ISR_ALRAWF_Pos)) == 0);
	
	// Week day selection
	// 0: DU[3:0] represents the date units
	// 1: DU[3:0] represents the week day. DT[1:0] is don’t care.
	alarmTimeReg |= (1 << RTC_ALRMAR_WDSEL_Pos);
	
	// Set off alarm A 
	// Weekday
	if (weekday == -1)
		alarmTimeReg |= (1 << RTC_ALRMAR_MSK4_Pos);			// 1: Ignore day of week in comparison 
	else
	{
		alarmTimeReg |= (weekday << RTC_ALRMAR_DU_Pos);	
		alarmTimeReg &= ~(1 << RTC_ALRMAR_MSK4_Pos);		// 0: Alarm sets off if the day of week match
	}

	// Hour
	if (hour == -1)
		alarmTimeReg |= (1 << RTC_ALRMAR_MSK3_Pos);			// 1: Ignore hour in comparison 
	else
	{
		alarmTimeReg |= (((uint8_t)(hour / 10)) << RTC_ALRMAR_HT_Pos) | (((uint8_t)(hour % 10)) << RTC_ALRMAR_HU_Pos);
		alarmTimeReg &= ~(1 << RTC_ALRMAR_MSK3_Pos);		// 0: Alarm sets off if hour match
	}
	
	// Minute
	if (minute == -1)
	{
		alarmTimeReg |= (1 << RTC_ALRMAR_MSK2_Pos);			// 1: Ignore minute in alarm comparison
	}
	else
	{
		alarmTimeReg |= (((uint8_t)(minute / 10)) << RTC_ALRMAR_MNT_Pos) | (((uint8_t)(minute % 10)) << RTC_ALRMAR_MNU_Pos);
		alarmTimeReg &= ~(1 << RTC_ALRMAR_MSK2_Pos);		// 0: Alarm sets off if minute match
	}
	
	// Second
	if (second == -1)
		alarmTimeReg |= (1 << RTC_ALRMAR_MSK1_Pos);			// 1: Ignore second in alarm comparison
	else
	{
		alarmTimeReg |= (((uint8_t)(second / 10)) << RTC_ALRMAR_ST_Pos) | (((uint8_t)(second % 10)) << RTC_ALRMAR_SU_Pos);
		alarmTimeReg &= ~(1 << RTC_ALRMAR_MSK1_Pos);		// 0: Alarm sets off if the second match
	}
	
	// RTC alarm A register (ALRMAR)
	pRTCHandle->pRTCx->ALRMAR = alarmTimeReg;
	
	// Enable alarm A and its interrupt 
	pRTCHandle->pRTCx->CR |= (1 << RTC_CR_ALRAE_Pos) | (1 << RTC_CR_ALRAIE_Pos);
	
	// Enable write protection for RTC registers
	pRTCHandle->pRTCx->WPR = 0xFF;
}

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
void RTC_Set_Wake_Up(RTC_Handle_t* pRTCHandle, uint16_t second)
{
	// Remove write-protection of RTC registers by writing "0xCA" 
	// and then "0x53" into the WPR register
	pRTCHandle->pRTCx->WPR = 0xCA;
	pRTCHandle->pRTCx->WPR = 0x53;
	
	// Wakeup initialization can only be performed when wakeup is disabled. 
	pRTCHandle->pRTCx->CR &= ~(1 << RTC_CR_WUTE_Pos);
	
	// WUTWF: Wakeup timer write flag
	// When the wake-up timer is disabled, wait for WUTWF=1 before enabling it again
	// 0: Wakeup timer configuration update not allowed
	// 1: Wakeup timer configuration update allowed 
	while ((pRTCHandle->pRTCx->ISR & (1 << RTC_ISR_WUTWF_Pos)) == 0);
		
	// WUCKSEL[2:0]: Wakeup clock selection 
	// 10x: ck_spre (usually 1 Hz) clock is selected
	pRTCHandle->pRTCx->CR &= ~(7UL << RTC_CR_WUCKSEL_Pos);
	pRTCHandle->pRTCx->CR |= (4UL << RTC_CR_WUCKSEL_Pos);
	
	// RTC wakeup timer register (Max = 0xFFFF) 
	// CPU will wake up after each 5 seconds.
	pRTCHandle->pRTCx->WUTR = (second > 0) ? (second - 1) : 0;			// The counter decrements by 1 every pulse of 	
																		// the clock selected by WUCKSEL.
								
	// Enable wake up counter and wake up interrupt
	pRTCHandle->pRTCx->CR |= (1 << RTC_CR_WUTIE_Pos);
	pRTCHandle->pRTCx->CR |= (1 << RTC_CR_WUTE_Pos);
	
	// Re-enable write protection
	pRTCHandle->pRTCx->WPR = 0xFF;
}

/**
 * @brief  						- Choose LSE as clock source for RTC peripheral.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Clock_Enable(void)
{
	// Enable clock for PWR
	RCC->APB1ENR |= (1 << RCC_APB1ENR_PWREN_Pos);
	
	// Short delay after enabling an RCC peripheral clock 
	(void) RCC->APB1ENR;
	
	// Set bit DBP which allow us to access to RTC and RTC Backup registers and backup SRAM enabled
	PWR->CR |= (1 << PWR_CR_DBP_Pos);
	
	// Wait until the backup domain write protection has been disabled 
	while((PWR->CR & (1 << PWR_CR_DBP_Pos)) == 0); 
	
	// Reset LSEON and LSEBYP bits before configuring LSE 
	RCC->BDCR &= ~((1 << RCC_BDCR_LSEON_Pos) | (1 << RCC_BDCR_LSEBYP_Pos));
	
	// RTC Clock selection can be changed only if the backup domain is reset 
	RCC->BDCR |= (1 << RCC_BDCR_BDRST_Pos);
	RCC->BDCR &= ~(1 << RCC_BDCR_BDRST_Pos);
	
	// Enable LSE oscillator
	RCC->BDCR |= (1 << RCC_BDCR_LSEON_Pos);
		
	// Wait until LSE clock is ready
	while ((RCC->BDCR & (1 << RCC_BDCR_LSERDY_Pos)) == 0);
	
	// Select LSE as RTC clock source 
	// RTCSEL[1:0]: 00 = No Clock, 01 = LSE, 10 = LSI, 11 = HSE
	RCC->BDCR &= ~(0x03 << RCC_BDCR_RTCSEL_Pos);		// Clear RTCSEL bits
	RCC->BDCR |= (0x01 << RCC_BDCR_RTCSEL_Pos); 		// Select LSE as RTC clock
	
	// NOTE: Do NOT disable PWR clock here — the DBP bit must remain set
	// so that RTC registers stay accessible for the rest of the program.
}

/**
 * @brief  						- Enable Alarm mode in RTC.
 *
 * @note   						- Connects RTC alarm interrupt to EXTI_17.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Alarm_Enable(void)
{	
	// Configure EXTI_17 
	// (EXTI line 17 is connected to the RTC Alarm event)
	EXTI->RTSR |= (1 << EXTI_RTSR_TR17_Pos);		// 1: Trigger at rising edge
	
	// Interrupt mask register (IMR must be set to enable the interrupt line)
	EXTI->IMR |= (1 << EXTI_IMR_MR17_Pos);
	
	// Interrupt pending register 
	EXTI->PR |= (1 << EXTI_PR_PR17_Pos);			// Write 1 to clear pending interrupt
}

/**
 * @brief  						- Enable Wakeup mode in RTC.
 *
 * @note   						- Connects RTC wake up interrupt to EXTI_22.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_WakeUp_Enable(void)
{			
	// RTC wakeup interrupt is connected to EXTI Line 22 internally.
	// Enable EXTI22 interrupt
	EXTI->RTSR |= (1 << EXTI_RTSR_TR22_Pos);		// 1: Trigger at rising edge
	
	// Interrupt mask register (IMR must be set to enable the interrupt line)
	EXTI->IMR |= (1 << EXTI_IMR_MR22_Pos);
	
	// Enable EXTI22 event
	EXTI->EMR |= (1 << EXTI_IMR_MR22_Pos);
	
	// Interrupt pending register 
	EXTI->PR |= (1 << EXTI_PR_PR22_Pos);			// Write 1 to clear pending interrupt
}

/**
 * @brief  						- Interrupt handling for RTC Alarm mode.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_Alarm_IRQHandling(void)
{
	// Hardware sets the Alarm A flag (ALRAF) when the time/date registers 
	// (RTC_TR and RTC_DR) match the alarm A register (RTC_ALRMAR), according 
	// to the mask bits
	
	if (RTC->ISR & (1 << RTC_ISR_ALRAF_Pos))
	{
		// Must unlock WPR before clearing ALRAF — hardware ignores writes when WPR is armed
		RTC->WPR = 0xCA;
		RTC->WPR = 0x53;
		RTC->ISR &= ~(1 << RTC_ISR_ALRAF_Pos);	// Clear the alarm A interrupt flag
		RTC->WPR = 0xFF;						// Re-enable write protection
	}
	
	// Clear the EXTI Line 17 
	EXTI->PR |= (1 << EXTI_PR_PR17_Pos);		// Write 1 to clear pending interrupt
}

/**
 * @brief  						- Interrupt handling for RTC Wakeup mode.
 *
 * @note   						- None.
 *
 * @param  None
 *
 * @return 						- None
 */
void RTC_WKUP_IRQHandling(void)
{
	// This flag WUTF is set by hardware when the wake-up auto-reload counter reaches 0.
	// The flag WUTF will generate signal to EXTI Line 22 for setting bit PR22 in EXTI_PR
	// After that, NVIC will trigger the interrupt. Therefore, we have always cleared flag
	// WUTF in RTC_ISR and flag PR22 in EXTI_PR to prevent calling the interrupt sequentially.
	
	if (RTC->ISR & (1 << RTC_ISR_WUTF_Pos))
	{
		// Must unlock WPR before clearing WUTF — hardware ignores writes when WPR is armed
		RTC->WPR = 0xCA;
		RTC->WPR = 0x53;
		RTC->ISR &= ~(1 << RTC_ISR_WUTF_Pos);	// Clear WUTF bit 
		RTC->WPR = 0xFF;						// Re-enable write protection
	}
	
	// Clear the EXTI Line 22 
	EXTI->PR |= (1 << EXTI_PR_PR22_Pos);		// Write 1 to clear pending interrupt
}
