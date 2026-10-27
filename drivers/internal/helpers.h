/*
 * Common internal private API
 *
 * Mon Oct 26 12:14:38 AM EEST 2026
 * Author: Nour Nawar <nournawar5@gmail.com>
 */

#ifndef __HELPERS_H
#define __HELPERS_H

#include <stdint.h>
#include <drivers/gpio.h>

/*
 * Check if the port/pin combination is sane
 *
 * Return 0 upon success and 1 otherwise
 */
uint8_t GPIO_chk_inv(gpio_port port, gpio_pin pin);

#endif //	__HELPERS_H
