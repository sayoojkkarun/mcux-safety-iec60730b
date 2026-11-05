/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdbool.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/safety/safety_test.h>
#include <zephyr/sys/util.h>

#include "st_common.h"

#if defined(CONFIG_IEC60730B_TEST_WDOG) || defined(CONFIG_IEC60730B_TEST_CLOCK)

#if !DT_NODE_EXISTS(DT_ALIAS(iec60730b_counter))
#error "IEC60730B clock and watchdog tests need an iec60730b-counter alias"
#endif

BUILD_ASSERT(CONFIG_SAFETY_TEST_INIT_PRIORITY > CONFIG_COUNTER_INIT_PRIORITY,
	     "safety tests must run after the counter driver is up");

static const struct device *const counter_dev = DEVICE_DT_GET(DT_ALIAS(iec60730b_counter));

#endif

#ifdef CONFIG_IEC60730B_TEST_WDOG

#if !DT_NODE_EXISTS(DT_ALIAS(watchdog0))
#error "IEC60730B watchdog test needs a watchdog0 alias"
#endif

static int wdog_run(const struct safety_test_context *ctx)
{
	const struct device *wdog = DEVICE_DT_GET(DT_ALIAS(watchdog0));

	ARG_UNUSED(ctx);

	if (!device_is_ready(wdog) || !device_is_ready(counter_dev)) {
		return -ENODEV;
	}

	/* Unless this boot follows a watchdog reset, this never returns. */
	return st_result(iec60730b_test_wdog(wdog, CONFIG_IEC60730B_SAFETY_TEST_WDOG_TIMEOUT_MS,
					     counter_dev,
					     CONFIG_IEC60730B_SAFETY_TEST_WDOG_TOLERANCE_PCT),
			 -ERANGE);
}

/* Priority 0 so it runs before the clock test starts resetting the counter. */
SAFETY_TEST_DEFINE(iec60730b_wdog, SAFETY_TEST_CAT_WATCHDOG, SAFETY_TEST_LEVEL_POST_KERNEL, 0,
		   SAFETY_TEST_FLAG_BOOT_OK | SAFETY_TEST_FLAG_DESTRUCTIVE |
			   SAFETY_TEST_FLAG_CRITICAL,
		   wdog_run, "Watchdog resets the chip on time");
#endif

#ifdef CONFIG_IEC60730B_TEST_CLOCK
static int clock_run(const struct safety_test_context *ctx)
{
	static bool started;
	int ret;

	ARG_UNUSED(ctx);

	if (!started) {
		if (!device_is_ready(counter_dev)) {
			return -ENODEV;
		}

		ret = iec60730b_test_clock_init(counter_dev,
						CONFIG_IEC60730B_SAFETY_TEST_CLOCK_PERIOD_MS,
						CONFIG_IEC60730B_SAFETY_TEST_CLOCK_TOLERANCE_PCT);
		if (ret != IEC60730B_TEST_OK) {
			return st_result(ret, -EIO);
		}

		started = true;

		/* The HAL reports a pass until its first period has been measured. */
		k_msleep(CONFIG_IEC60730B_SAFETY_TEST_CLOCK_PERIOD_MS + 1);
	}

	return st_result(iec60730b_test_clock(), -ERANGE);
}

SAFETY_TEST_DEFINE(iec60730b_clock, SAFETY_TEST_CAT_CLOCK, SAFETY_TEST_LEVEL_POST_KERNEL, 10,
		   ST_BOOT_RUNTIME | SAFETY_TEST_FLAG_CRITICAL, clock_run,
		   "Counter rate against the system timer");
#endif
