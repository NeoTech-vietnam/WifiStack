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
   * - 2026-12-20
     - 1.1
     - External network requirements ``SRS_WifiStack_00010`` to ``-00018``: the camera joins a Wi-Fi network chosen by the user as a station next to its SoftAP. Each requirement names the test cases that verify it. Derived from ``SRS_NeoCam_00001`` to ``-00010`` in ``NEOCAM-SRS-ExternalNetwork``.

1 Scope
-------

These requirements cover how the NeoCam SoftAP obtains its network name and
passphrase, and how the camera joins an external network next to that
SoftAP. They are written so each one can be verified by a host test, a
build check, an inspection or a test on the board. The specification
(:ref:`sws-wifistack`) traces every ``SWS`` item back to the ``SRS`` items below.

2 Background
------------

Up to release ``wifistack/1.0.0@neotech/prototype`` every device was built with
the same SSID and passphrase in ``Conf/WifiStack/WifiMgr_Cfg.c``. Anyone who
read the public source or one device could join every camera's network. The
requirements ``SRS_WifiStack_00001`` to ``-00009`` remove that shared secret.

With the SoftAP alone, a phone has to leave its normal Wi-Fi to see the
camera, and loses its Internet access while it does. Stakeholder requirement
``STK_NeoCam_00015`` asks that the phone keeps its Internet access while it
shows the live picture. The product owner chose the following design on
2026-12-20: the camera joins the external network as a station and keeps its own
SoftAP for first setup and as a fallback. The software requirements for the
whole feature are in ``NEOCAM-SRS-ExternalNetwork`` in the integration repository;
``SRS_WifiStack_00010`` to ``-00018`` are the part allocated to this module.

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
   * - ``SRS_WifiStack_00010``
     - The module shall be able to join one external network as a station while the SoftAP stays in operation. The SoftAP shall remain available in every state of the external network link. Derived from ``SRS_NeoCam_00001``, ``-00002``.
     - Host test ``TC_WifiStack_NET_005``, ``-007`` for the service sequence; test on the board for coexistence.
   * - ``SRS_WifiStack_00011``
     - An external network shall be accepted only with a 1–32-byte name and a printable 8–63-character passphrase. The station shall join only networks that offer WPA2-Personal or stronger; open, WEP and WPA-only networks shall not be joined. Derived from ``SRS_NeoCam_00001``.
     - Host test ``TC_WifiStack_NET_004``; inspection of the ESP-IDF adapter.
   * - ``SRS_WifiStack_00012``
     - The selected external network shall be kept in persistent device storage, apart from the SoftAP credentials so that neither record can overwrite the other, and shall be selected again at startup before the radio starts. Derived from ``SRS_NeoCam_00004``.
     - Host test ``TC_WifiStack_NET_005``, ``-006`` with a stand-in credential store; inspection of the storage keys.
   * - ``SRS_WifiStack_00013``
     - A missing, corrupt or unreadable external network record, or a driver that refuses it, shall not prevent the SoftAP from starting. Derived from ``SRS_NeoCam_00002``.
     - Host test ``TC_WifiStack_NET_003``, ``-011``.
   * - ``SRS_WifiStack_00014``
     - The module shall report the state of the external network link (not configured, connecting, connected), the cause of the latest failed attempt (network not found, passphrase rejected, other), the network name and the IPv4 address obtained. The report shall not be able to carry the passphrase. Derived from ``SRS_NeoCam_00005``, ``-00007``.
     - Host test ``TC_WifiStack_NET_005``; build check (the status type has no passphrase field).
   * - ``SRS_WifiStack_00015``
     - When an attempt fails or the link is lost, the module shall try again without user action. After a small number of quick attempts it shall space the attempts, and space them further while a client is connected to the SoftAP, so that searching for an absent network disturbs the SoftAP rarely. It shall not stop trying. Derived from ``SRS_NeoCam_00008``.
     - Inspection of the ESP-IDF adapter; test on the board.
   * - ``SRS_WifiStack_00016``
     - The module shall be able to forget the external network: erase the stored record and return to SoftAP-only operation. Derived from ``SRS_NeoCam_00006``.
     - Host test ``TC_WifiStack_NET_009``, ``-010``.
   * - ``SRS_WifiStack_00017``
     - The external network passphrase shall never be logged, whatever the development logging option says. Temporary copies shall be cleared after use. A join that cannot be stored or applied shall leave no stored record. Derived from ``SRS_NeoCam_00007``, ``-00010``.
     - Host test ``TC_WifiStack_NET_008`` for the all-or-nothing behavior; inspection of the ESP-IDF adapter.
   * - ``SRS_WifiStack_00018``
     - The external network services shall be callable from application tasks while the camera runs, and shall be serialized with each other.
     - Host test ``TC_WifiStack_NET_001``, ``-002`` with a mutex stand-in that rejects nested or unbalanced use.

4 Out of scope
--------------

* Encrypting the NVS partition and enabling flash encryption. These need eFuse
  programming, which cannot be undone, and are tracked as a separate release task.
* Changing the SoftAP passphrase from the camera's web interface.
* Open, WEP, WPA-only and enterprise (802.1X) external networks, and more than one stored external network.
* Finding the camera on the external network by name (mDNS). The user reads the address from the dashboard or from the device list of that network.
