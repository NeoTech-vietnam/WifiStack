.. _srs-wifistack:

Software Requirements of WifiStack
==================================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SRS-WifiStack``
   * - Owner
     - NeoCam integration
   * - Status
     - Draft for review
   * - Process reference
     - ASPICE SWE.1 (software requirements analysis); refined by ``NEOCAM-SWS-WifiStack`` (SWE.2/SWE.3)

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-12-12
     - 1.0
     - Initial requirements. Introduces per-device SoftAP credentials and removes the firmware-wide SSID and passphrase.

1 Scope
-------

These requirements cover how the NeoCam SoftAP obtains its network name and
passphrase. They are written so each one can be verified by a host test, a
build check or an inspection. The specification (:ref:`sws-wifistack`) traces
every ``SWS`` item back to the ``SRS`` items below.

2 Background
------------

Up to release ``wifistack/1.0.0@neotech/prototype`` every device was built with
the same SSID and passphrase in ``Conf/WifiStack/WifiMgr_Cfg.c``. Anyone who
read the public source or one device could join every camera's network. The
requirements below remove that shared secret.

3 Requirements
--------------

.. list-table:: Software requirements
   :header-rows: 1
   :widths: 20 50 30

   * - ID
     - Requirement
     - Verification method
   * - ``SRS_WifiStack_00001``
     - Firmware images and product configuration shall contain no SoftAP passphrase.
     - Inspection of ``Conf/WifiStack``; build check (configuration type has no passphrase field).
   * - ``SRS_WifiStack_00002``
     - Each device shall use SoftAP credentials that are unique to it, read at startup from persistent device storage.
     - Host test with a fake credential store.
   * - ``SRS_WifiStack_00003``
     - Credentials written at the factory shall take precedence and shall never be overwritten by the firmware.
     - Host test.
   * - ``SRS_WifiStack_00004``
     - Release builds shall start the SoftAP only when factory credentials are present (fail closed).
     - Host test; build check rejecting release builds that log the passphrase.
   * - ``SRS_WifiStack_00005``
     - Development builds may create credentials on first boot. The passphrase shall come from a true random source with at least 80 bits of entropy and shall be persisted so it is stable across reboots.
     - Host test for format, persistence and reuse; inspection of the entropy source.
   * - ``SRS_WifiStack_00006``
     - The SoftAP shall always use WPA2-PSK with a printable 8–63 character passphrase; open networks shall be rejected.
     - Host test.
   * - ``SRS_WifiStack_00007``
     - A corrupt or unreadable credential record shall be reported as an error, not silently replaced.
     - Host test.
   * - ``SRS_WifiStack_00008``
     - The passphrase shall not remain in temporary RAM buffers after the driver is configured, and shall be logged only when a development option enables it.
     - Host test for wiping on failure; inspection of the ESP-IDF adapter.
   * - ``SRS_WifiStack_00009``
     - The factory shall have a tool that creates a device's credentials, the NVS image to flash and a label record, using the same format as the firmware.
     - Tooling test ``test/test_provision_wifi.py`` in neocam_csw.

4 Out of scope
--------------

* Encrypting the NVS partition and enabling flash encryption. These need eFuse
  programming, which cannot be undone, and are tracked as a separate release task.
* Changing the passphrase from the camera's web interface.
