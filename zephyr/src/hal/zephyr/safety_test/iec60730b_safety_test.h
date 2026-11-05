/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef IEC60730B_SAFETY_TEST_H_
#define IEC60730B_SAFETY_TEST_H_

#include <stdint.h>

#include <zephyr/kernel.h>

#define IEC60730B_SAFETY_TEST_GUARD_WORDS (CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_SIZE / 4)

/* Thread stack with guard words on both sides, checked by iec60730b_stack. */
struct iec60730b_guarded_stack {
	uint32_t guard_lo[IEC60730B_SAFETY_TEST_GUARD_WORDS];
	K_KERNEL_STACK_MEMBER(stack, CONFIG_IEC60730B_SAFETY_TEST_STACK_SIZE);
	uint32_t guard_hi[IEC60730B_SAFETY_TEST_GUARD_WORDS];
};

extern struct iec60730b_guarded_stack iec60730b_safety_stack;

#endif /* IEC60730B_SAFETY_TEST_H_ */
