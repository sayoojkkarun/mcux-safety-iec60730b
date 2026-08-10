/*
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: Apache-2.0
 */

#include "iec60730b_test.h"

/*
 * Some NXP SoC register headers (pulled in transitively by the Zephyr driver
 * headers above, e.g. on RT600/RT500) define a short object-like macro "CMP"
 * for the analog comparator peripheral instance. That collides with the "CMP"
 * field of the STM register-layout struct in the iec60730b bare-metal library
 * (iec60730b_types.h), breaking its compilation.
 * So drop the macro here before the library headers are included.
 */
#ifdef CMP
#undef CMP
#endif

#include <iec60730b.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

#ifdef CONFIG_IEC60730B_TEST_AIO

LOG_MODULE_REGISTER(test_aio, CONFIG_IEC60730B_TEST_AIO_LOG_LEVEL);

/* ADC Types
 * CONFIG_ADC_MCUX_12B1MSPS_SAR  RT1050,RT1060
 * CONFIG_ADC_MCUX_ADC12         KE17Z512,KE1xZ,KE1xF
 * CONFIG_ADC_MCUX_ADC16         mcxc242,mcxc444,mcxe247,KV11,K32L2x,K22F
 * CONFIG_ADC_MCUX_GAU           RW612
 * CONFIG_ADC_MCUX_LPADC         LPC55S36,mcxaxx6,mcxa15x,RT1170
 * CONFIG_ADC_MCUX_SAR_ADC       iMX93,mcxe31b
 */

#ifdef CONFIG_ADC_MCUX_LPADC

#include <fsl_lpadc.h>

/*
 * Mirror of struct mcux_lpadc_config from zephyr/drivers/adc/adc_mcux_lpadc.c.
 * Only the first member, the peripheral base address, is needed.
 */
struct iec60730b_lpadc_config {
	ADC_Type *base;
};

/* Software trigger 0, the only trigger this test uses. */
#define AIO_LPADC_TRIGGER0      0U
#define AIO_LPADC_TRIGGER0_MASK BIT(AIO_LPADC_TRIGGER0)

/* Bit 5 of the devicetree input number selects the B side of the channel pair. */
#define AIO_LPADC_SIDE_B 0x20U

/* The conversion is polled, bound the wait so a stalled ADC cannot hang the test.
 * Must exceed the conversion time, a limit that expires early fails a healthy channel.
 */
#define AIO_LPADC_POLL_LIMIT 10000U

#endif /* CONFIG_ADC_MCUX_LPADC */

/*******************************************************************************
 * Functions
 ******************************************************************************/
int iec60730b_test_aio(const struct iec60730b_adc_channel *channel)
{
#ifndef CONFIG_ADC_MCUX_LPADC
	/* Only the LPADC is mapped to the certified FS_AIO_ conversion routines. */
	ARG_UNUSED(channel);

	return IEC60730B_TEST_NOT_SUPPORTED;
#else
	const struct iec60730b_lpadc_config *cfg = channel->spec.dev->config;
	ADC_Type *base = cfg->base;
	const uint8_t input = channel->spec.channel_cfg.input_positive;
	const uint32_t cmd_index = (uint32_t)channel->spec.channel_id + 1U;
	/* Command buffer number, 1 based, 0 would disable the trigger. */
	const uint8_t cmd = (uint8_t)cmd_index;
	uint32_t poll = AIO_LPADC_POLL_LIMIT;
	FS_RESULT adc_test_state = FS_AIO_SCAN_COMPLETE;
	lpadc_conv_trigger_config_t trigger_config;
	fs_aio_limits_t limits = {
		.low = channel->limit_low,
		.high = channel->limit_high,
	};
	fs_aio_test_a1_t aio = {
		.AdcChannel = input & ADC_CMDL_ADCH_MASK,
		.SideSelect = (input & AIO_LPADC_SIDE_B) ? 1U : 0U,
		.commandBuffer = cmd,
		.softwareTriggerEvent = AIO_LPADC_TRIGGER0_MASK,
		.state = FS_AIO_INIT,
	};
	FS_RESULT limit_ret;
	int32_t measured_mv;
	unsigned int key;
	uint32_t ie;
	bool triggered;
	int err;

	/* Check if the ADC device is ready */
	if (!adc_is_ready_dt(&channel->spec)) {
		return IEC60730B_TEST_NOT_SUPPORTED;
	}

	/* The trigger command ID is one-based and must address a real command buffer. */
	if (cmd_index > ADC_CMD_COUNT) {
		return IEC60730B_TEST_NOT_SUPPORTED;
	}

	/* FS_AIO_ReadResult_A1() shifts RESFIFO right by three, so RawResult is always the
	 * 12 bit value of a single ended standard mode conversion.
	 */
	if (channel->spec.resolution != 12U) {
		return IEC60730B_TEST_NOT_SUPPORTED;
	}

	/* FS_AIO_ReadResult_A1() reads RESFIFO unsigned, it drops the 13 bit mode sign
	 * that bit 15 carries, so a negative sample would read as a large positive one.
	 */
	if (channel->spec.channel_cfg.differential) {
		return IEC60730B_TEST_NOT_SUPPORTED;
	}

#if !(defined(FSL_FEATURE_LPADC_HAS_B_SIDE_CHANNELS) && (FSL_FEATURE_LPADC_HAS_B_SIDE_CHANNELS == 1U))
	if (aio.SideSelect != 0U) {
		/* This LPADC has no B side channels. */
		return IEC60730B_TEST_NOT_SUPPORTED;
	}
#endif

	err = adc_channel_setup_dt(&channel->spec);
	if (err < 0) {
		/* Could not setup channel */
		return IEC60730B_TEST_AIO_ERROR;
	}

	LPADC_GetDefaultConvTriggerConfig(&trigger_config);
	trigger_config.targetCommandId = cmd;

	/* The global interrupt lock only guards the register mutation below: masking the
	 * driver interrupts, retargeting software trigger 0 and kicking off the conversion
	 * must not be interleaved with the Zephyr ADC ISR. Once the driver interrupts are
	 * masked the ISR cannot touch RESFIFO, so the lock is released before the bounded
	 * poll to keep the critical section short and interrupt latency low.
	 */
	key = irq_lock();
	/* Mask whatever the Zephyr driver enabled, it is restored after the conversion. */
	ie = base->IE;
	LPADC_DisableInterrupts(base, ie);

	/* Points software trigger 0 at the command buffer, TCTRL[0].TCMD = cmd. */
	LPADC_SetConvTriggerConfig(base, AIO_LPADC_TRIGGER0, &trigger_config);

	/* InputSet_A1() ORs the channel and side into CMDL and then writes SWTRIG, which
	 * starts the conversion.
	 */
	triggered = (FS_AIO_InputSet_A1(&aio, (fs_aio_a1_t *)base) == FS_AIO_PROGRESS);
	irq_unlock(key);

	/* ReadResult_A1() polls RESFIFO and completes once its VALID bit is set, so the loop
	 * must keep calling it until then. The driver interrupts stay masked (they are
	 * restored below), so the poll runs safely without holding the global lock.
	 */
	if (triggered) {
		while ((FS_AIO_ReadResult_A1(&aio, (fs_aio_a1_t *)base) != FS_AIO_SCAN_COMPLETE) &&
		       (poll-- != 0U)) {
		}
	}

	if (aio.state != FS_AIO_SCAN_COMPLETE) {
		/* Drop a conversion that is still in flight: once the interrupts below are
		 * restored, its result would reach the driver ISR, which has no buffer on this
		 * path, and would also be consumed as the first sample of the next adc_read_dt().
		 */
		const uint32_t ctrl = base->CTRL;

		LPADC_Enable(base, false);
#if (defined(FSL_FEATURE_LPADC_FIFO_COUNT) && (FSL_FEATURE_LPADC_FIFO_COUNT == 2U))
		LPADC_DoResetFIFO0(base);
#else
		LPADC_DoResetFIFO(base);
#endif
		/* Ends the reset pulse and restores the previous enable state. */
		base->CTRL = ctrl;
	}

	key = irq_lock();
	LPADC_EnableInterrupts(base, ie);
	irq_unlock(key);

	if (aio.state != FS_AIO_SCAN_COMPLETE) {
		/* Could not read channel */
		return IEC60730B_TEST_AIO_ERROR;
	}

	/* Convert the raw result to millivolts, applying the configured channel gain
	 * and the differential resolution adjustment.
	 */

	measured_mv = (int32_t)aio.RawResult;

	err = adc_raw_to_millivolts_dt(&channel->spec, &measured_mv);
	if (err < 0) {
		/* Could not convert the raw result */
		return IEC60730B_TEST_AIO_ERROR;
	}

	LOG_DBG("input %u raw %u measured %d mV, limits %u..%u", input, aio.RawResult,
		measured_mv, limits.low, limits.high);

	/* Limits and the measured value are both in mV; the limit check is unit agnostic. */
	limit_ret = FS_AIO_LimitCheck((uint32_t)measured_mv, &limits, &adc_test_state);
	if (limit_ret != FS_PASS) {
		/* Voltage limit check did not pass, return error */
		LOG_ERR("input %u measured %d mV outside %u..%u", input, measured_mv, limits.low,
			limits.high);
		return IEC60730B_TEST_AIO_ERROR;
	}
	return IEC60730B_TEST_OK;
#endif /* CONFIG_ADC_MCUX_LPADC */
}
#endif /* CONFIG_IEC60730B_TEST_AIO */
