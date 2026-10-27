/*
 * Universal Synchronous/Asynchronous Receiver Transmitter (USART) module
 * Date: Mon Oct 12 03:43:10 PM EEST 2026
 * Author: Nour Nawar <nournawar5@gmail.com>
 */

#include <drivers/usart.h>
#include "internal/ds.h"
#include "internal/helpers.h"

static uint8_t USART_BRG_init(uint32_t baud_rate, usart_config_t * config);

/*
 * USART lookup table
 * The bit_position field denotes the USART driving bus
 */
static const peripheral_reg_t usart_lookup_table[] = {
	[USART1] = {USART1_BASE, APB2},
	[USART2] = {USART2_BASE, APB1},
	[USART6] = {USART6_BASE, APB2}
};

/*
 * Initialize the USART module on some port/pin
 *
 * NOTE: It is the reponsibility of the application to use the right port/pin
 * 	 combination according to the board layout
 *
 * NOTE: This function ends up enabling the USART module
 *
 * NOTE: This function is intended for general UART use. For specifc modes,
 * 	 refer to `USART_init_mode`
 *
 * Return 0 upon success and 1 otherwise
 */
uint8_t USART_init(usart_config_t *config)
{
	gpio_mode usart_mode;
	if (config == 0)
		return 1;
	if (GPIO_chk_inv(config->pins.tx_port, config->pins.tx_pin))
		return 1;
	if (GPIO_chk_inv(config->pins.rx_port, config->pins.rx_pin))
		return 1;
	if (config->num > USART6 || config->direction > USART_full
	    || config->frame_length > USART_9_bits
	    || config->oversampling > USART_8)
		return 1;
	if (config->parity > USART_odd)
		return 1;

	if (config->num == USART1 || config->num == USART2)
		usart_mode = GPIO_af7;
	else
		usart_mode = GPIO_af8;

	USART_regs *reg = (USART_regs *) (usart_lookup_table[config->num].enr);

	// Set up the clock
	peripheral_t usart_num = USART1_p + config->num;

	if (RCC_enable_peripheral(usart_num))
		return 1;

	// Set oversampling
	reg->CR1 = (reg->CR1 & ~(1 << 15)) | (config->oversampling << 15);
	// Set word length
	reg->CR1 = (reg->CR1 & ~(1 << 12)) | (config->frame_length << 12);
	// Set parity
	reg->CR1 =
	    (reg->CR1 & ~(1 << 10)) | ((config->parity > USART_none) << 10);
	reg->CR1 =
	    (reg->CR1 & ~(1 << 9)) | ((config->parity > USART_even) << 9);

	// Set up direction
	switch (config->direction) {
	case (USART_tx):
		reg->CR1 = (reg->CR1 & ~(1 << 3)) | (1 << 3);
		break;
	case (USART_rx):
		reg->CR1 = (reg->CR1 & ~(1 << 2)) | (1 << 2);
		break;
	case (USART_full):
		reg->CR1 = (reg->CR1 & ~(1 << 3)) | (1 << 3);
		reg->CR1 = (reg->CR1 & ~(1 << 2)) | (1 << 2);
		break;
	default:
		return 1;
	}

	// Set up the baud rate
	if (USART_BRG_init(config->baud_rate, config))
		return 1;

	reg->CR1 |= 1 << 13;

	// Set up the GPIO AF pin
	gpio_config_t gpio = {
		// GPIO mode
		.mode = usart_mode,
		// push pull or open drain
		.out_type = GPIO_PP,
		// speed
		.out_speed = GPIO_high,
		//internal push/pull resistor used
		.resistor_mode = GPIO_pull_up
	};

	if (GPIO_init(config->pins.tx_port, config->pins.tx_pin, &gpio))
		return 1;
	if (GPIO_init(config->pins.rx_port, config->pins.rx_pin, &gpio))
		return 1;

	return 0;
}

/*
 * Send a character over the USART
 *
 * Return 0 upon success and 1 otherwise 
 */
uint8_t USART_send_char(usart_config_t *config, char __char)
{
	USART_regs *reg = (USART_regs *) (usart_lookup_table[config->num].enr);

	reg->CR1 |= 1 << 3;
	reg->DR = (__char) & 0xFF;

	while (!((reg->SR >> 6) & 1)) {
		/* TODO: Some timer would be nice */
	}

	return 0;
}

/*
 * Receive a character (Polling)
 *
 * Check `enum USART_error_t` for possible return values
 */
uint8_t USART_receive_char(usart_config_t *config, char *__char)
{
	USART_error_t err = 0;

	if (__char == 0)
		return 1;
	if (GPIO_chk_inv(config->pins.tx_port, config->pins.tx_pin))
		return 1;
	if (GPIO_chk_inv(config->pins.rx_port, config->pins.rx_pin))
		return 1;

	USART_regs *reg = (USART_regs *) (usart_lookup_table[config->num].enr);

	reg->CR1 |= 1 << 2;

	while (!((reg->SR >> 5) & 0x1)) {
		/* TODO: A counter */
	}

	*__char = reg->DR & 0xFF;

	if (reg->SR & 0x1)
		err |= USART_wrong_parity;
	if ((reg->SR >> 1) & 0x1)
		err |= USART_framing;
	if ((reg->SR >> 1) & 0x1)
		err |= USART_noise;
	if ((reg->SR >> 1) & 0x1)
		err |= USART_overrun;

	return err;
}

/* Helper
 *
 * Initialize the BRG
 *
 * baud_rate: in bits/second
 * number: The USART number (see usart.h)
 *
 * Return 0 upon success and 1 otherwise
 */
static uint8_t USART_BRG_init(uint32_t baud_rate, usart_config_t *config)
{
	if (baud_rate == 0 || config == 0)
		return 1;

	uint32_t frequency = 0;
	bus_t bus = usart_lookup_table[config->num].bit_position;
	USART_regs *reg = (USART_regs *) (usart_lookup_table[config->num].enr);
	uint32_t oversampling = config->oversampling;

	if (RCC_get_bus_clkout(&frequency, bus))
		return 1;

	// The direct formula:
	// USARTDIV = frequency / (baud_rate * (2 - sampling) * 8);

	// The first 4 bits of the BRR register should contain the fraction
	// while the next 12 bits contain the mantissa

	int N = frequency / baud_rate;

	// If the oversampling bit (OVER8) is set, then N should be multiplied
	// by 8 or shift-lefted by 3. Same idea with the bit cleared
	// In case of the fraction, the 4th bit should be cleared in the case
	// oversampling is set to 8 (OVER8 set)
	uint32_t mantissa = N >> (4 - oversampling);
	uint32_t fraction = N & (0xF >> oversampling);

	// Check for overflow
	if ((mantissa == 0) || (fraction > 0xFFF))
		return 1;

	reg->BRR = (mantissa << 4) | fraction;

	return 0;
}
