.. _srs-neocam-homenet:

Software Requirements: Home Network Access
==========================================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SRS-HomeNetwork``
   * - Owner
     - NeoCam integration
   * - Status
     - Draft for review. Implemented and verified on the host; not yet
       verified on the board.
   * - Process reference
     - ASPICE SWE.1 (software requirements analysis). Derived from
       ``NEOCAM-STK`` (SYS.1). Refined by the module specifications named in
       :ref:`srs-neocam-homenet-allocation` (SWE.2 and SWE.3).

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-12-20
     - 1.0
     - Initial version, following the product owner's choice of 2026-12-20:
       the camera joins the home network as a station and keeps its own
       access point for setup and fallback.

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

* The camera joins the user's home Wi-Fi as a station. A phone on the same
  network reaches the camera through the home router and keeps its Internet
  access.
* The camera keeps its own access point. The user needs it once, to tell the
  camera the name and passphrase of the home network, and again whenever the
  home network is not in range.

.. list-table:: Terms
   :header-rows: 1
   :widths: 25 75

   * - Term
     - Meaning
   * - Home network
     - The user's own Wi-Fi network, with Internet access, that the camera
       joins as a station.
   * - Own access point
     - The network ``XIAO-Camera-XXXX`` that the camera opens itself (SoftAP),
       protected by its per-device passphrase.
   * - Link
     - The camera's station connection to the home network.

3 Requirements
--------------

.. list-table:: Software requirements
   :header-rows: 1
   :widths: 18 52 30

   * - ID
     - Requirement
     - Verification method
   * - ``SRS_NeoCam_00001``
     - The camera shall be able to join one home network that uses
       WPA2-Personal or WPA3-Personal, and shall serve the dashboard, the live
       picture, photos and the control interface to devices on that network.
     - Test on the board.
   * - ``SRS_NeoCam_00002``
     - The camera's own access point shall stay available in every state of
       the link, including when no home network is stored, when it cannot be
       reached and when its stored record is damaged.
     - Host test for the start-up cases; test on the board.
   * - ``SRS_NeoCam_00003``
     - The user shall be able to enter the name and passphrase of the home
       network on the dashboard, with a phone browser and no other tool.
     - Host test of the interface; browser test of the page; test on the
       board.
   * - ``SRS_NeoCam_00004``
     - The camera shall remember the home network across restarts and power
       loss and shall join it again without user action.
     - Host test with a fake store; test on the board.
   * - ``SRS_NeoCam_00005``
     - The dashboard shall show the state of the link: not set up; joining;
       or joined, with the address at which the camera is reached on the home
       network. After a failed attempt it shall show whether the network was
       not found or the passphrase was rejected.
     - Host test of the status text; browser test of the page; test on the
       board.
   * - ``SRS_NeoCam_00006``
     - The user shall be able to make the camera forget the home network.
       Afterwards the camera shall not join it again and shall hold no record
       of it.
     - Host test; test on the board.
   * - ``SRS_NeoCam_00007``
     - The passphrase of the home network shall not be compiled into the
       firmware, written to any log, or returned by any interface. Copies in
       working memory shall be cleared as soon as they are no longer needed.
     - Build check (status types have no passphrase field); host test;
       inspection of the HTTP handler, the runtime wiring and the Wi-Fi
       adapter; inspection of a serial log from the board.
   * - ``SRS_NeoCam_00008``
     - When the home network cannot be reached, the camera shall keep trying
       without user action until it succeeds. The attempts shall not make the
       camera's own access point unusable for a connected client.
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
     - Every device on the home network can watch the picture, take photos,
       change the profile and change or forget the home network. Until now
       only holders of the camera's own passphrase could. Use the camera only
       on a network whose devices are trusted. See ``STK_NeoCam_OP04``.
   * - Plain HTTP
     - The home network passphrase travels from the phone to the camera
       protected only by the Wi-Fi encryption of the camera's own access
       point. Enter it over that access point, not over a shared network.
   * - Storage is not encrypted
     - The home network passphrase is stored like the camera's own: readable
       by someone who has the device and a USB cable. Flash and NVS
       encryption are a separate release task.
   * - No name on the home network
     - The user opens the camera by its address, which the dashboard shows
       and the router may change. Discovery by name (mDNS) is not included.
   * - One radio
     - While both links are up, the camera's own access point moves to the
       channel of the home network. A phone on the own access point is
       interrupted for a moment when the camera searches for or joins the
       home network.
   * - Network types
     - Only 2.4 GHz networks with WPA2-Personal or WPA3-Personal. Open, WEP,
       WPA-only and enterprise networks are not joined. One network is
       stored.

.. _srs-neocam-homenet-allocation:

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
     - ``NEOCAM-SWS-HttpSrv-004`` in :doc:`../specifications/HttpSrv`;
       ``NEOCAM-SWS-Rte-003`` in :doc:`../specifications/Rte`;
       ``NEOCAM-SWS-CamApp-005``, ``-006`` in :doc:`../specifications/CamApp`.
   * - ``SRS_NeoCam_00004``
     - ``SRS_WifiStack_00012``; ``NEOCAM-SWS-WifiStack-008``.
   * - ``SRS_NeoCam_00005``
     - ``SRS_WifiStack_00014``; ``NEOCAM-SWS-WifiStack-010``;
       ``NEOCAM-SWS-NeoContracts-003`` in :doc:`../specifications/NeoContracts`;
       ``NEOCAM-SWS-HttpSrv-004``; ``NEOCAM-SWS-Rte-003``;
       ``NEOCAM-SWS-CamApp-005``, ``-006``.
   * - ``SRS_NeoCam_00006``
     - ``SRS_WifiStack_00016``; ``NEOCAM-SWS-WifiStack-007``;
       ``NEOCAM-SWS-HttpSrv-004``; ``NEOCAM-SWS-Rte-003``;
       ``NEOCAM-SWS-CamApp-005``, ``-006``.
   * - ``SRS_NeoCam_00007``
     - ``SRS_WifiStack_00014``, ``-00017``; ``NEOCAM-SWS-WifiStack-010``, ``-012``;
       ``NEOCAM-SWS-NeoContracts-003``; ``NEOCAM-SWS-HttpSrv-006``;
       ``NEOCAM-SWS-Rte-003``; ``NEOCAM-SWS-CamApp-005``.
   * - ``SRS_NeoCam_00008``
     - ``SRS_WifiStack_00015``; ``NEOCAM-SWS-WifiStack-011``.
   * - ``SRS_NeoCam_00009``
     - ``NEOCAM-SWS-HttpSrv-005``.
   * - ``SRS_NeoCam_00010``
     - ``SRS_WifiStack_00017``; ``NEOCAM-SWS-WifiStack-007``.

6 Verification
--------------

.. list-table:: Verification status on 2026-12-20
   :header-rows: 1
   :widths: 30 50 20

   * - Evidence
     - Covers
     - Status
   * - Host case ``wifi_manager`` (``WifiStack/test/test_wifi_manager.c``)
     - Join, forget, status, restore at start-up, replacement of a network,
       tolerance of a missing, damaged or unreadable record, all-or-nothing
       join, serialization. ``SRS_NeoCam_00002``, ``-00004``, ``-00006``,
       ``-00007``, ``-00010``.
     - Passed
   * - Host case ``http_srv`` (``HttpSrv/test/test_http_srv.c``)
     - The three endpoints, the command format with escapes and UTF-8 names,
       20 rejected bodies, size limits, the content type check and the
       mapping of results to HTTP status. ``SRS_NeoCam_00003``, ``-00005``,
       ``-00006``, ``-00009``.
     - Passed
   * - Host case ``application`` (``test/test_application.c``)
     - The path from the HTTP ports through the runtime wiring and the
       supervisor to the Wi-Fi stack; the status text, including escaping and
       the absence of the passphrase; the size of the dashboard page.
       ``SRS_NeoCam_00003``, ``-00005``, ``-00006``, ``-00007``.
     - Passed
   * - Dashboard in a browser against a simulated camera
     - The states "not set up", "joining", "passphrase rejected" and
       "joined", an error from the camera, the emptied passphrase field, the
       content type of the request and the forget action.
       ``SRS_NeoCam_00003``, ``-00005``, ``-00006``.
     - Passed
   * - Firmware build in continuous integration
     - The ESP-IDF Wi-Fi adapter and the composition compile and link, and
       the image fits its partition.
     - See the pull request
   * - Test on the board (section 6.1)
     - ``SRS_NeoCam_00001``, ``-00002``, ``-00004``, ``-00005``, ``-00008``
       and the serial log part of ``-00007``.
     - Open

6.1 Test on the board
~~~~~~~~~~~~~~~~~~~~~

The host cannot run the ESP-IDF Wi-Fi driver, so these steps decide whether
the requirements are met. Record the result of each step with the firmware
commit.

#. Flash the firmware and join the camera's own access point with a phone.
   Open http://192.168.4.1/. *Expected:* the page shows the picture and
   "Home Wi-Fi: not set up".
#. Open "Home Wi-Fi", enter the name and passphrase of the home network and
   press "Join". *Expected:* the state changes to "joining", then to the name
   of the network with an address. The phone may lose the camera's network
   for a few seconds while the camera changes channel.
#. Move the phone back to the home network and open the address shown.
   *Expected:* the page loads, the picture runs, "Home Wi-Fi" shows
   "connected", and the phone still reaches the Internet.
#. Read the serial log. *Expected:* it shows the home network name and the
   address, and no line contains the home network passphrase.
#. Switch the camera off and on. *Expected:* it joins the home network again
   within about 15 seconds and its own access point is also visible.
#. Switch the home router off, wait two minutes, and join the camera's own
   access point. *Expected:* the page loads there, shows "joining" with
   "network not found", and the picture stutters at most once every two
   minutes. Switch the router on again. *Expected:* the camera rejoins within
   about two minutes while the phone stays on its access point, and within
   about 30 seconds otherwise.
#. Join with a wrong passphrase. *Expected:* "passphrase rejected", and the
   camera's own access point stays usable.
#. Press "Forget". *Expected:* "not set up"; after a restart the camera does
   not join the home network.
