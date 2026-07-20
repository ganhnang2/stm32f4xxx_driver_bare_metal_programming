/*
	This library stores utility functions to be used through learning process.
*/
#ifndef UTILS_H_
#define UTILS_H_

#include <stdint.h>
#include "stm32f407xx.h"
#include "core_cm4.h"

#define ENABLE		1
#define DISABLE		0

// External clock: 8MHz
#define EXTERNAL_CLOCK				8000000UL

#ifndef F_PCLK
#define F_PCLK		EXTERNAL_CLOCK
#endif

// Use basic timer Timer 7 to generate the delay milliseconds funtion
void delay(uint16_t ms);

// Use basic timer Timer 6 to generate the delay microseconds funtion
void delay_us(uint16_t us);

// Choose the exeternal clock as system clock
void enable_external_clock(void);

// 
void enable_PLL_clock(void);

// Enter CPU to the sleep mode
void enter_sleep_mode(void);

#endif