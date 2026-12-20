.. _stk-neocam:

Stakeholder Requirements of NeoCam
==================================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-STK``
   * - Owner
     - NeoCam integration
   * - Status
     - Draft for review
   * - Process reference
     - ASPICE SYS.1 (requirements elicitation). To be refined by system
       requirements (SYS.2), which do not exist in this repository yet.
   * - Source baseline
     - `NeoLab <https://github.com/NeoTech-vietnam/NeoLab>`__, branch
       ``neolab/neo-cam``, commit ``f6e94115c84e90af3e0e6297fb3fe900480aa4c1``,
       folder ``concepts/neocam``
   * - Firmware baseline assessed
     - ``neocam_csw`` ``main`` at ``02577647248e34f1663227952cbae61700a338a0``
       with the module revisions selected by its ``packages.yml``

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-12-20
     - 1.0
     - Initial version. Adopts features ``CAM-F01`` to ``CAM-F08`` and the
       standalone recording requirement from the NeoLab concept documents and
       records what the current firmware covers.
   * - 2026-12-20
     - 1.1
     - Product owner decisions: intended users, English as documentation
       language, Wi-Fi preview first, latest stable ESP-IDF. Adds
       ``STK_NeoCam_00015`` (Internet access while viewing) and
       ``STK_NeoCam_C12``.
   * - 2026-12-20
     - 1.2
     - Product owner decision on the Wi-Fi role: the camera joins the external
       network and keeps its own access point. ``STK_NeoCam_00015`` is now
       refined by ``NEOCAM-SRS-ExternalNetwork`` and implemented; the test on the
       board is open.

1 Purpose and scope
-------------------

This document records why NeoCam exists and what its stakeholders need from
it. Every system requirement, software requirement and specification item in
the NeoCam repositories is expected to trace back to an entry here.

The needs were first written down in the NeoLab concept documents listed in
:ref:`stk-neocam-sources`. Those documents are written in Vietnamese and are
the origin of the content. Project documentation is in English
(``STK_NeoCam_C12``), so this page is the baseline that firmware requirements
trace to. It adopts the source content and adds only decisions of the product
owner, each marked with its date. Where such a decision differs from the
source, this page decides and the source is to be updated
(``STK_NeoCam_OP09``).

Hardware, power and mechanical needs are listed so that the product picture is
complete. Their design is kept in NeoLab, not in this repository.

.. _stk-neocam-context:

2 Why NeoCam exists
-------------------

**NeoFilos** is a system of functional modules. Each module has its own
rechargeable battery and works on its own, and the modules also cooperate to
create new experiences. They exchange commands, events and status over
Bluetooth Mesh. Any two supported modules are meant to offer at least one
useful experience together. The desk clock is one way to use NeoFilos; it is
not a condition for a module to work.

**NeoCam is the camera module of NeoFilos.** It is meant to take photos and to
record video with sound, to be used on its own from its own battery, to be
attached with magnets, and to combine with the other Neo modules (light,
environment sensor, audio and AI).

The experience benchmark is the **Insta360 GO 3**, measured against the limits
of the first hardware, a Seeed Studio XIAO ESP32S3 Sense with an OV3660
sensor. The first version does not aim to match the GO 3 in 2.7K video,
FlowState stabilization, complete FreeFrame or stereo sound.

The current priority is **low cost and proving each function on the existing
board** before a custom PCB, battery and enclosure are made.

**Intended users** (product owner, 2026-12-20): the first user is the product
owner. NeoCam is to be used first the way an Insta360 GO camera is used, and
its first users are the kind of user that camera addresses.

Neither the source documents nor this decision state the problem that user
has today or the reason to choose NeoCam over an existing camera. This is
open point ``STK_NeoCam_OP01``.

3 Stakeholders
--------------

The source documents attribute every requirement to "the user". The roles
below were derived for this document and need confirmation.

.. list-table:: Stakeholders
   :header-rows: 1
   :widths: 24 76

   * - Stakeholder
     - Interest
   * - Product owner
     - Defines the product, its priorities and its price. Origin of all needs
       recorded in the source documents. Also the first end user.
   * - End user
     - A user of the kind the Insta360 GO addresses. Operates the camera:
       takes photos, records, views and retrieves the results, charges and
       mounts the module.
   * - NeoFilos system
     - The other Neo modules and the clock display that send requests to
       NeoCam or use its images.
   * - Firmware development
     - Needs stable, traceable requirements and a defined order of work.
   * - Hardware and power design
     - Needs load, runtime and size targets to select the battery, charger
       and enclosure.

4 Stakeholder requirements
--------------------------

The **Status** column keeps the three states used by the source: *Agreed*
(decided with the user), *Proposed* (an engineering proposal in the source that
the user has not confirmed) and *Experimental* (needs a feasibility report
first). No requirement in this table is verified on hardware.

.. list-table:: Stakeholder requirements
   :header-rows: 1
   :widths: 16 9 53 10 12

   * - ID
     - Source ID
     - Need
     - Status
     - Target stage
   * - ``STK_NeoCam_00001``
     - CAM-F01
     - **Photo capture.** The user shall be able to take a single photo on
       request. The product aims at a physical shutter button and shall tell
       the user whether the photo succeeded or failed.
     - Agreed
     - P1, P2
   * - ``STK_NeoCam_00002``
     - CAM-F02
     - **Own battery, standalone use.** Removed from the clock, NeoCam shall
       still take photos and keep them, without a phone or another module.
       Storage on microSD is the proposed solution. The runtime is not fixed.
     - Agreed
     - P2, P3
   * - ``STK_NeoCam_00003``
     - CAM-F03
     - **Live view.** The user shall be able to see the camera picture, first
       in a browser over Wi-Fi and finally on the NeoFilos display. Viewing
       shall require authorization and shall handle a lost connection.
     - Agreed
     - P1, P4, P6
   * - ``STK_NeoCam_00004``
     - CAM-F04
     - **Combination with Neo modules.** NeoCam shall offer a useful
       experience with each of the light, sensor, audio and AI modules, for
       example: light on before a photo, a photo when a measurement crosses a
       threshold, a sound when a photo is done or failed, a photo sent for AI
       analysis. Each scenario needs its own verification.
     - Agreed
     - P4, P6
   * - ``STK_NeoCam_00005``
     - CAM-F05
     - **Charging through two rear contacts.** Placing NeoCam on the charging
       back plate shall charge its battery through two flat pads. Power goes
       into the charge management circuit, never directly into the cell.
     - Agreed
     - P5
   * - ``STK_NeoCam_00006``
     - CAM-F06
     - **Magnetic mounting.** NeoCam shall attach to and detach from
       compatible positions on the clock or another Neo product by magnets,
       with an orientation that prevents wrong mounting.
     - Agreed
     - P5
   * - ``STK_NeoCam_00007``
     - CAM-F07
     - **Lens cover and indicator.** The user shall be able to cover the lens
       by hand and shall see when the camera is capturing or transmitting.
     - Agreed
     - P2, P5
   * - ``STK_NeoCam_00008``
     - CAM-F08
     - **Control over BLE Mesh.** NeoCam shall accept a capture request from
       an authorized node and report ready, busy, error and result. Mesh is
       not used to stream pictures.
     - Agreed
     - P4
   * - ``STK_NeoCam_00009``
     - A/V
     - **Standalone recording with sound.** On its own, without a display or
       another module, NeoCam shall record and store video with picture and
       synchronized sound that can be played back later with audio.
     - Agreed
     - D3, D4
   * - ``STK_NeoCam_00010``
     - A/V
     - **Recording quality.** The stored video shall be 1280 × 720 at 30
       frames per second. A lower profile shall not be reported in place of
       this target.
     - Agreed
     - D4
   * - ``STK_NeoCam_00011``
     - A/V
     - **Recording duration.** NeoCam shall produce at least 45 minutes of
       complete, playable picture and sound content. The priority mode has
       Wi-Fi and BLE off. Recording for 45 minutes with a simultaneous live
       preview is kept as a separate target.
     - Agreed
     - D4, D8
   * - ``STK_NeoCam_00012``
     - A/V
     - **Live preview while recording.** While recording, the user shall be
       able to watch the picture on a phone, without sound, at 1280 × 720 and
       12 frames per second. NeoCam joins an existing Wi-Fi network as a
       station for this; no Internet access is needed.
     - Agreed
     - D6
   * - ``STK_NeoCam_00013``
     - A/V
     - **Safe recording behaviour.** A short press starts and stops recording.
       A recording shall be saved before the camera stops or powers off. A
       low battery shall first warn and then save and stop. Storage that is
       nearly full shall end the recording early enough to finish the file.
       A failed save shall never be reported as success. Normal recording
       shall never overwrite an existing file, and connecting USB shall not
       start a recording.
     - Proposed
     - D4, D8
   * - ``STK_NeoCam_00014``
     - USB-Modes
     - **Capture modes.** Self-timer photo, interval photo, timelapse,
       scheduled start, loop recording and stored settings, built on the
       verified recording path.
     - Proposed
     - D5
   * - ``STK_NeoCam_00015``
     - Owner, 2026-12-20
     - **Internet access while viewing.** While the user watches the live
       picture on a phone, the phone shall keep its Internet access. Wi-Fi
       stays the channel for pictures.
     - Agreed
     - Not planned yet

Stage names come from the source: ``P0`` to ``P6`` are the prototype stages
of the development plan, ``D0`` to ``D9`` the stages of the later firmware
plan. Pre-recording, HDR, audio processing, voice control, low-resolution
slow motion and basic stabilization are *Experimental* in the source and are
not requirements until each has a feasibility report. The stage order of the
source is changed by the decision in section 6.1 that Wi-Fi preview comes
first.

5 Constraints and product decisions
-----------------------------------

.. list-table:: Constraints and decisions
   :header-rows: 1
   :widths: 18 82

   * - ID
     - Constraint or decision
   * - ``STK_NeoCam_C01``
     - First hardware is the kit already owned: XIAO ESP32S3 Sense, OV3660
       sensor, Sense expansion board v1.1 and a SanDisk Ultra 32 GB microSD
       card.
   * - ``STK_NeoCam_C02``
     - ESP-IDF is the framework from the first prototype, with the
       ``espressif/esp32-camera`` component for the sensor. The latest stable
       ESP-IDF release is used (product owner, 2026-12-20).
   * - ``STK_NeoCam_C03``
     - Firmware keeps the ApplicationLayer, RTE and BSW structure with ESP-IDF
       behind project interfaces. The AUTOSAR reference is structural and
       claims no conformance.
   * - ``STK_NeoCam_C04``
     - Pictures travel over Wi-Fi. Commands and status between modules travel
       over BLE Mesh.
   * - ``STK_NeoCam_C05``
     - USB comes first for power, flashing, diagnostics and control; battery
       operation follows. USB in the first version is not a UVC webcam and not
       mass storage.
   * - ``STK_NeoCam_C06``
     - Low price has priority. An earlier budget of "1 million for 5 sets"
       still needs a defined scope; no price ceiling for one NeoCam exists.
   * - ``STK_NeoCam_C07``
     - Size target is the detachable GO 3 camera, 25.6 × 54.4 × 23.2 mm. It is
       not shown that NeoCam fits.
   * - ``STK_NeoCam_C08``
     - Water resistance is not required for now. The operating temperature
       range is not defined.
   * - ``STK_NeoCam_C09``
     - The battery direction is a single lithium cell, 3.7 V nominal. Cell,
       capacity and circuit are not selected.
   * - ``STK_NeoCam_C10``
     - When a target is not met, the requirement stays and a gap report with
       options is written. Targets are not lowered silently.
   * - ``STK_NeoCam_C11``
     - Out of scope for the first version: USB webcam use, motion detection
       with alarm, running large AI models on the kit and post-processing on a
       host. They remain extension ideas.
   * - ``STK_NeoCam_C12``
     - Project documentation is written in English (product owner,
       2026-12-20).

.. _stk-neocam-coverage:

6 Coverage by the current firmware
----------------------------------

The table compares each requirement with the firmware baseline named in the
document metadata. "Implemented" means code and host tests exist. The only
hardware evidence is a successful boot with camera detection and SoftAP start:
on 2026-11-16 (see :doc:`../validation/validation`) and again with this
baseline in the NeoCam flash workflow on 2026-12-20. Stream rate, photo
capture and long runs have not been measured on a board.

.. list-table:: Coverage of stakeholder requirements
   :header-rows: 1
   :widths: 16 14 36 34

   * - ID
     - Coverage
     - What exists today
     - What is missing
   * - ``STK_NeoCam_00001``
     - Partly implemented
     - ``/photo`` returns a 2048 × 1536 JPEG and ``/capture`` the latest
       preview frame; the dashboard has a photo button and reports failure.
     - Physical button, storing the photo on the device, hardware validation.
   * - ``STK_NeoCam_00002``
     - Not started
     - None. The firmware runs from USB power and keeps no image.
     - Storage, battery operation, wake-up, local operation.
   * - ``STK_NeoCam_00003``
     - Partly implemented
     - MJPEG ``/stream`` in a browser over the camera's own SoftAP, protected
       by WPA2 with a per-device passphrase; one stream at a time; the
       dashboard reconnects after a lost stream.
     - Measured size, rate and latency; NeoFilos display integration.
   * - ``STK_NeoCam_00004``
     - Not started
     - None.
     - All four module scenarios.
   * - ``STK_NeoCam_00005``
     - Hardware, not started in firmware
     - None in firmware. Power design is in NeoLab.
     - Charge state handling in firmware, if any is needed.
   * - ``STK_NeoCam_00006``
     - Hardware
     - None. No firmware share is identified.
     - Mechanical design and tests.
   * - ``STK_NeoCam_00007``
     - Not started
     - None. No indicator is driven.
     - Indicator control and its states; cover mechanics.
   * - ``STK_NeoCam_00008``
     - Not started
     - None. Bluetooth is not used.
     - Provisioning, permissions, messages, coexistence with Wi-Fi.
   * - ``STK_NeoCam_00009``
     - Not started
     - None. No microphone, storage or container code exists.
     - Audio capture, microSD, file format, synchronization.
   * - ``STK_NeoCam_00010``
     - Not started
     - A 1280 × 720 *preview* profile with a 30 FPS target exists, not
       validated. It is not a recording.
     - Recording path and proof of 720p at 30 FPS.
   * - ``STK_NeoCam_00011``
     - Not started
     - None.
     - Recording, segmenting, 60-minute soak, battery runtime.
   * - ``STK_NeoCam_00012``
     - Not started
     - Preview without recording exists, over SoftAP.
     - Station mode, preview during recording, 720p at 12 FPS measurement.
   * - ``STK_NeoCam_00013``
     - Not started
     - None.
     - Recording state machine, storage and low-battery handling.
   * - ``STK_NeoCam_00014``
     - Not started
     - None.
     - All modes and stored settings.
   * - ``STK_NeoCam_00015``
     - Implemented, not verified on the board
     - The camera joins an external Wi-Fi network next to its own access point.
       The user enters the network once on the dashboard; a phone on the external
       network then reaches the camera and keeps its Internet access. Host
       tests pass. See :doc:`software-requirements-external-network`.
     - The test on the board in section 6.3 of
       :doc:`software-requirements-external-network`. A sign-in for the web
       interface, now that every device on the external network can reach it
       (``STK_NeoCam_OP04``).

In the terms of the source, the firmware has reached the bench prototype:
photo and live view over Wi-Fi from USB power (stage P1), without the P1
measurements.

6.1 Differences between the firmware and the source decisions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Decisions are those of the product owner on 2026-12-20. An open row still
needs one: change the firmware, or update the source and this page.

.. list-table:: Differences and decisions
   :header-rows: 1
   :widths: 14 26 24 36

   * - Topic
     - Source
     - Firmware
     - Decision
   * - Order of work
     - The firmware plan puts recording to microSD over USB first (D3, D4)
       and Wi-Fi preview later (D6).
     - Wi-Fi preview and photo were built first, as in the earlier
       development plan (P1). Recording is not started.
     - **Decided:** Wi-Fi preview comes first. The firmware order stands and
       the source plan is to be updated.
   * - Pinned versions
     - ESP-IDF 5.5.6, esp32-camera 2.1.9, esp_muxer 1.2.4.
     - ESP-IDF 6.0.1, esp32-camera 2.1.7, esp_jpeg 1.3.1.
     - **Decided:** the latest stable ESP-IDF is used
       (``STK_NeoCam_C02``). On 2026-12-20 that is v6.1.1, so the firmware
       is one minor release behind and an update is due.
   * - Wi-Fi role
     - NeoCam joins an existing network as a station. The source also notes
       that Wi-Fi and Mesh coexistence is described for station mode.
     - NeoCam opens its own SoftAP.
     - **Decided:** Wi-Fi stays, and the phone must keep its Internet
       access (``STK_NeoCam_00015``). On 2026-12-20 the product owner chose
       station mode with the SoftAP kept for first setup and as a fallback.
       This matches the source for normal use and keeps the firmware's SoftAP.
   * - Control channel
     - A USB console is the first control and diagnostic channel.
     - Control is over HTTP; the serial console carries logs only.
     - Open (``STK_NeoCam_OP06``).

7 Traceability
--------------

Upward, each requirement cites its source in the **Source ID** column and in
:ref:`stk-neocam-sources`.

Downward, no system requirements exist yet, so the links below go directly to
the documents that already serve a stakeholder requirement. Except for
``STK_NeoCam_00015``, whose software requirements cite it, the links were
assigned for this document; the module documents do not cite a stakeholder
requirement themselves yet.

.. list-table:: Existing documents serving a stakeholder requirement
   :header-rows: 1
   :widths: 22 78

   * - Stakeholder requirement
     - Existing items
   * - ``STK_NeoCam_00001``
     - ``NEOCAM-SWS-CamPipe-002`` in :doc:`../specifications/CamPipe`;
       ``NEOCAM-SWS-CamApp-001`` and ``NEOCAM-SWS-CamApp-003`` in
       :doc:`../specifications/CamApp`;
       ``NEOCAM-SWS-HttpSrv-001`` and ``NEOCAM-SWS-HttpSrv-002`` in
       :doc:`../specifications/HttpSrv`.
   * - ``STK_NeoCam_00003``
     - ``NEOCAM-SWS-CamPipe-001`` in :doc:`../specifications/CamPipe`;
       ``NEOCAM-SWS-CamIo-001`` in :doc:`../specifications/CamIo`;
       ``NEOCAM-SWS-HttpSrv-001`` to ``NEOCAM-SWS-HttpSrv-003`` in
       :doc:`../specifications/HttpSrv`;
       ``SRS_WifiStack_00001`` to ``SRS_WifiStack_00009`` in
       :doc:`../specifications/WifiStack_SRS` (authorized viewing);
       ``NEOCAM-SWS-WifiStack-001`` to ``NEOCAM-SWS-WifiStack-006`` in
       :doc:`../specifications/WifiStack`.
   * - ``STK_NeoCam_00015``
     - ``SRS_NeoCam_00001`` to ``SRS_NeoCam_00010`` in
       :doc:`software-requirements-external-network`, which names the module
       requirements and specifications that refine them.
   * - ``STK_NeoCam_C03``
     - :doc:`../architecture/architecture`; ``NEOCAM-SWS-Rte-001`` and
       ``NEOCAM-SWS-Rte-002`` in :doc:`../specifications/Rte`; the
       architecture checks of the host test runner.
   * - All others
     - None.

The specifications of BootCtrl, BswLib, CUCEL, EbOs and LocalTime describe
platform services. They support every requirement and are not mapped to a
single one.

8 Open points
-------------

.. list-table:: Open points
   :header-rows: 1
   :widths: 20 80

   * - ID
     - Open point
   * - ``STK_NeoCam_OP01``
     - State the problem the intended user has today and the reason to
       choose NeoCam over an existing camera. The user group itself was
       decided on 2026-12-20. See :ref:`stk-neocam-context`.
   * - ``STK_NeoCam_OP02``
     - Set a price target for one NeoCam and define the scope of the earlier
       budget (``STK_NeoCam_C06``).
   * - ``STK_NeoCam_OP03``
     - Fix the battery runtime for standalone photo use and for recording
       without preview (``STK_NeoCam_00002``, ``STK_NeoCam_00011``).
   * - ``STK_NeoCam_OP04``
     - Decide how viewing is authorized on the final product
       (``STK_NeoCam_00003``). The per-device SoftAP passphrase is the only
       mechanism on the camera's own access point. On the external network there
       is none: every device on that network can view and control the camera.
   * - ``STK_NeoCam_OP05``
     - Confirm or change the *Proposed* requirements ``STK_NeoCam_00013`` and
       ``STK_NeoCam_00014``.
   * - ``STK_NeoCam_OP06``
     - Decide the control channel, the remaining open row in section 6.1.
       The Wi-Fi network mode was decided on 2026-12-20.
   * - ``STK_NeoCam_OP07``
     - Write the system requirements (SYS.2) against these IDs and add the
       stakeholder reference to each module requirements document.
   * - ``STK_NeoCam_OP08``
     - Define the operating temperature range and decide on water protection
       (``STK_NeoCam_C08``).
   * - ``STK_NeoCam_OP09``
     - Carry the decisions of 2026-12-20 back into the NeoLab source
       documents.

.. _stk-neocam-sources:

9 Source documents
------------------

All links point to the source baseline commit named in the document metadata.

.. list-table:: Source documents
   :header-rows: 1
   :widths: 36 64

   * - Document
     - Used for
   * - `NeoCam concept README
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/README.md>`__
     - Product statement, design principles, prototype platform, price note.
   * - `Product features
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/product-features.md>`__
     - ``CAM-F01`` to ``CAM-F08``, module scenarios, extension ideas.
   * - `Standalone video and audio problem
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/standalone-video-audio-problem.md>`__
     - Recording with sound, quality, duration, preview while recording, size,
       water and temperature.
   * - `Standalone normal recording behaviour
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/standalone-normal-recording-behavior.md>`__
     - Proposed recording, button, storage and low-battery behaviour.
   * - `Firmware design and development plan
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/software-development-plan.md>`__
     - GO 3 benchmark, agreed decisions, scope groups, stages ``D0`` to
       ``D9``, acceptance gates.
   * - `Preparation and development plan
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/neocam/development-plan.md>`__
     - Prototype stages ``P0`` to ``P6`` and their pass criteria.
   * - `NeoFilos system design
       <https://github.com/NeoTech-vietnam/NeoLab/blob/f6e94115c84e90af3e0e6297fb3fe900480aa4c1/concepts/modular-desk-clock/neofilos-system-design.md>`__
     - The module system NeoCam belongs to.
