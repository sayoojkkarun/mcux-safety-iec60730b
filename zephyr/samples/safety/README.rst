.. Copyright 2025-2026 NXP
.. SPDX-License-Identifier: Apache-2.0

.. _SafetyIec60730bSampleREADME:

###################################
Safety IEC60730B sample for Zephyr
###################################

Demonstrates the Safety IEC60730B module functionality for safety-critical applications.

.. contents::
   :local:
   :depth: 2


Overview
********

This sample demonstrates the use of the Safety IEC60730B module within the Zephyr RTOS environment.
The IEC 60730-1 standard defines safety requirements for automatic electrical controls used in
household appliances and similar equipment. Class B covers the software fault-detection measures
implemented here.

The sample implements various safety tests including:

* CPU register tests
* Floating Point Unit (FPU) register tests
* Program Counter (PC) tests
* RAM tests (March C, March X)
* Flash/ROM tests (CRC16, CRC32)
* Stack integrity tests
* Watchdog tests
* Clock frequency tests
* Analog-to-Digital Converter (ADC) tests
* Digital I/O tests

These tests help ensure the microcontroller operates correctly and can detect hardware failures that
could compromise safety in appliances and industrial control systems.

See `Safety IEC60730B module README <../../README.rst>`_ for module setup, the west manifest
entry and the user API.

Requirements
************

The following boards are supported out of the box with device-tree overlays:

* ``frdm_imxrt1186/mimxrt1186/cm33``
* ``frdm_mcxa153``
* ``frdm_mcxa156``
* ``frdm_mcxa266``
* ``frdm_mcxa344``
* ``frdm_mcxc444``
* ``frdm_mcxn236``
* ``frdm_mcxn947/mcxn947/cpu0``
* ``frdm_mcxw23``
* ``frdm_rw612``
* ``lpcxpresso55s06``
* ``lpcxpresso55s16``
* ``lpcxpresso55s28``
* ``lpcxpresso55s36``
* ``lpcxpresso55s69/lpc55s69/cpu0``
* ``mimxrt1170_evk/mimxrt1176/cm7``
* ``nrf54l15dk/nrf54l15/cpuapp``

Building and Running
********************

Build and flash the sample as follows, changing ``frdm_mcxa266`` for your board:

.. code-block:: console

   west build -p -b frdm_mcxa266 modules/safety/iec60730b/zephyr/samples/safety
   west flash

After flashing, the application will:

1. Execute the start-up safety tests: CPU, FPU, RAM (March C), PC and Flash CRC16/CRC32.
2. Run the watchdog test, which deliberately lets the watchdog expire and reset the SoC.
   The device therefore boots a second time, repeats the start-up tests and this time
   reports the watchdog result. Seeing the banner twice is expected.
3. Initialize the stack and clock tests and run the ADC (AIO) channel tests.
4. Begin periodic runtime safety tests in the safety thread.
5. Start the user application.
6. Indicate safety status through blinking LED indicator (if available).

HAL Selection
*************

The tests are provided by one of three HAL implementations, selected in the *IEC60730B
Hardware Abstraction Layer (HAL) Selection* choice:

* ``CONFIG_IEC60730B_HAL_NXP`` — the certified NXP IEC60730B bare-metal library.
  Default on NXP SoCs.
* ``CONFIG_IEC60730B_HAL_ZEPHYR`` — portable implementation built on standard Zephyr
  driver APIs. Default on every other SoC, including ``nrf54l15dk/nrf54l15/cpuapp``.
* ``CONFIG_IEC60730B_HAL_NONE`` — no HAL. Every test returns
  ``IEC60730B_TEST_NOT_SUPPORTED``, for bringing up a custom HAL.

To build against the Zephyr HAL on an NXP SoC, add to ``prj.conf``::

   CONFIG_IEC60730B_HAL_ZEPHYR=y

.. warning::

   The Zephyr HAL is **EXPERIMENTAL**. It does **NOT** use any vendor-certified
   libraries. None of the code has been certified against IEC 60730 Class B or any other
   safety standard. Users are solely responsible for evaluating, validating, and
   certifying all code for their specific application and target platform before
   use in any safety-critical product.

Configuration
*************

Which tests are built comes from the module's ``CONFIG_IEC60730B_TEST_*`` options.
The sample adds its own ``CONFIG_APP_SAFETY_*`` and ``CONFIG_APP_MAIN_*`` options for the
safety thread, the error action, the test buffers and logging. Run ``west build -t menuconfig``
and open *Application Safety Configuration* to browse them with their help text.

Sample Output
*************

The console output will show the safety test execution status. The banner appears twice because
the watchdog test resets the SoC, see step 2 of `Building and Running`_. The GPIO addresses and
the number of ADC channels come from the board overlay, so they differ between boards:

.. code-block:: console

   *** Booting Zephyr OS build v4.4.0-10048-gb04994206c69 ***
   safety: Perform startup safety tests:
   safety: == Executing Start-up tests ==
   safety: - PASS - CPU Registers test
   safety: - PASS - FPU Registers test
   safety: - PASS - RAM MARCH C test
   safety: - PASS - PC test
   safety: - PASS - Flash CRC16 test
   safety: - PASS - Flash CRC32 test
   main: Set up button at gpio@40103000 pin 7
   main: Set up led at gpio@40105000 pin 18
   *** Booting Zephyr OS build v4.4.0-10048-gb04994206c69 ***
   safety: Perform startup safety tests:
   safety: == Executing Start-up tests ==
   safety: - PASS - CPU Registers test
   safety: - PASS - FPU Registers test
   safety: - PASS - RAM MARCH C test
   safety: - PASS - PC test
   safety: - PASS - Flash CRC16 test
   safety: - PASS - Flash CRC32 test
   safety: - PASS - Watchdog test
   safety: - PASS - Stack test initialization
   safety: - PASS - Clock test initialization
   safety: - PASS - AIO channel 0 test
   safety: - PASS - AIO channel 1 test
   safety: - PASS - AIO channel 2 test
   safety: Task WDT channel 0 added with timeout 10000 ms
   main: LED state: OFF
   safety: Safety test thread started
   safety: == Executing Run-time tests ==
   safety: - PASS - CPU Registers test
   safety: - PASS - FPU Registers test
   safety: - PASS - RAM MARCH X test
   safety: - PASS - PC test
   safety: - PASS - Stack test
   safety: - PASS - Flash CRC16 test
   safety: - PASS - Flash CRC32 test
   safety: - PASS - DIO Input test
   safety: - PASS - DIO Output test
   safety: - PASS - Clock test
   safety: - PASS - AIO channel 0 test
   safety: - PASS - AIO channel 1 test
   safety: - PASS - AIO channel 2 test
   main: LED state: ON

Debugging
*********

To prevent failures during debugging, disable the time-sensitive tests (watchdog, clock
test and task watchdog) in your ``prj.conf`` or board configuration::

   CONFIG_APP_SAFETY_TASK_WATCHDOG=n
   CONFIG_IEC60730B_TEST_CLOCK=n
   CONFIG_IEC60730B_TEST_WDOG=n

Safety Considerations
*********************

When using this sample in safety-critical applications:

* Configure appropriate test intervals based on your safety requirements
  (``CONFIG_APP_SAFETY_PERIOD_MS``).
* Implement proper error handling and safe state transitions. On a failed test the sample
  halts in an infinite loop (``CONFIG_APP_SAFETY_ERROR_ACTION_INFINITE_LOOP``, the default),
  resets the SoC (``CONFIG_APP_SAFETY_ERROR_ACTION_RESET``), or only logs the error and
  continues (``CONFIG_APP_SAFETY_ERROR_ACTION_CONTINUE``). The last one takes no protective
  action and is meant for development and debugging only, not for production safety use.
* Consider certification requirements for your specific application domain.
* Validate the complete system including this safety test subsystem implementation.

For production use, consult the NXP Safety IEC60730B library documentation and
consider engaging with safety certification experts.

References
**********

* `IEC 60730-1 Standard <https://webstore.iec.ch/publication/66089>`_
* `NXP IEC 60730 Class B library <https://www.nxp.com/applications/technologies/functional-safety/iec-60730-safety-standard-for-household-appliances>`_
* `Zephyr Safety Documentation <https://docs.zephyrproject.org/latest/safety/>`_
