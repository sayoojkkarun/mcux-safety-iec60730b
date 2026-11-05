/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdint.h>

#include <cmsis_core.h>
#include <zephyr/irq.h>
#include <zephyr/safety/safety_test.h>
#include <zephyr/sys/util.h>

#include "st_common.h"

#if defined(CONFIG_IEC60730B_TEST_CPU) || defined(CONFIG_IEC60730B_TEST_FPU)
/*
 * The HAL loads test patterns into the stack pointers, BASEPRI and PRIMASK.
 * Hold both masks so no interrupt lands while they are wrong.
 */
static int run_masked(int (*fn)(void))
{
	unsigned int key = irq_lock();
	uint32_t primask = __get_PRIMASK();
	int ret;

	__disable_irq();
	ret = fn();
	__set_PRIMASK(primask);
	irq_unlock(key);

	return ret;
}
#endif

#ifdef CONFIG_IEC60730B_TEST_CPU
static int cpu_run(const struct safety_test_context *ctx)
{
	ARG_UNUSED(ctx);

	return st_result(run_masked(iec60730b_test_cpu), -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_cpu, SAFETY_TEST_CAT_CPU, SAFETY_TEST_LEVEL_EARLY, 0,
		   ST_BOOT_RUNTIME | SAFETY_TEST_FLAG_CRITICAL, cpu_run, "CPU registers");
#endif

#ifdef CONFIG_IEC60730B_TEST_FPU
static int fpu_run(const struct safety_test_context *ctx)
{
	ARG_UNUSED(ctx);

	return st_result(run_masked(iec60730b_test_fpu), -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_fpu, SAFETY_TEST_CAT_CPU, SAFETY_TEST_LEVEL_EARLY, 1,
		   ST_BOOT_RUNTIME | SAFETY_TEST_FLAG_CRITICAL, fpu_run, "FPU registers");
#endif

#ifdef CONFIG_IEC60730B_TEST_PC
static int pc_run(const struct safety_test_context *ctx)
{
	ARG_UNUSED(ctx);

	return st_result(iec60730b_test_pc(), -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_pc, SAFETY_TEST_CAT_CPU, SAFETY_TEST_LEVEL_EARLY, 2,
		   ST_BOOT_RUNTIME | SAFETY_TEST_FLAG_CRITICAL, pc_run, "Program counter");
#endif
