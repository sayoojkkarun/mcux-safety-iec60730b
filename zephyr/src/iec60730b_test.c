/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: Apache-2.0
 */

#include "iec60730b_test.h"

__weak int iec60730b_test_cpu(void)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_fpu(void)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_ram_march_c(uint8_t *ram, size_t ram_size, uint8_t *backup,
				      size_t backup_size)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_ram_march_x(uint8_t *ram, size_t ram_size, uint8_t *backup,
				      size_t backup_size)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_pc(void)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_stack_init(void *stack_start, size_t stack_size, size_t guard_size,
				     uint32_t guard_pattern)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_stack(void *stack_start, size_t stack_size, size_t guard_size,
				uint32_t guard_pattern)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_flash_crc16(const void *start, size_t size, uint16_t crc_expected)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_flash_crc32(const void *start, size_t size, uint32_t crc_expected)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_dio_input(const struct device *port, gpio_pin_t pin,
				    bool pin_expected_value)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_dio_output(const struct device *port, gpio_pin_t pin)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_clock_init(const struct device *counter, uint32_t timer_period_ms,
				     uint32_t tolerance_percent)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_clock(void)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_aio(const struct iec60730b_adc_channel *channel)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}

__weak int iec60730b_test_wdog(const struct device *wdog, uint32_t wdog_timeout_ms,
			       const struct device *counter, uint32_t tolerance_percent)
{
	return IEC60730B_TEST_NOT_SUPPORTED;
}
