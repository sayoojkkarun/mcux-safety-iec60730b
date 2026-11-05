/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdbool.h>

#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/safety/safety_test.h>
#include <zephyr/sys/util.h>

#include "st_common.h"

#ifdef CONFIG_IEC60730B_TEST_DIO

#if !DT_NODE_EXISTS(DT_ALIAS(iec60730b_dio_in)) || !DT_NODE_EXISTS(DT_ALIAS(iec60730b_dio_out))
#error "IEC60730B DIO tests need iec60730b-dio-in and iec60730b-dio-out aliases"
#endif

static int dio_in_run(const struct safety_test_context *ctx)
{
	static const struct gpio_dt_spec pin = GPIO_DT_SPEC_GET(DT_ALIAS(iec60730b_dio_in), gpios);
	static bool configured;
	int ret;

	ARG_UNUSED(ctx);

	if (!configured) {
		if (!gpio_is_ready_dt(&pin)) {
			return -ENODEV;
		}

		ret = gpio_pin_configure_dt(&pin, GPIO_INPUT);
		if (ret < 0) {
			return ret;
		}

		configured = true;
	}

	/* An idle input sits at its inactive level, which is high when active low. */
	return st_result(iec60730b_test_dio_input(pin.port, pin.pin,
						  (pin.dt_flags & GPIO_ACTIVE_LOW) != 0U),
			 -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_dio_in, SAFETY_TEST_CAT_GPIO, SAFETY_TEST_LEVEL_APPLICATION, 10,
		   ST_BOOT_RUNTIME, dio_in_run, "Input pin reads its idle level");

static int dio_out_run(const struct safety_test_context *ctx)
{
	static const struct gpio_dt_spec pin =
		GPIO_DT_SPEC_GET(DT_ALIAS(iec60730b_dio_out), gpios);
	static bool configured;
	int ret;

	ARG_UNUSED(ctx);

	if (!configured) {
		if (!gpio_is_ready_dt(&pin)) {
			return -ENODEV;
		}

		ret = gpio_pin_configure_dt(&pin, GPIO_OUTPUT_INACTIVE);
		if (ret < 0) {
			return ret;
		}

		configured = true;
	}

	return st_result(iec60730b_test_dio_output(pin.port, pin.pin), -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_dio_out, SAFETY_TEST_CAT_GPIO, SAFETY_TEST_LEVEL_APPLICATION, 11,
		   ST_BOOT_RUNTIME, dio_out_run, "Output pin drives and reads back");
#endif
