.. _wi-ci-module-concurrency:

Work item: module integration concurrency
=========================================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document IDs
     - ``NEOCAM-SRS-CI-001``, ``NEOCAM-SWS-CI-001``
   * - Owner
     - NeoCam integration
   * - Status
     - Proposed
   * - Affected item
     - ``.github/workflows/module-integration.yml``

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-12-12
     - 1.0
     - Initial version.

1 Problem report
----------------

On 2026-11-23 WifiStack ``feat/wifistack`` (``bf4b31b``) and WifiStack ``main``
(``96bc463``) were pushed about one minute apart. Both dispatched
``module-integration.yml`` on ``neocam_csw`` ``feat/wifistack``. Both runs shared
the concurrency group ``module-integration-<ref>-WifiStack``, so the second run
cancelled the first
(`run 45211075907 <https://github.com/NeoTech-vietnam/neocam_csw/actions/runs/45211075907>`__).
The WifiStack check reports a cancelled reference build as a failure, so
``feat/wifistack`` has shown a failed reference build since then, although the
code builds (the ``main`` run, with identical module sources,
`passed <https://github.com/NeoTech-vietnam/neocam_csw/actions/runs/45211339092>`__).

2 Software requirement (SRS)
----------------------------

.. list-table::
   :header-rows: 1

   * - ID
     - Requirement
   * - ``NEOCAM-SRS-CI-001``
     - A reference integration build started for one module commit shall not be
       cancelled by a build started for a different commit of the same module.
       Every pushed module commit shall receive its own reported result.

3 Software specification (SWS)
------------------------------

.. list-table::
   :header-rows: 1

   * - ID
     - Specification
     - Satisfies
   * - ``NEOCAM-SWS-CI-001``
     - The ``module-integration.yml`` concurrency group shall be
       ``module-integration-${{ github.ref }}-${{ inputs.package }}-${{ inputs.package_ref }}``
       with ``cancel-in-progress: true``. Only a repeated dispatch of the same
       module commit to the same target branch replaces a running build.
     - ``NEOCAM-SRS-CI-001``

4 Verification
--------------

.. list-table::
   :header-rows: 1

   * - ID
     - Method
     - Expected result
   * - ``NEOCAM-SWS-CI-001``
     - Review, and the YAML parses. After merge into ``feat/wifistack``, push two
       WifiStack branches within one minute.
     - Both ``neocam_csw`` module runs complete and both WifiStack checks report
       their own result.

5 Impact
--------

* Behaviour change: :ref:`module-integration restriction <module-integration-restrictions>`
  previously let a newer push cancel an older one. Rapid pushes now each use
  runner time.
* Receivers run the workflow file from the target branch. Each ``feat/*`` branch
  picks up the change only after it is merged or cherry-picked there.
* Out of scope: WifiStack PR #2 fails with HTTP 401 because the WifiStack
  ``INTEGRATION_DISPATCH_TOKEN`` secret is no longer valid. Renew it as described
  in the credential setup section of the module-integration guide.
