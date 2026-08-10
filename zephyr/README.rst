.. Copyright 2025-2026 NXP
.. SPDX-License-Identifier: Apache-2.0

.. _SafetyIec60730bREADME:
.. Safety IEC60730B module

###################################
Safety IEC60730B module for Zephyr
###################################

.. contents::
   :local:
   :depth: 2


******************************************
Safety IEC60730B module environment setup
******************************************

Follow these steps to set up a development environment on your machine.

#. If you haven't already, please follow
   `this guide <https://docs.zephyrproject.org/latest/develop/getting_started/index.html>`_
   to set up a Zephyr development environment and its dependencies first.

#. Get the Safety IEC60730B module. You can pick either of the options listed below.

    * **Freestanding Zephyr IEC60730B module** — pulls in only the dependencies it needs
      including Zephyr itself. Run::

            west init -m <iec60730b_repository_url> --mr <iec60730b_revision_or_branch> <folder_name>
            cd <folder_name>
            west update

    * **Included Zephyr IEC60730B module** — if you already have your Zephyr environment set up.

        * To include the Zephyr IEC60730B module, add the following entry to a Zephyr submanifest
          (e.g. ``zephyr/submanifests/iec60730b.yaml``), or add it as a West project in your
          project's ``west.yaml`` manifest:

            .. code-block:: yaml

               manifest:
                 projects:
                   - name: safety_iec60730b
                     url: <iec60730b_repository_url>
                     revision: <iec60730b_revision_or_branch>
                     path: modules/safety/iec60730b

        * Now west recognizes ``safety_iec60730b`` as a module and will include its Kconfig and
          CMakeLists.txt in the build system.

        * Then update the module::

            west update safety_iec60730b

#. Use the IEC60730B module in your application.

    * Enable the IEC60730B module in your Zephyr project ``prj.conf`` file::

        CONFIG_IEC60730B=y

    * Every safety test is enabled by default. Drop the ones you do not need with the
      ``CONFIG_IEC60730B_TEST_*`` options, for example::

        CONFIG_IEC60730B_TEST_WDOG=n

    * The user API is defined in ``modules/safety/iec60730b/zephyr/src/iec60730b_test.h``.
      Include this header in your application and call the provided functions.
      You can use the ``safety`` sample as a reference implementation, see
      `Safety IEC60730B sample README <samples/safety/README.rst>`_.

    * The module provides three HAL options for the safety tests, selected in the
      *IEC60730B Hardware Abstraction Layer (HAL) Selection* choice:

      - **NXP Vendor HAL** (``src/hal/nxp/``) — calls the certified NXP IEC60730B bare-metal
        library directly. Selected by default on NXP SoCs
        (``CONFIG_IEC60730B_HAL_NXP``).

      - **Zephyr HAL** (``src/hal/zephyr/``) — uses standard Zephyr device driver APIs
        and is more portable across vendors and boards. Selected by default on every
        other SoC. On an NXP SoC, request it explicitly with::

            CONFIG_IEC60730B_HAL_ZEPHYR=y

        .. warning::

           The Zephyr HAL is **EXPERIMENTAL**. This HAL does **NOT** use any
           vendor-certified libraries. None of the code has been certified against
           IEC 60730 Class B or any other safety standard. Users are solely responsible
           for evaluating, validating, and certifying all code for their specific
           application and target platform before use in any safety-critical product.

      - **No HAL** (``CONFIG_IEC60730B_HAL_NONE``) — only the weak implementations are
        built and every test returns ``IEC60730B_TEST_NOT_SUPPORTED``. Use this when
        supplying your own HAL: define the functions from ``iec60730b_test.h`` in your
        application and they override the weak ones at link time.

*******************************
Build and run ``safety`` sample
*******************************

See Zephyr's
`Building, Flashing and Debugging <https://docs.zephyrproject.org/latest/develop/west/build-flash-debug.html>`_
guide if you aren't familiar with it yet.

Supported boards
================

The sample ships device-tree overlays for a range of tested boards. See
`Safety IEC60730B sample README <samples/safety/README.rst>`_ for the current list, or
browse ``samples/safety/boards/`` directly.

Building
========

To **build** the sample, run from the workspace root::

    west build -p -b <board> modules/safety/iec60730b/zephyr/samples/safety

For example, to build for ``frdm_mcxa266``::

    west build -p -b frdm_mcxa266 modules/safety/iec60730b/zephyr/samples/safety

.. note::
   All paths are relative to the workspace root (where ``west.yaml`` is located).

Flashing
========

To **flash** the built image::

    west flash

****************
Folder structure
****************
::

    iec60730b/
    ├── ...
    └── zephyr/                        All Zephyr related files.
        ├── samples/
        │   └── safety/                Safety sample application.
        │       ├── boards/            Board-specific device-tree overlays.
        │       ├── src/               Sample application source code.
        │       ├── CMakeLists.txt
        │       ├── Kconfig            Sample-specific Kconfig options.
        │       ├── prj.conf           Default project configuration.
        │       ├── sample.yaml        Twister metadata and integration platforms.
        │       └── README.rst         Sample-specific documentation.
        ├── src/                       IEC60730B test subsystem source code.
        │   ├── hal/                   HAL implementations (nxp/ and zephyr/).
        │   ├── iec60730b_test.h       User API.
        │   └── iec60730b_test.c       Weak default implementations.
        ├── module.yml                 Defines module name, CMake and Kconfig locations.
        ├── CMakeLists.txt             Defines module's build process.
        ├── Kconfig                    Defines module's configuration.
        └── README.rst                 This file.
