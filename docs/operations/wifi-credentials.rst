Wi-Fi credentials
=================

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

Home network
------------

The camera can also join your home Wi-Fi, next to its own network. A phone on
the home network then shows the camera and keeps its Internet access. The
requirements are in ``NEOCAM-SRS-HomeNetwork``
(:doc:`../requirements/software-requirements-home-network`).

#. Join the camera's own network and open http://192.168.4.1/.
#. Open "Home Wi-Fi", enter the name and passphrase of your network and press
   "Join". The phone may lose the camera's network for a few seconds while the
   camera changes channel.
#. Wait until the dashboard shows the network name and an address such as
   ``http://192.168.1.57/``. If it shows "passphrase rejected" or "network
   not found", correct the entry and press "Join" again.
#. Move the phone back to the home network and open that address.

The camera stores the network in NVS (namespace ``neo_wifi``, keys
``sta_ssid`` and ``sta_psk``) and joins it again after every restart. Its own
network stays on. "Forget" erases the record. Erasing the whole flash, or
writing a factory provisioning image, also removes it.

The serial log shows the home network name and the address the camera
received, never the passphrase. For example:

.. code-block:: text

   I (1650) WifiIf: Home network: MyHome
   I (4210) WifiIf: Home network joined, address 192.168.1.57

The home network needs 2.4 GHz and WPA2-Personal or WPA3-Personal. While it is
out of reach the camera tries again every 30 seconds, or every two minutes
while a phone uses the camera's own network.

Known limits
------------

* The web interface has no sign-in. On the home network, every device on that
  network can watch the picture and change settings, including the home
  network itself. Join only networks whose devices you trust.
* The home network passphrase is sent to the camera over plain HTTP. Enter it
  while connected to the camera's own network, which is encrypted.
* The camera has no name on the home network. Use the address the dashboard
  shows; the router may change it.

* NVS is not encrypted yet, so someone with the device and a USB cable can read
  the passphrase. Flash and NVS encryption need eFuse programming, which cannot
  be undone, and are a separate release task.
* The passphrase cannot be changed from the web interface yet.
