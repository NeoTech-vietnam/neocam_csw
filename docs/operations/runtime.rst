NeoCam runtime reference
========================

Build and workspace instructions are in the integration README. This preserves
the original demo behavior and historical hardware evidence.

ESP-IDF **6.0.1**, XIAO ESP32-S3 Sense / OV3660, JPEG preview and full-resolution
photos over a local SoftAP.
The demo is organized as ApplicationLayer → hand-written RTE → BSW. Camera,
Wi-Fi, HTTP and FreeRTOS types stay behind BSW interfaces. This is the documented
AUTOSAR R24-11 adaptation profile in :doc:`/architecture/architecture`, not
a complete AUTOSAR implementation.

Build and flash
---------------

Open an **ESP-IDF 6.0.1** terminal (or source that SDK's ``export.sh``), then:

.. code:: sh

   idf.py -B _build/esp32s3 build
   idf.py -B _build/esp32s3 -p /dev/ttyACM0 flash monitor

The original demo used Make targets ``make build`` and
``make PORT=/dev/ttyACM0 flash-monitor``. Specify the actual port; exit the monitor
with **Ctrl+]**. Windows users can run the same ``idf.py`` commands in the ESP-IDF
terminal with a port such as ``COM3``. A first build requires the component registry.
The manifest and lock pin camera **2.1.7** and JPEG **1.3.1**.

``sdkconfig.defaults`` selects **8 MB quad flash in DIO mode** and **40 MHz octal
PSRAM**. The connected board was verified with esptool on 2026-11-16: 8 MB flash,
quad flash eFuse configuration, and 8 MB embedded PSRAM. The old sample enabled
octal flash incorrectly; this was corrected after its startup timing failure.
PSRAM is required. Generated ``sdkconfig`` and build output are ignored.

The initial source, configuration hashes, and installed SDK patch were preserved
locally under ``.migration-baseline/`` before migration. See :doc:`/validation/validation`
for evidence and hardware checks still pending.

Configure
---------

Edit the module's C configuration, then rebuild:

+----------------------------------+-----------------------------------------+
| Configuration                    | Location                                |
+==================================+=========================================+
| Camera pins, XCLK, two native    | ``Conf/CamIo/CamIo_Cfg.c``              |
| buffers                          |                                         |
+----------------------------------+-----------------------------------------+
| Fixed preview/photo profiles,    | ``GConf/CameraProfiles/Neo_Profiles.c`` |
| quality and target FPS           |                                         |
+----------------------------------+-----------------------------------------+
| Producer, warm-up and operation  | ``Conf/CamPipe/CamPipe_Cfg.h``          |
| limits                           |                                         |
+----------------------------------+-----------------------------------------+
| SoftAP credentials, channel,     | ``Conf/WifiStack/WifiMgr_Cfg.c``        |
| bandwidth, two associated        |                                         |
| stations                         |                                         |
+----------------------------------+-----------------------------------------+
| External network retry intervals | ``Conf/WifiStack/WifiMgr_Cfg.h``        |
+----------------------------------+-----------------------------------------+
| HTTP port, socket timeout,       | ``Conf/HttpSrv/HttpSrv_Cfg.c``          |
| worker stack, send deadlines and |                                         |
| shutdown deadline                |                                         |
+----------------------------------+-----------------------------------------+
| Four 512 KiB preview slots and   | ``Conf/BswLib/MediaBuf_Cfg.h``          |
| one 1 MiB photo slot             |                                         |
+----------------------------------+-----------------------------------------+
| Startup order and static port    | ``Conf/__CONFIG/NeoCam_Composition.c``  |
| connections                      |                                         |
+----------------------------------+-----------------------------------------+

``menuconfig`` configures the SDK/backend. Wi-Fi credentials are now owned by C
configuration rather than duplicate Kconfig options. Invalid or oversized settings
are rejected. NVS initialization errors are logged without erasing the partition.

Use
---

Join the camera's configured access point and open http://192.168.4.1/. Your device may report that the network has no internet access.

To keep Internet access on the phone, let the camera join the Wi-Fi network
the phone uses (the external network: a router, or a phone hotspot when away
from home). Open "Wi-Fi network" on the dashboard, enter the network name and
passphrase and press "Join". When the dashboard shows the camera's address,
move the phone to the external network and open that address. See
:doc:`wifi-credentials` for details and limits.

+-----------------------+----------------------------------------------+
| Endpoint              | Response                                     |
+=======================+==============================================+
| ``/``                 | Dashboard, fixed profile selection, live     |
|                       | preview and photo download                   |
+-----------------------+----------------------------------------------+
| ``/capture``          | Latest preview JPEG at the selected profile  |
+-----------------------+----------------------------------------------+
| ``/photo``            | 2048×1536 JPEG; pauses preview and restores  |
|                       | its profile before a successful JPEG         |
|                       | response                                     |
+-----------------------+----------------------------------------------+
| ``/stream``           | Multipart MJPEG; one active stream,          |
|                       | additional streams receive HTTP 503          |
+-----------------------+----------------------------------------------+
| ``/metrics``          | Capture/send cadence, timing percentiles,    |
|                       | frame gaps, heap/stack, errors and build     |
|                       | settings                                     |
+-----------------------+----------------------------------------------+
| ``GET /api/profile``  | Active/requested profile, state, errors and  |
|                       | available presets                            |
+-----------------------+----------------------------------------------+
| ``POST /api/profile`` | JSON ``{"profile":"smooth"}``; 202 means     |
|                       | accepted, poll GET for completion            |
+-----------------------+----------------------------------------------+
| ``GET /api/network``  | External network link: state, name, address  |
|                       | and cause of the latest failure              |
+-----------------------+----------------------------------------------+
| ``POST /api/network`` | JSON ``{"ssid":"…","password":"…"}`` sent as |
|                       | ``application/json``; 202 means joining      |
|                       | started, poll GET for the result             |
+-----------------------+----------------------------------------------+
| ``DELETE``            | Forgets the external network                 |
| ``/api/network``      |                                              |
+-----------------------+----------------------------------------------+

One producer acquires native JPEGs continuously, copies them into bounded PSRAM
slots and publishes only the latest frame. It returns native buffers before any
network send. Stream and image responses use separate bounded asynchronous
workers, leaving the server available for controls and metrics. Only one image
request (``/capture`` or ``/photo``) is admitted at a time. Oversized JPEGs fail rather
than being truncated; slow clients cannot build a frame queue.

Boot selects **safe** (640×480, JPEG quality 12). Other presets are **smooth**
(640×480/q16), **balanced** (1280×720/q12), and **detail** (1600×1200/q10).
Their FPS values are targets; all presets remain ``performance_validated:false``.
Lower JPEG quality numbers request better quality and usually larger files.
No automatic quality adjustment occurs. See :doc:`/validation/optimization`
for metrics, experimental CPU/PSRAM/DMA builds and reproducible hardware tests.

Verify
------

The complete host suite needs a C compiler, Python 3 and Pillow for full JPEG
decoder tests. No board or ESP-IDF installation is needed for these host tests.

.. code:: sh

   python3 test/run_host_tests.py
   ASAN_OPTIONS=detect_leaks=0 python3 test/run_host_tests.py --sanitize

The host suite compiles the real portable modules and HTTP adapter against backend
fakes. It checks header isolation, types, configuration, failure rollback, pool
ownership, producer/profile transitions, endpoint data, async completion, send
deadlines and shutdown retries. Python tests check candidate build commands,
benchmark framing/qualification, and a local HTTP stream/photo exchange. The sanitizer
command disables LeakSanitizer because this runtime uses ptrace; explicit resource
counters are still checked. It does not replace board testing.

See :doc:`/validation/validation` for board checks and
:doc:`/architecture/architecture` for module contracts and sequence diagrams.
Microphone, SD recording, Wi-Fi Station, Mesh, and full AUTOSAR driver modules are
outside this migration.
