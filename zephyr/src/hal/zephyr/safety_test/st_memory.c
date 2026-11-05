/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stddef.h>
#include <stdint.h>

#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/linker/linker-defs.h>
#include <zephyr/safety/safety_test.h>
#include <zephyr/sys/util.h>

#include "iec60730b_safety_test.h"
#include "st_common.h"

BUILD_ASSERT((CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_SIZE % 8) == 0,
	     "guard size must keep the stack 8 byte aligned");
BUILD_ASSERT(offsetof(struct iec60730b_guarded_stack, stack) ==
		     SIZEOF_FIELD(struct iec60730b_guarded_stack, guard_lo),
	     "padding below the guarded stack");
BUILD_ASSERT(offsetof(struct iec60730b_guarded_stack, guard_hi) ==
		     offsetof(struct iec60730b_guarded_stack, stack) +
			     SIZEOF_FIELD(struct iec60730b_guarded_stack, stack),
	     "padding above the guarded stack");

struct iec60730b_guarded_stack iec60730b_safety_stack;

#ifdef CONFIG_IEC60730B_TEST_FLASH_CRC32
static volatile const uint32_t flash_crc_expected = CONFIG_IEC60730B_SAFETY_TEST_FLASH_CRC;

static int flash_run(const struct safety_test_context *ctx)
{
	uint32_t expected = flash_crc_expected;

	ARG_UNUSED(ctx);

	if (expected == 0U) {
		return -ENODATA;
	}

	return st_result(iec60730b_test_flash_crc32(__text_region_start,
						    (size_t)(__text_region_end -
							     __text_region_start),
						    expected),
			 -EILSEQ);
}

/* Not critical until a CRC is configured, so a first pass build still boots. */
#define FLASH_FLAGS                                                                                \
	(ST_BOOT_RUNTIME |                                                                         \
	 ((CONFIG_IEC60730B_SAFETY_TEST_FLASH_CRC != 0) ? SAFETY_TEST_FLAG_CRITICAL : 0))

SAFETY_TEST_DEFINE(iec60730b_flash, SAFETY_TEST_CAT_FLASH, SAFETY_TEST_LEVEL_PRE_KERNEL_1, 0,
		   FLASH_FLAGS, flash_run, "CRC-32 over the text region");
#endif

#ifdef CONFIG_IEC60730B_TEST_RAM
static int ram_run(const struct safety_test_context *ctx)
{
	static uint8_t area[CONFIG_IEC60730B_SAFETY_TEST_RAM_SIZE] __aligned(4);
	static uint8_t backup[CONFIG_IEC60730B_SAFETY_TEST_RAM_BACKUP_SIZE] __aligned(4);

	ARG_UNUSED(ctx);

	return st_result(iec60730b_test_ram_march_c(area, sizeof(area), backup, sizeof(backup)),
			 -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_ram, SAFETY_TEST_CAT_RAM, SAFETY_TEST_LEVEL_PRE_KERNEL_2, 0,
		   ST_BOOT_RUNTIME | SAFETY_TEST_FLAG_CRITICAL, ram_run,
		   "March C over a scratch buffer");
#endif

#ifdef CONFIG_IEC60730B_TEST_STACK
static int stack_guard_init(void)
{
	(void)iec60730b_test_stack_init(iec60730b_safety_stack.stack,
					sizeof(iec60730b_safety_stack.stack),
					CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_SIZE,
					CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_PATTERN);

	return 0;
}

SYS_INIT(stack_guard_init, PRE_KERNEL_1, 0);

static int stack_run(const struct safety_test_context *ctx)
{
	ARG_UNUSED(ctx);

	return st_result(iec60730b_test_stack(iec60730b_safety_stack.stack,
					      sizeof(iec60730b_safety_stack.stack),
					      CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_SIZE,
					      CONFIG_IEC60730B_SAFETY_TEST_STACK_GUARD_PATTERN),
			 -EIO);
}

SAFETY_TEST_DEFINE(iec60730b_stack, SAFETY_TEST_CAT_STACK, SAFETY_TEST_LEVEL_APPLICATION, 0,
		   SAFETY_TEST_FLAG_RUNTIME_OK | SAFETY_TEST_FLAG_CRITICAL, stack_run,
		   "Guard words around the guarded stack");
#endif
