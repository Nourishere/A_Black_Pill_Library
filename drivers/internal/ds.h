/*
 * Internal private data structures seen by driver APIs
 * Date: Sun Oct 4 05:29:06 PM EEST 2026
 * Author: Nour Nawar <nournawar5@gmail.com>
 */

#include <stdint.h>

#ifndef DS_H
#define DS_H

/*
 * Peripheral register lookup table
 *
 * This simple DS can be used by peripherals that have multiple copies
 * of the same register for different peripheral enumurations
 * (For example the GPIOx_MODER port mode register x = [A..E and H])
 *
 * On STM32f devices, these registers have an offset pattern that can
 * make for code that avoids conditional statements
 * (See rcc.c and gpio.c for examples)
 */
typedef struct {
	volatile uint32_t *enr;
	uint32_t bit_position;
} peripheral_reg_t;

#endif // DS_H
