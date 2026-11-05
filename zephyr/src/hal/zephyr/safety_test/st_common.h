/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef IEC60730B_ST_COMMON_H_
#define IEC60730B_ST_COMMON_H_

#include <errno.h>

#include <zephyr/safety/safety_test.h>

#include <iec60730b_test.h>

#define ST_BOOT_RUNTIME (SAFETY_TEST_FLAG_BOOT_OK | SAFETY_TEST_FLAG_RUNTIME_OK)

static inline int st_result(int hal_ret, int fault)
{
	if (hal_ret == IEC60730B_TEST_OK) {
		return 0;
	}

	if (hal_ret == IEC60730B_TEST_NOT_SUPPORTED) {
		return -ENOTSUP;
	}

	return fault;
}

#endif /* IEC60730B_ST_COMMON_H_ */
