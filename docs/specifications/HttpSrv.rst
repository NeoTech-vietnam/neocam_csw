.. _sws-httpsrv:

Specification of HttpSrv
========================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SWS-HttpSrv``
   * - Owner
     - NeoCam integration
   * - Status
     - Reference for the selected NeoCam release
   * - Selected ref
     - Commit ``ab495d9`` (external network change, after ``httpsrv/1.0.0@neotech/prototype``)
   * - Source commit
     - `ab495d94a9230136533f251c4fb09d9969aa8d8e <https://github.com/NeoTech-vietnam/HttpSrv/tree/ab495d94a9230136533f251c4fb09d9969aa8d8e>`__

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-11-22
     - 1.0
     - Initial specification of the manifest-selected implementation.
   * - 2026-12-20
     - 1.1
     - External network endpoints ``GET``, ``POST`` and ``DELETE /api/network`` (``NEOCAM-SWS-HttpSrv-004`` to ``-006``), allocated from ``SRS_NeoCam_00003``, ``-00005``, ``-00006``, ``-00007``, ``-00009`` and ``-00010`` in ``NEOCAM-SRS-ExternalNetwork``. The handler table grows from the SDK default of 8 to 10 entries. Each new or changed function, type and setting carries a ``TRACE[...]`` comment with its requirement IDs, and each test case has an ID.

.. contents:: Contents
   :local:
   :depth: 2

1 Introduction and functional overview
--------------------------------------

HttpSrv owns ESP-IDF HTTP transport for NeoCam. It attaches application callbacks, registers routes, and runs one asynchronous MJPEG worker and one asynchronous image worker. It also carries the external network setup commands of the dashboard to the application.

2 Acronyms and abbreviations
----------------------------

.. list-table:: Terminology
   :header-rows: 1

   * - Term
     - Meaning
   * - HTTP
     - Hypertext Transfer Protocol.
   * - MJPEG
     - Multipart stream of JPEG frames.
   * - Async request
     - Request transferred from the server handler to a worker.
   * - Send deadline
     - Absolute transport deadline for one frame or image payload.

3 Related documentation
-----------------------

* :doc:`NeoCam architecture and adaptation profile <../architecture/architecture>`
* :doc:`../operations/runtime`
* :doc:`../validation/optimization`

4 Constraints and assumptions
-----------------------------

* Start and stop belong to the composition owner. Keep callback targets and camera resources alive until stop succeeds.
* The stream and image workers can run concurrently. A second request for an occupied worker is rejected.
* The image send deadline begins after the capture callback returns. It does not bound capture or profile restoration time.
* The server listens on every network interface: the camera's own access point and, once joined, the external network. It has no user authentication. Every device on either network can use every endpoint, including the external network commands.
* Requests use plain HTTP. An external network passphrase sent to ``POST /api/network`` is protected only by the encryption of the Wi-Fi link it travels on.
* Join and forget commands run on the HTTP server task and write NVS. They do not use a worker slot.

5 Dependencies and file structure
---------------------------------

.. list-table:: Dependencies
   :header-rows: 1

   * - Dependency
     - Purpose
   * - :doc:`NeoContracts`
     - Defines callbacks, frame leases and result codes.
   * - :doc:`LocalTime`
     - Supplies send and shutdown deadlines.
   * - :doc:`Rte`
     - Supplies the product's wired HTTP port table.
   * - ESP-IDF HTTP server, lwIP and FreeRTOS
     - Provide route handlers, sockets, worker tasks and the state lock.

**Source files**

`HttpSrv.h <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv.h>`__, `HttpSrv_ConfigTypes.h <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv_ConfigTypes.h>`__, `HttpSrv.c <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv.c>`__, `HttpSrv_EspIdf.c <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv_EspIdf.c>`__, `HttpSrv_Internal.h <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv_Internal.h>`__, `HttpSrv_MemMap.h <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/HttpSrv_MemMap.h>`__, `module.cmake <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/module.cmake>`__.

6 Requirements traceability
---------------------------

.. list-table:: Requirements traceability
   :header-rows: 1

   * - Requirement
     - Description
     - Satisfied by
     - Verification evidence
   * - ``NEOCAM-SWS-HttpSrv-001``
     - Keep image transfer work off the synchronous server task.
     - :ref:`Route registration and separation <sws-httpsrv-routes>`
     - `test/test_http_srv.c <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/test/test_http_srv.c>`__
   * - ``NEOCAM-SWS-HttpSrv-002``
     - Release a borrowed frame and finish the async request on failure.
     - :ref:`Bounded send and lease cleanup <sws-httpsrv-leases>`
     - `test/test_http_srv.c <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/test/test_http_srv.c>`__
   * - ``NEOCAM-SWS-HttpSrv-003``
     - Keep the server live when asynchronous workers have not quiesced.
     - :ref:`Quiescent shutdown <sws-httpsrv-shutdown>`
     - `test/test_http_srv.c <https://github.com/NeoTech-vietnam/HttpSrv/blob/ab495d94a9230136533f251c4fb09d9969aa8d8e/test/test_http_srv.c>`__

   * - ``NEOCAM-SWS-HttpSrv-004``
     - Serve the external network status and accept join and forget commands through the application ports, and answer with an error when the application could not store or apply a join. Allocated from ``SRS_NeoCam_00003``, ``-00005``, ``-00006``, ``-00010``.
     - :ref:`External network commands <sws-httpsrv-network>`
     - ``test/test_http_srv.c``, cases ``TC_HttpSrv_NET_001`` to ``-005`` and ``-007`` to ``-009``
   * - ``NEOCAM-SWS-HttpSrv-005``
     - Accept a join command only as ``application/json``, so that a page of another website cannot send one from the user's browser. Allocated from ``SRS_NeoCam_00009``.
     - :ref:`External network commands <sws-httpsrv-network>`
     - ``test/test_http_srv.c``, case ``TC_HttpSrv_NET_006``
   * - ``NEOCAM-SWS-HttpSrv-006``
     - Clear the request body and the parsed name and passphrase from the task stack before any response is written, and never log or echo them. Allocated from ``SRS_NeoCam_00007``.
     - :ref:`External network commands <sws-httpsrv-network>`
     - Inspection of ``HttpSrv_EspIdf.c``

7 Functional specification
--------------------------

.. _sws-httpsrv-routes:

Route registration and separation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The HTTP task serves dashboard, metrics and profile control. Stream and image requests claim separate worker slots. The image slot is shared by preview capture and still photo. Application handlers operate through the configured port table.

.. _sws-httpsrv-leases:

Bounded send and lease cleanup
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Worker sends use absolute deadlines and nonblocking socket writes. A served frame is released once whether sending succeeds or fails. Worker cleanup completes the async request and frees the worker slot.

.. _sws-httpsrv-shutdown:

Quiescent shutdown
~~~~~~~~~~~~~~~~~~

Stop marks the transport stopping and rejects new worker requests. It waits to the configured deadline for async workers and only then invokes the server stop. A timeout leaves state allocated for retry.

.. _sws-httpsrv-network:

External network commands
~~~~~~~~~~~~~~~~~~~~~~~~~

``GET /api/network`` returns the JSON text produced by the ``network`` port.

``POST /api/network`` takes one JSON object with exactly the members ``ssid`` and ``password``, both strings, in either order: ``{"ssid":"name","password":"passphrase"}``. The handler works in this order:

#. Without a ``Content-Type`` that is ``application/json``, optionally followed by parameters, it answers HTTP 415. Browsers send this content type across sites only after a preflight request, which the camera does not answer, so a foreign page cannot issue the command.
#. An empty body or one over 384 bytes is answered with HTTP 400.
#. The body is read into a stack buffer and parsed. Whitespace around tokens is accepted. In strings, bytes above 0x7F pass unchanged (network names are UTF-8), ``\"``, ``\\`` and ``\/`` are unescaped and ``\uXXXX`` is written as UTF-8. Control characters, any other escape, ``\u`` values below 0x20, surrogates, unknown or repeated members, a name over 32 bytes, a passphrase over 63 bytes and trailing text are rejected.
#. The body buffer is cleared. A parsed command is passed to the ``join_network`` port. Then the name and passphrase buffers are cleared.
#. The answer is HTTP 400 for a rejected body or a ``NEO_E_PARAM`` result, 409 for ``NEO_E_BUSY``, 500 for any other failure and 202 with ``{"accepted":true}`` on success. Joining continues after the answer; the client follows it with ``GET /api/network``.

``DELETE /api/network`` calls the ``forget_network`` port and answers 202, 409 or 500 in the same way. Browsers preflight every cross-site ``DELETE``, so it needs no further check.

The three routes bring the table to ten handlers. ``HttpSrv_BackendStart`` sets ``max_uri_handlers`` to the size of the route table because the SDK default is eight.

Error classification
~~~~~~~~~~~~~~~~~~~~

Start reports malformed ports or settings, existing ownership, allocation errors and native start/route failures via ``NEO_E_PARAM``, ``NEO_E_STATE``, ``NEO_E_MEMORY``, ``NEO_E_IO``. Stop can return ``NEO_E_TIMEOUT`` while workers remain active or ``NEO_E_IO`` if native stop fails. An occupied worker produces HTTP 503.

8 API specification
-------------------

.. list-table:: HttpSrv_ConfigType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``HttpSrv_ConfigType``
   * - Kind
     - Structure
   * - Representation / range
     - ``uint16`` port and socket timeout, ``uint32`` stack and deadline fields.
   * - Description
     - HTTP backend settings.
   * - Available via
     - ``HttpSrv_ConfigTypes.h``

.. list-table:: HttpSrv_Config
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``HttpSrv_Config``
   * - Kind
     - Product configuration object
   * - Description
     - Compiled settings owned by the integration repository.
   * - Available via
     - ``HttpSrv_ConfigTypes.h``

.. list-table:: HttpSrv_Start
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``HttpSrv_Start``
   * - Syntax
     - ``Neo_StatusType HttpSrv_Start(const Neo_HttpPortsType *ports)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - ``ports`` complete callback table, copied on start.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``, ``NEO_E_STATE``, ``NEO_E_MEMORY``, ``NEO_E_IO``
   * - Description
     - Starts the server and registers the default routes.
   * - Available via
     - ``HttpSrv.h``

.. list-table:: HttpSrv_Stop
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``HttpSrv_Stop``
   * - Syntax
     - ``Neo_StatusType HttpSrv_Stop(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_TIMEOUT``, ``NEO_E_IO``
   * - Description
     - Waits for workers, stops the server and releases its lock.
   * - Available via
     - ``HttpSrv.h``

HTTP endpoints
~~~~~~~~~~~~~~

.. list-table:: Provided endpoints
   :header-rows: 1

   * - Method and path
     - Contract
   * - ``GET /``
     - Dashboard HTML.
   * - ``GET /metrics``
     - Diagnostic JSON.
   * - ``GET /stream``
     - Multipart JPEG preview, one active stream.
   * - ``GET /capture``
     - One current preview JPEG.
   * - ``GET /photo``
     - Full-resolution JPEG from the application photo callback.
   * - ``GET /api/profile``
     - Current and requested profile, state and presets.
   * - ``POST /api/profile``
     - Accepts a JSON profile selection and returns HTTP 202 on admission.
   * - ``GET /api/network``
     - External network status JSON: ``state`` (``not_configured``, ``connecting``, ``connected``), ``ssid``, ``address`` and ``failure`` (``none``, ``not_found``, ``auth``, ``other``). Never the passphrase.
   * - ``POST /api/network``
     - Accepts ``{"ssid":"name","password":"passphrase"}`` as ``application/json`` and returns HTTP 202 when the camera starts joining. 400, 409, 415 or 500 otherwise.
   * - ``DELETE /api/network``
     - Forgets the external network and returns HTTP 202.

9 Sequence diagrams
-------------------

:ref:`The product sequence diagrams <neocam-runtime-sequences>` show both worker paths and their frame release points.

10 Configuration specification
------------------------------

.. list-table:: HTTP server and worker settings
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Owner
     - ``Conf/HttpSrv/HttpSrv_Cfg.c``
   * - Type
     - ``HttpSrv_ConfigType``
   * - Default
     - TCP port 80, socket wait 2 s, worker stack 6144 B, stop wait 10000 ms, stream frame send 500 ms and image send 5000 ms.
   * - Units or allowed values
     - Positive port and timeouts, worker stack at least 4096 bytes.
   * - Effective
     - Compiled into the firmware and applied when the service starts.
