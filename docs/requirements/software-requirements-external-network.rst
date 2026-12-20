.. _srs-neocam-extnet:

Software Requirements: External Network Access
==============================================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SRS-ExternalNetwork``
   * - Owner
     - NeoCam integration
   * - Status
     - Draft for review. Implemented and verified on the host; not yet
       verified on the board.
   * - Process reference
     - ASPICE SWE.1 (software requirements analysis). Derived from
       ``NEOCAM-STK`` (SYS.1). Refined by the module specifications named in
       :ref:`srs-neocam-extnet-allocation` (SWE.2 and SWE.3).

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-12-20
     - 1.0
     - Initial version, following the product owner's choice of 2026-12-20:
       the camera joins a Wi-Fi network as a station and keeps its own
       access point for setup and fallback.
   * - 2026-12-20
     - 1.1
     - Review of the first version by the product owner. The network the
       camera joins is now called the *external network* instead of the home
       network, because the camera is also used away from home; the document
       ID changes from ``NEOCAM-SRS-HomeNetwork`` to
       ``NEOCAM-SRS-ExternalNetwork``. The use away from home and its limits
       are stated (sections 2 and 4). Every test case has an ID and names the
       requirements it verifies (section 6).

.. contents:: Contents
   :local:
   :depth: 2

1 Scope
-------

This document states what the NeoCam software shall do so that a phone can
show the live picture and still use the Internet. It covers the whole path:
the Wi-Fi stack, the HTTP interface, the runtime wiring and the dashboard.
Each requirement can be verified by a host test, an inspection or a test on
the board.

2 Background
------------

Stakeholder requirement ``STK_NeoCam_00015`` in :ref:`stk-neocam` reads:
while the user watches the live picture on a phone, the phone shall keep its
Internet access, and Wi-Fi stays the channel for pictures.

Until now the camera only opened its own access point. A phone had to leave
its normal Wi-Fi to join it, and the camera's network has no route to the
Internet. Four ways to meet the requirement were compared on 2026-12-20. The
product owner chose this one:

* The camera joins a Wi-Fi network that it does not open itself, as a
  station. This document calls it the *external network*. A phone on the same
  network reaches the camera through that network and keeps its Internet
  access.
* The camera keeps its own access point. The user needs it to tell the camera
  the name and passphrase of the external network, and again whenever the
  external network is not in range.

The external network is not tied to a place. At home it is the home router.
Away from home it is whatever network the user chooses there, for example
the hotspot of a phone, a travel router or the network of an office. The
camera treats all of them the same way. It stores one external network at a
time, so the user enters the network of a new place when the camera arrives
there. Section 4 lists what this version does not yet do well away from
home.

.. list-table:: Terms
   :header-rows: 1
   :widths: 25 75

   * - Term
     - Meaning
   * - External network
     - A Wi-Fi network that the camera does not open itself and that the user
       chooses for the camera to join as a station: a home router, a phone
       hotspot, a travel router or an office network. It normally gives the
       phone its Internet access.
   * - Own access point
     - The network ``XIAO-Camera-XXXX`` that the camera opens itself (SoftAP),
       protected by its per-device passphrase.
   * - Link
     - The camera's station connection to the external network.

3 Requirements
--------------

.. list-table:: Software requirements
   :header-rows: 1
   :widths: 18 52 30

   * - ID
     - Requirement
     - Verification method
   * - ``SRS_NeoCam_00001``
     - The camera shall be able to join one external network that uses
       WPA2-Personal or WPA3-Personal, and shall serve the dashboard, the live
       picture, photos and the control interface to devices on that network.
     - Test on the board.
   * - ``SRS_NeoCam_00002``
     - The camera's own access point shall stay available in every state of
       the link, including when no external network is stored, when it cannot
       be reached and when its stored record is damaged.
     - Host test for the start-up cases; test on the board.
   * - ``SRS_NeoCam_00003``
     - The user shall be able to enter the name and passphrase of the external
       network on the dashboard, with a phone browser and no other tool.
     - Host test of the interface; browser test of the page; test on the
       board.
   * - ``SRS_NeoCam_00004``
     - The camera shall remember the external network across restarts and
       power loss and shall join it again without user action.
     - Host test with a fake store; test on the board.
   * - ``SRS_NeoCam_00005``
     - The dashboard shall show the state of the link: not set up; joining;
       or joined, with the address at which the camera is reached on the
       external network. After a failed attempt it shall show whether the
       network was not found or the passphrase was rejected.
     - Host test of the status text; browser test of the page; test on the
       board.
   * - ``SRS_NeoCam_00006``
     - The user shall be able to make the camera forget the external network.
       Afterwards the camera shall not join it again and shall hold no record
       of it.
     - Host test; test on the board.
   * - ``SRS_NeoCam_00007``
     - The passphrase of the external network shall not be compiled into the
       firmware, written to any log, or returned by any interface. Copies in
       working memory shall be cleared as soon as they are no longer needed.
     - Build check (status types have no passphrase field); host test;
       inspection of the HTTP handler, the runtime wiring and the Wi-Fi
       adapter; inspection of a serial log from the board.
   * - ``SRS_NeoCam_00008``
     - When the external network cannot be reached, the camera shall keep
       trying without user action until it succeeds. The attempts shall not
       make the camera's own access point unusable for a connected client.
     - Inspection of the retry policy; test on the board.
   * - ``SRS_NeoCam_00009``
     - A page of another website open in the user's browser shall not be able
       to make the camera join or forget a network.
     - Host test of the content type check; inspection.
   * - ``SRS_NeoCam_00010``
     - If a join request cannot be stored or applied, the camera shall report
       the failure, keep no record of the network and stay reachable on its
       own access point.
     - Host test.

4 Limits of this version
------------------------

These points are known and accepted for the first version. Each one that
needs a decision is carried in ``NEOCAM-STK`` as an open point.

.. list-table:: Known limits
   :header-rows: 1
   :widths: 30 70

   * - Limit
     - Consequence
   * - No sign-in on the web interface
     - Every device on the external network can watch the picture, take
       photos, change the profile and change or forget the external network.
       Until now only holders of the camera's own passphrase could. Use the
       camera only on a network whose devices are trusted. A shared or public
       network does not meet this. See ``STK_NeoCam_OP04``.
   * - Plain HTTP
     - The external network passphrase travels from the phone to the camera
       protected only by the Wi-Fi encryption of the camera's own access
       point. Enter it over that access point, not over a shared network.
   * - Storage is not encrypted
     - The external network passphrase is stored like the camera's own:
       readable by someone who has the device and a USB cable. This weighs
       more for a camera that is carried around and can be lost. Flash and
       NVS encryption are a separate release task.
   * - No name on the external network
     - The user opens the camera by its address, which the dashboard shows
       and the external network may change. Discovery by name (mDNS) is not
       included.
   * - One radio
     - While both links are up, the camera's own access point moves to the
       channel of the external network. A phone on the own access point is
       interrupted for a moment when the camera searches for or joins the
       external network.
   * - Network types
     - Only 2.4 GHz networks with WPA2-Personal or WPA3-Personal. Open, WEP,
       WPA-only and enterprise networks are not joined. Networks that ask for
       a sign-in page (many hotel and café networks) or that keep their
       devices apart from each other cannot be used: the camera cannot sign
       in, and a phone on such a network cannot reach it.
   * - One stored network
     - Joining the network of another place replaces the stored one. Back at
       the first place the user enters that network again. A list of known
       networks is not included.
   * - Phone hotspot away from home
     - The camera can join the hotspot of a phone, and that phone keeps its
       mobile Internet. Two things are awkward. Most phones cannot offer a
       hotspot while they are joined to the camera's own access point, so the
       user enters the hotspot's name and passphrase first and switches the
       hotspot on afterwards; the camera then joins within about 30 seconds.
       And the dashboard cannot show the camera's address to a phone that is
       no longer on the camera's own access point, so the user reads the
       address from the hotspot's list of connected devices, where the phone
       offers one. Discovery by name would remove the second point. This use
       is not verified on the board.

.. _srs-neocam-extnet-allocation:

5 Allocation and traceability
-----------------------------

Upward, every requirement derives from ``STK_NeoCam_00015``.
``SRS_NeoCam_00007`` and ``SRS_NeoCam_00009`` also serve ``STK_NeoCam_00003``
(only authorized users see the picture) for the new network path.

.. list-table:: Allocation to modules
   :header-rows: 1
   :widths: 18 82

   * - Requirement
     - Refined by
   * - ``SRS_NeoCam_00001``
     - ``SRS_WifiStack_00010``, ``-00011`` in
       :ref:`NEOCAM-SRS-WifiStack <srs-wifistack-baseline>`;
       ``NEOCAM-SWS-WifiStack-007``, ``-009`` in :doc:`../specifications/WifiStack`.
   * - ``SRS_NeoCam_00002``
     - ``SRS_WifiStack_00010``, ``-00013``; ``NEOCAM-SWS-WifiStack-008``, ``-009``.
   * - ``SRS_NeoCam_00003``
     - ``NEOCAM-SWS-NeoContracts-003`` in :doc:`../specifications/NeoContracts`;
       ``NEOCAM-SWS-HttpSrv-004`` in :doc:`../specifications/HttpSrv`;
       ``NEOCAM-SWS-Rte-003`` in :doc:`../specifications/Rte`;
       ``NEOCAM-SWS-CamApp-005``, ``-006`` in :doc:`../specifications/CamApp`.
   * - ``SRS_NeoCam_00004``
     - ``SRS_WifiStack_00012``; ``NEOCAM-SWS-WifiStack-008``.
   * - ``SRS_NeoCam_00005``
     - ``SRS_WifiStack_00014``; ``NEOCAM-SWS-WifiStack-010``;
       ``NEOCAM-SWS-NeoContracts-003``;
       ``NEOCAM-SWS-HttpSrv-004``; ``NEOCAM-SWS-Rte-003``;
       ``NEOCAM-SWS-CamApp-005``, ``-006``.
   * - ``SRS_NeoCam_00006``
     - ``SRS_WifiStack_00016``; ``NEOCAM-SWS-WifiStack-007``;
       ``NEOCAM-SWS-NeoContracts-003``;
       ``NEOCAM-SWS-HttpSrv-004``; ``NEOCAM-SWS-Rte-003``;
       ``NEOCAM-SWS-CamApp-005``, ``-006``.
   * - ``SRS_NeoCam_00007``
     - ``SRS_WifiStack_00014``, ``-00017``; ``NEOCAM-SWS-WifiStack-010``, ``-012``;
       ``NEOCAM-SWS-NeoContracts-003``; ``NEOCAM-SWS-HttpSrv-006``;
       ``NEOCAM-SWS-Rte-003``; ``NEOCAM-SWS-CamApp-005``, ``-006``.
   * - ``SRS_NeoCam_00008``
     - ``SRS_WifiStack_00015``; ``NEOCAM-SWS-WifiStack-011``.
   * - ``SRS_NeoCam_00009``
     - ``NEOCAM-SWS-HttpSrv-005``.
   * - ``SRS_NeoCam_00010``
     - ``SRS_WifiStack_00017``; ``NEOCAM-SWS-WifiStack-007``;
       ``NEOCAM-SWS-HttpSrv-004``; ``NEOCAM-SWS-Rte-003``;
       ``NEOCAM-SWS-CamApp-005``.

6 Verification
--------------

Every test case has an ID. The same ID stands in a comment at the test case
in the source file, next to the ``TRACE[...]`` entries of the requirements it
verifies.

.. list-table:: Verification status on 2026-12-20
   :header-rows: 1
   :widths: 34 46 20

   * - Evidence
     - Covers
     - Status
   * - ``TC_WifiStack_NET_001`` to ``-011`` (section 6.1)
     - The Wi-Fi manager services. ``SRS_NeoCam_00001``, ``-00002``,
       ``-00004``, ``-00005``, ``-00006``, ``-00007``, ``-00010`` through
       their Wi-Fi stack requirements.
     - Passed
   * - ``TC_HttpSrv_NET_001`` to ``-009`` (section 6.1)
     - The three endpoints. ``SRS_NeoCam_00003``, ``-00005``, ``-00006``,
       ``-00009``, ``-00010``.
     - Passed
   * - ``TC_NeoCam_NET_001`` to ``-010`` (section 6.1)
     - The path from the HTTP ports through the runtime wiring and the
       supervisor to the Wi-Fi stack, and the dashboard page.
       ``SRS_NeoCam_00003``, ``-00005``, ``-00006``, ``-00007``, ``-00010``.
     - Passed
   * - ``TC_NeoCam_UI_001`` to ``-006`` (section 6.2)
     - The dashboard in a browser against a simulated camera.
       ``SRS_NeoCam_00003``, ``-00005``, ``-00006``, ``-00007``.
     - Passed once by hand; not part of continuous integration
   * - Firmware build in continuous integration
     - The ESP-IDF Wi-Fi adapter and the composition compile and link, and
       the image fits its partition.
     - See the pull request
   * - ``TC_NeoCam_BRD_001`` to ``-008`` (section 6.3)
     - ``SRS_NeoCam_00001``, ``-00002``, ``-00004``, ``-00005``, ``-00008``
       and the serial log part of ``-00007``.
     - Open

6.1 Host test cases
~~~~~~~~~~~~~~~~~~~

The host test runner ``test/run_host_tests.py`` builds and runs these cases
with stand-ins for the parts below the module under test. Continuous
integration runs them on every pull request.

.. list-table:: Wi-Fi manager, host case ``wifi_manager`` (``WifiStack/test/test_wifi_manager.c``)
   :header-rows: 1
   :widths: 24 46 30

   * - Test case
     - What it checks
     - Verifies
   * - ``TC_WifiStack_NET_001``
     - The services are refused outside ``WifiMgr_Init`` to ``WifiMgr_Deinit``
       and report an empty status.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00018``
   * - ``TC_WifiStack_NET_002``
     - The lock is created before the driver starts and released again when
       the lock or the driver cannot be created.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00018``
   * - ``TC_WifiStack_NET_003``
     - Without a stored record the camera starts with its own access point
       only.
     - ``NEOCAM-SWS-WifiStack-008``; ``SRS_WifiStack_00013``;
       ``SRS_NeoCam_00002``
   * - ``TC_WifiStack_NET_004``
     - A short passphrase, an empty name or a null request is refused and
       changes neither the record nor the driver.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00011``;
       ``SRS_NeoCam_00001``
   * - ``TC_WifiStack_NET_005``
     - Joining stores the record, selects it in the driver and reports the
       state, the failure cause, the name and the address, and never the
       passphrase.
     - ``NEOCAM-SWS-WifiStack-007``, ``-010``; ``SRS_WifiStack_00010``,
       ``-00014``; ``SRS_NeoCam_00001``, ``-00005``, ``-00007``
   * - ``TC_WifiStack_NET_006``
     - A restart selects the stored network again before the radio starts.
     - ``NEOCAM-SWS-WifiStack-008``; ``SRS_WifiStack_00012``;
       ``SRS_NeoCam_00004``
   * - ``TC_WifiStack_NET_007``
     - A second join replaces the first network in the record and the
       driver.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00010``;
       ``SRS_NeoCam_00001``
   * - ``TC_WifiStack_NET_008``
     - A failed store or a driver refusal leaves no record and no selection.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00017``;
       ``SRS_NeoCam_00010``
   * - ``TC_WifiStack_NET_009``
     - Forgetting erases the record and leaves the network; forgetting again
       succeeds.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00016``;
       ``SRS_NeoCam_00006``
   * - ``TC_WifiStack_NET_010``
     - A failed erase is reported, and the camera still leaves the network.
     - ``NEOCAM-SWS-WifiStack-007``; ``SRS_WifiStack_00016``;
       ``SRS_NeoCam_00006``
   * - ``TC_WifiStack_NET_011``
     - A record the store cannot read, a damaged record or a driver refusal
       never stops the camera's own access point from coming up.
     - ``NEOCAM-SWS-WifiStack-008``; ``SRS_WifiStack_00013``;
       ``SRS_NeoCam_00002``

.. list-table:: HTTP interface, host case ``http_srv`` (``HttpSrv/test/test_http_srv.c``)
   :header-rows: 1
   :widths: 24 46 30

   * - Test case
     - What it checks
     - Verifies
   * - ``TC_HttpSrv_NET_001``
     - ``GET /api/network`` returns the status text of the application as
       JSON.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00005``
   * - ``TC_HttpSrv_NET_002``
     - A join command reaches the application with its name and passphrase,
       in either member order, with surrounding space, JSON escapes and UTF-8
       names.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00003``
   * - ``TC_HttpSrv_NET_003``
     - The longest name (32 bytes) and passphrase (63 characters) are
       accepted.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00003``
   * - ``TC_HttpSrv_NET_004``
     - 20 bodies that are not exactly one join command are answered with 400
       and never reach the application.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00003``
   * - ``TC_HttpSrv_NET_005``
     - A body above 384 bytes, or one that cannot be received in full, is
       answered with 400 and never reaches the application.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00003``
   * - ``TC_HttpSrv_NET_006``
     - A join command without the ``application/json`` content type is
       answered with 415 and never reaches the application.
     - ``NEOCAM-SWS-HttpSrv-005``; ``SRS_NeoCam_00009``
   * - ``TC_HttpSrv_NET_007``
     - The result of the application decides the answer to a join command:
       400, 409 or 500.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00010``
   * - ``TC_HttpSrv_NET_008``
     - ``DELETE /api/network`` reaches the forget port and answers 202, or
       500 and 409 when the application fails or is busy.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00006``
   * - ``TC_HttpSrv_NET_009``
     - The server refuses to start without one of the three network ports and
       registers ten routes within a handler limit of ten.
     - ``NEOCAM-SWS-HttpSrv-004``; ``SRS_NeoCam_00003``, ``-00005``,
       ``-00006``

.. list-table:: Application path, host case ``application`` (``test/test_application.c``)
   :header-rows: 1
   :widths: 24 46 30

   * - Test case
     - What it checks
     - Verifies
   * - ``TC_NeoCam_NET_001``
     - Before ``Rte_Init`` the network services answer "not ready", and
       ``Rte_Init`` refuses a supervisor table without a network port.
     - ``NEOCAM-SWS-Rte-003``; ``SRS_NeoCam_00003``, ``-00005``, ``-00006``
   * - ``TC_NeoCam_NET_002``
     - The dashboard carries the "Wi-Fi network" section and still fits the
       page buffer of the HTTP server.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00003``, ``-00005``,
       ``-00006``
   * - ``TC_NeoCam_NET_003``
     - With no network stored the status reads "not_configured" with an empty
       name and address.
     - ``NEOCAM-SWS-CamApp-005``; ``SRS_NeoCam_00005``
   * - ``TC_NeoCam_NET_004``
     - The supervisor refuses a name or passphrase that no WPA2 or WPA3
       personal network can use, before the Wi-Fi stack is asked.
     - ``NEOCAM-SWS-CamApp-005``; ``SRS_NeoCam_00003``
   * - ``TC_NeoCam_NET_005``
     - A join request reaches the Wi-Fi stack; the status reports "connecting"
       with the name, escaped so that it stays valid JSON.
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00003``, ``-00005``
   * - ``TC_NeoCam_NET_006``
     - The passphrase is never part of what the user interface can read
       back.
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00007``
   * - ``TC_NeoCam_NET_007``
     - The status names the cause of a failed attempt: passphrase rejected or
       network not found.
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00005``
   * - ``TC_NeoCam_NET_008``
     - Once connected the status reports the address to open; the longest
       name and passphrase are accepted and the status still fits.
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00003``, ``-00005``
   * - ``TC_NeoCam_NET_009``
     - When the Wi-Fi stack cannot store or apply a join request, its error
       reaches the user interface.
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00010``
   * - ``TC_NeoCam_NET_010``
     - A forget request reaches the Wi-Fi stack, and the status returns to
       "not_configured".
     - ``NEOCAM-SWS-CamApp-005``; ``NEOCAM-SWS-Rte-003``;
       ``SRS_NeoCam_00006``

Not covered on the host: the ESP-IDF Wi-Fi adapter
(``NEOCAM-SWS-WifiStack-009``, ``-011``, ``-012``; ``SRS_NeoCam_00008``),
which needs the board, and the clearing of the passphrase from working memory
(``NEOCAM-SWS-HttpSrv-006``, part of ``SRS_NeoCam_00007``), which a test
cannot observe and which is verified by inspection of the code.

6.2 Dashboard test in a browser
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The dashboard page was loaded in a browser against a simulated camera that
answers ``/api/network``. This was done once by hand on 2026-12-20 and is not
yet a script in the repository.

.. list-table:: Dashboard test cases
   :header-rows: 1
   :widths: 24 46 30

   * - Test case
     - What it checks
     - Verifies
   * - ``TC_NeoCam_UI_001``
     - With no network stored the section shows "not set up" and no "Forget"
       button.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00005``
   * - ``TC_NeoCam_UI_002``
     - "Join" sends the name and passphrase as ``application/json`` and then
       empties the passphrase field.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00003``, ``-00007``
   * - ``TC_NeoCam_UI_003``
     - An error answer from the camera is shown to the user.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00003``
   * - ``TC_NeoCam_UI_004``
     - While joining, the section shows "joining" with the name, and
       "passphrase rejected" after a failed attempt.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00005``
   * - ``TC_NeoCam_UI_005``
     - Once joined, the section shows the name and the address to open.
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00005``
   * - ``TC_NeoCam_UI_006``
     - "Forget" sends the forget request, and the section returns to "not set
       up".
     - ``NEOCAM-SWS-CamApp-006``; ``SRS_NeoCam_00006``

6.3 Test on the board
~~~~~~~~~~~~~~~~~~~~~

The host cannot run the ESP-IDF Wi-Fi driver, so these cases decide whether
the requirements are met. Run them in order and record the result of each
case with the firmware commit. Any external network serves: a home router,
or a phone hotspot offered by a second phone.

.. list-table:: Board test cases
   :header-rows: 1
   :widths: 20 32 30 18

   * - Test case
     - Step
     - Expected
     - Verifies
   * - ``TC_NeoCam_BRD_001``
     - Flash the firmware and join the camera's own access point with a
       phone. Open http://192.168.4.1/.
     - The page shows the picture and "Wi-Fi network: not set up".
     - ``SRS_NeoCam_00002``, ``-00005``
   * - ``TC_NeoCam_BRD_002``
     - Open "Wi-Fi network", enter the name and passphrase of the external
       network and press "Join".
     - The state changes to "joining", then to the name of the network with
       an address. The phone may lose the camera's network for a few seconds
       while the camera changes channel.
     - ``SRS_NeoCam_00001``, ``-00003``, ``-00005``
   * - ``TC_NeoCam_BRD_003``
     - Move the phone to the external network and open the address shown.
     - The page loads, the picture runs, "Wi-Fi network" shows "connected",
       and the phone still reaches the Internet.
     - ``SRS_NeoCam_00001``, ``-00005``; ``STK_NeoCam_00015``
   * - ``TC_NeoCam_BRD_004``
     - Read the serial log.
     - It shows the name of the external network and the address, and no
       line contains the passphrase of the external network.
     - ``SRS_NeoCam_00007``
   * - ``TC_NeoCam_BRD_005``
     - Switch the camera off and on.
     - It joins the external network again within about 15 seconds, and its
       own access point is also visible.
     - ``SRS_NeoCam_00002``, ``-00004``
   * - ``TC_NeoCam_BRD_006``
     - Switch the external network off, wait two minutes, and join the
       camera's own access point. Then switch the external network on again.
     - While it is off, the page loads on the camera's own access point and
       shows "joining" with "network not found"; the picture stutters at most
       once every two minutes. After it is on again, the camera rejoins
       within about two minutes while the phone stays on the camera's own
       access point, and within about 30 seconds otherwise.
     - ``SRS_NeoCam_00002``, ``-00008``
   * - ``TC_NeoCam_BRD_007``
     - Join with a wrong passphrase.
     - "passphrase rejected", and the camera's own access point stays usable.
     - ``SRS_NeoCam_00002``, ``-00005``
   * - ``TC_NeoCam_BRD_008``
     - Press "Forget", then restart the camera.
     - "not set up"; after the restart the camera does not join the external
       network.
     - ``SRS_NeoCam_00006``
