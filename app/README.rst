Overview
********

A minimal nanopb sample demonstrating protobuf serialization of interface test
messages on Zephyr RTOS. It encodes an ``InterfaceTestRequest``, decodes it,
runs a mocked hardware test, encodes the ``InterfaceTestResponse``, then decodes
and prints the result.

Building and Running
********************

.. code-block:: console

   west build -p always -b nrf52840dk/nrf52840

Sample Output
*************

.. code-block:: console

   00> *** Booting Zephyr OS build v4.3.0 ***
   00> [00:00:00.251,708] <inf> interface_test: === nanopb interface test sample ===
   00> [00:00:00.251,770] <inf> interface_test: Encoded request: 17 bytes
   00> [00:00:00.251,892] <inf> interface_test: Request #1: test sensor_0 via interface 1
   00> [00:00:00.251,922] <dbg> interface_test: mock_run_test: [mock] running I2C test, timeout=500 ms
   00> [00:00:00.252,197] <inf> interface_test: Response #1: device=sensor_0 result=OK msg="Test passed"
   00> [00:00:00.252,197] <inf> interface_test: === done ===