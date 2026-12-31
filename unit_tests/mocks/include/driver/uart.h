///
/// @file uart.h
/// @brief Native UART transmit interface for motor register tests.
/// License: GPL-3.0-or-later
///

#pragma once

#include <stddef.h>
#include <stdint.h>

typedef int uart_port_t;

int uart_write_bytes(uart_port_t port, const uint8_t *data, size_t size);

// End of file.
