SoftAP credentials
==================

Each camera has its own SoftAP name and passphrase. Nothing in the firmware or in
``Conf/WifiStack`` holds them. WifiStack reads them from NVS namespace ``neo_wifi``
(keys ``ssid`` and ``psk``) when Wi-Fi starts. See ``NEOCAM-SRS-WifiStack`` and
``NEOCAM-SWS-WifiStack`` for the requirements and design.

Build options
-------------

.. list-table::
   :header-rows: 1

   * - CMake cache variable
     - Development default
     - Release value
     - Effect
   * - ``NEOCAM_WIFI_PROVISIONING``
     - ``1`` (generate)
     - ``0`` (required)
     - ``1`` creates credentials on first boot if none are stored. ``0`` keeps the AP off until the factory has written them.
   * - ``NEOCAM_WIFI_LOG_CREDENTIALS``
     - ``1``
     - ``0``
     - Logs the passphrase on the serial console at every boot. The build refuses ``0`` with ``1``.

Development boards
------------------

Flash as usual. On first boot the camera creates a network called
``XIAO-Camera-XXXX`` (the last four hex digits of its SoftAP MAC) with a random
passphrase such as ``K7QD-3MZR-9WPA-HX2T``, stores it in NVS and prints it in the
serial monitor:

.. code-block:: text

   I (1602) WifiIf: AP SSID: XIAO-Camera-1A2B
   W (1603) WifiIf: AP passphrase (development logging): K7QD-3MZR-9WPA-HX2T

The same credentials are reused after every reboot and reflash. Erasing the
whole flash (``idf.py erase-flash``) creates new ones.

Factory provisioning
--------------------

Release firmware is built with ``-DNEOCAM_WIFI_PROVISIONING=0 -DNEOCAM_WIFI_LOG_CREDENTIALS=0``.
For each device:

.. code-block:: sh

   python -m pip install esp-idf-nvs-partition-gen
   esptool.py read_mac           # the SoftAP MAC is the base MAC + 1
   python TOOLCONF/provision_wifi.py --mac 24:0A:C4:12:1A:2B --bin
   esptool.py write_flash 0x9000 _out/provisioning/wifi_240AC4121A2B.bin

The tool writes the NVS CSV and image under ``_out/provisioning`` and appends
the MAC, SSID and passphrase to ``_out/provisioning/labels.csv`` for the device
label. Treat that file as a secret. ``0x9000`` and ``0x6000`` are the NVS offset
and size of the default single-app partition table; update the tool if the
partition table changes.

Known limits
------------

* NVS is not encrypted yet, so someone with the device and a USB cable can read
  the passphrase. Flash and NVS encryption need eFuse programming, which cannot
  be undone, and are a separate release task.
* The passphrase cannot be changed from the web interface yet.
