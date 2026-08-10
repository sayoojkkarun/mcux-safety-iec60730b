/*
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: Apache-2.0
 */

#include "iec60730b_test.h"
#include <errno.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

#ifdef CONFIG_IEC60730B_TEST_AIO

LOG_MODULE_REGISTER(test_aio, CONFIG_IEC60730B_TEST_AIO_LOG_LEVEL);

int iec60730b_test_aio(const struct iec60730b_adc_channel *channel)
{
	/* Drivers resolving above 16 bit store one sample per 32 bit word. */
	const bool wide_sample = channel->spec.resolution > 16U;
	union {
		uint16_t narrow;
		int32_t wide;
	} buf = {0};
	struct adc_sequence sequence = {
		.buffer = &buf,
		/* buffer size in bytes */
		.buffer_size = wide_sample ? sizeof(buf.wide) : sizeof(buf.narrow),
	};
	int32_t measured_mv;
	int32_t raw;
	int err;

	/* Check if the ADC device is ready */
	if (!adc_is_ready_dt(&channel->spec)) {
		return IEC60730B_TEST_NOT_SUPPORTED;
	}

	err = adc_channel_setup_dt(&channel->spec);
	if (err == -ENOTSUP) {
		/* Driver cannot apply this channel configuration */
		return IEC60730B_TEST_NOT_SUPPORTED;
	}
	if (err < 0) {
		/* Could not setup channel */
		return IEC60730B_TEST_AIO_ERROR;
	}

	/* Take channel, resolution and oversampling from the devicetree spec */
	err = adc_sequence_init_dt(&channel->spec, &sequence);
	if (err == -ENOTSUP) {
		/* Channel is not described in devicetree */
		return IEC60730B_TEST_NOT_SUPPORTED;
	}
	if (err < 0) {
		/* Could not initialize the sequence */
		return IEC60730B_TEST_AIO_ERROR;
	}

	/* Read ADC conversion measurement on the ADC channel from sequence structure */
	err = adc_read_dt(&channel->spec, &sequence);
	if (err < 0) {
		/* Could not read channel */
		return IEC60730B_TEST_AIO_ERROR;
	}

	/* A differential sample is signed, a 16 bit driver stores it as int16_t. */
	if (wide_sample) {
		raw = buf.wide;
	} else if (channel->spec.channel_cfg.differential) {
		raw = (int16_t)buf.narrow;
	} else {
		raw = buf.narrow;
	}

	/* Convert the raw result to millivolts, applying the configured channel gain
	 * and the differential resolution adjustment.
	 */
	measured_mv = raw;

	err = adc_raw_to_millivolts_dt(&channel->spec, &measured_mv);
	if (err < 0) {
		/* Could not convert the raw result */
		return IEC60730B_TEST_AIO_ERROR;
	}

	LOG_DBG("input %u raw %d measured %d mV, limits %u..%u",
		channel->spec.channel_cfg.input_positive, raw, measured_mv, channel->limit_low,
		channel->limit_high);

	/* Check if the measured voltage is within the allowed [low, high] limits
	 * (inclusive on both bounds).
	 */
	if ((measured_mv < (int32_t)channel->limit_low) ||
	    (measured_mv > (int32_t)channel->limit_high)) {
		LOG_ERR("input %u measured %d mV outside %u..%u",
			channel->spec.channel_cfg.input_positive, measured_mv, channel->limit_low,
			channel->limit_high);
		return IEC60730B_TEST_AIO_ERROR;
	}

	return IEC60730B_TEST_OK;
}
#endif /* CONFIG_IEC60730B_TEST_AIO */
