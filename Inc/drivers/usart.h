/*
 * Universal Synchronous/Asynchronous Receiver Transmitter (USART) header
 * Date: Mon Oct 12 03:43:10 PM EEST 2026
 * Author: Nour Nawar <nournawar5@gmail.com>
 */

#ifndef USART_H
#define USART_H

#include <stdint.h>
#include <drivers/gpio.h>
#include <drivers/rcc.h>

// There are three available USART devices on this device
#define USART1_BASE ((volatile uint32_t *)0x40011000)
#define USART2_BASE ((volatile uint32_t *)0x40004400)
#define USART6_BASE ((volatile uint32_t *)0x40011400)

typedef struct {
	volatile uint32_t SR;
	volatile uint32_t DR;
	volatile uint32_t BRR;
	volatile uint32_t CR1;
	volatile uint32_t CR2;
	volatile uint32_t CR3;
	volatile uint32_t GTPR;
} USART_regs;

typedef enum {
	USART1,
	USART2,
	USART6
} USART_number;

typedef enum {
	USART_overrun = 2,
	USART_framing = 4,
	USART_wrong_parity = 8,
	USART_noise = 16,
	USART_empty = 32,
	USART_idle = 64,
} USART_error_t;

/*
 * These are the communication modes supported by the USART module
 */
typedef enum {
	USART_HFC,		// Hardware flow control
	USART_DMA,
	USART_multiprocessor,
	USART_sync,
	USART_smartcard,
	USART_single_wire,
	USART_IrDA,
	USART_LIN
} USART_mode;

typedef enum {
	USART_tx,
	USART_rx,
	USART_full
} USART_direction;

typedef enum {
	USART_8_bits,
	USART_9_bits
} USART_frame_length;

typedef enum {
	USART_16,
	USART_8
} USART_oversampling;

typedef enum {
	USART_none,
	USART_even,
	USART_odd
} USART_parity;

typedef struct {
	gpio_port tx_port;
	gpio_pin tx_pin;
	gpio_port rx_port;
	gpio_pin rx_pin;
} USART_pin_t;

/*
 * USART general configuration struct
 */
typedef struct {
	USART_pin_t pins;
	USART_number num;
	USART_direction direction;
	USART_frame_length frame_length;
	USART_oversampling oversampling;
	USART_parity parity;
	uint32_t baud_rate;
} usart_config_t;

/*
 * Initialize the USART module on some port/pin
 *
 * NOTE: It is the reponsibility of the application to use the right port/pin
 * 	 combination according to the board layout
 *
 * NOTE: This function ends up enabling the USART module
 *
 * Return 0 upon success and 1 otherwise
 */
uint8_t USART_init(usart_config_t * config);

/*
 * Send a character over the USART
 *
 * Return 0 upon success and 1 otherwise 
 */
uint8_t USART_send_char(usart_config_t * config, char __char);

/*
 * Receive a character (Polling)
 *
 * Check `enum USART_error_t` for possible return values
 */
uint8_t USART_receive_char(usart_config_t * config, char *__char);

#endif				// USART_H
