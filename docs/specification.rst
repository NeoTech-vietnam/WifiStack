.. _sws-wifistack:

Specification of WifiStack
==========================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SWS-WifiStack``
   * - Owner
     - NeoCam integration
   * - Status
     - Reference for the selected NeoCam release
   * - Selected ref
     - ``wifistack/1.0.0@neotech/prototype``
   * - Source commit
     - `364dfb24fdf8b44d763ac7142f0235d4f5919d39 <https://github.com/NeoTech-vietnam/WifiStack/tree/364dfb24fdf8b44d763ac7142f0235d4f5919d39>`__

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-11-22
     - 1.0
     - Initial specification of the manifest-selected implementation.
   * - 2026-12-12
     - 1.1
     - Per-device SoftAP credentials (``NEOCAM-SWS-WifiStack-003`` to ``-006``), refining ``NEOCAM-SRS-WifiStack``. Product configuration no longer holds an SSID or passphrase; open AP mode is removed.
   * - 2026-12-20
     - 1.2
     - External network (``NEOCAM-SWS-WifiStack-007`` to ``-012``), refining ``SRS_WifiStack_00010`` to ``-00018``. The camera joins a Wi-Fi network chosen by the user as a station and keeps its SoftAP. New services ``WifiMgr_JoinNetwork``, ``WifiMgr_ForgetNetwork`` and ``WifiMgr_GetStationStatus``. Host tests pass; behavior on the board is not yet verified. Each new or changed function, type and setting carries a ``TRACE[...]`` comment with its requirement IDs, and each test case has an ID.

.. contents:: Contents
   :local:
   :depth: 2
   :class: this-will-duplicate-information-and-it-is-still-useful-here

1 Introduction and functional overview
--------------------------------------

WifiStack provides a local Wi-Fi access point and, next to it, an optional station link to an external network. WifiMgr validates product settings, resolves the device's own SoftAP credentials, waits for readiness transitions and offers the external network services. WifiCred stores the SoftAP credentials and the external network record in NVS. WifiIf owns the ESP-IDF network interfaces, driver and event registrations.

A phone that is on the external network reaches the camera at the address that network gave it and keeps its Internet access. The SoftAP stays on for first setup and as a fallback when the external network is not in range.

The requirements this specification refines are in the software requirements document ``NEOCAM-SRS-WifiStack``.

2 Acronyms and abbreviations
----------------------------

.. list-table:: Terminology
   :header-rows: 1

   * - Term
     - Meaning
   * - AP
     - Access point.
   * - Station
     - A Wi-Fi client of an access point. Here: the camera as a client of the external network.
   * - External network
     - A Wi-Fi network that the camera does not open itself and that the user chooses for it to join as a station, for example a home router or a phone hotspot.
   * - APSTA
     - ESP-IDF mode in which the SoftAP and the station run on the one radio at the same time.
   * - SSID
     - Wireless network name.
   * - PSK
     - Pre-shared key.
   * - Netif
     - ESP-IDF network interface.
   * - NVS
     - ESP-IDF non-volatile key-value storage.
   * - SRS
     - Software requirements specification.

3 Related documentation
-----------------------

* `NeoCam architecture and adaptation profile <https://neotech-vietnam.github.io/neocam_csw/architecture/architecture.html>`__
* `NeoCam runtime reference <https://neotech-vietnam.github.io/neocam_csw/operations/runtime.html>`__
* `Preview and photo optimization <https://neotech-vietnam.github.io/neocam_csw/validation/optimization.html>`__

4 Constraints and assumptions
-----------------------------

* The SoftAP runs in every mode. The station runs only while an external network is selected.
* The ESP32-S3 has one 2.4 GHz radio. While both links are up, the SoftAP uses the channel of the external network, whatever channel is configured. Clients of the SoftAP are interrupted briefly when the station scans or changes channel.
* Open, WEP, WPA-only and enterprise networks are not joined. 5 GHz networks cannot be seen.
* One external network is stored. Joining another replaces it.
* The external network record is stored in NVS as text, like the SoftAP record. Protecting it at rest needs NVS encryption, which is outside this module.
* BootCtrl serializes lifecycle operations. The readiness flag can be read concurrently. The external network services are serialized with each other by a mutex, not with the lifecycle operations: the caller must not use them during ``WifiMgr_Init`` or ``WifiMgr_Deinit``.
* Read the native error from the serialized lifecycle context because its storage is not an atomic diagnostic channel.

5 Dependencies and file structure
---------------------------------

.. list-table:: Dependencies
   :header-rows: 1

   * - Dependency
     - Purpose
   * - `NeoContracts <https://neotech-vietnam.github.io/NeoContracts/specification.html>`__
     - Defines shared status and platform types.
   * - `EbOs <https://neotech-vietnam.github.io/EbOs/specification.html>`__
     - Delays readiness polls and provides the mutex that serializes the external network services.
   * - `LocalTime <https://neotech-vietnam.github.io/LocalTime/specification.html>`__
     - Measures the readiness wait deadline.
   * - ESP-IDF esp_wifi, esp_netif, esp_event, esp_timer and C atomics
     - ESP-IDF networking backend. The timer spaces the external network attempts.
   * - ESP-IDF nvs_flash, esp_mac, esp_random and bootloader_support
     - Credential storage, device identity and the RNG entropy source. BootCtrl initializes NVS before WifiMgr_Init.

**Source files**

`WifiMgr/WifiMgr.h <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiMgr/WifiMgr.h>`__, `WifiMgr/WifiMgr_ConfigTypes.h <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiMgr/WifiMgr_ConfigTypes.h>`__, `WifiMgr/WifiMgr_Config.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiMgr/WifiMgr_Config.c>`__, `WifiMgr/WifiMgr.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiMgr/WifiMgr.c>`__, `WifiIf/WifiIf.h <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiIf/WifiIf.h>`__, `WifiIf/WifiIf_EspIdf.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiIf/WifiIf_EspIdf.c>`__, `module.cmake <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/module.cmake>`__.

Added in revision 1.1: ``WifiMgr/WifiMgr_Credentials.c``, ``WifiIf/WifiCred.h``, ``WifiIf/WifiCred_EspIdf.c`` and ``test/test_wifi_credentials.c``.

6 Requirements traceability
---------------------------

.. list-table:: Requirements traceability
   :header-rows: 1

   * - Requirement
     - Description
     - Satisfied by
     - Verification evidence
   * - ``NEOCAM-SWS-WifiStack-001``
     - Validate configuration and wait for event-driven AP state.
     - :ref:`WifiMgr validation and readiness <sws-wifistack-manager>`
     - `test/test_wifi_config.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/test/test_wifi_config.c>`__, `test/test_wifi_manager.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/test/test_wifi_manager.c>`__
   * - ``NEOCAM-SWS-WifiStack-002``
     - Manage AP resources and publish Wi-Fi event readiness.
     - :ref:`WifiIf ownership and events <sws-wifistack-adapter>`
     - `WifiIf/WifiIf_EspIdf.c <https://github.com/NeoTech-vietnam/WifiStack/blob/364dfb24fdf8b44d763ac7142f0235d4f5919d39/WifiIf/WifiIf_EspIdf.c>`__. Host tests use a fake WifiIf.
   * - ``NEOCAM-SWS-WifiStack-003``
     - Resolve per-device credentials from NVS before the driver is initialized. Factory records win and are never rewritten; the required policy fails closed. Refines ``SRS_WifiStack_00001``, ``-00002``, ``-00003``, ``-00004``, ``-00007``.
     - :ref:`Credential resolution <sws-wifistack-credentials>`
     - ``test/test_wifi_credentials.c``, ``test/test_wifi_manager.c``
   * - ``NEOCAM-SWS-WifiStack-004``
     - Under the generate policy, derive the SSID from the SoftAP MAC and create a 16-symbol passphrase (80 bits) from the hardware RNG, then persist it. Refines ``SRS_WifiStack_00005``.
     - :ref:`Credential resolution <sws-wifistack-credentials>`
     - ``test/test_wifi_credentials.c``; inspection of ``WifiIf/WifiCred_EspIdf.c``
   * - ``NEOCAM-SWS-WifiStack-005``
     - Accept only a 1–32-byte SSID and a printable 8–63-character passphrase, and configure WPA2-PSK. Refines ``SRS_WifiStack_00006``.
     - :ref:`WifiMgr validation and readiness <sws-wifistack-manager>`
     - ``test/test_wifi_config.c``
   * - ``NEOCAM-SWS-WifiStack-006``
     - Wipe temporary credential buffers on every exit from initialization and log the passphrase only when ``log_credentials`` is set. Refines ``SRS_WifiStack_00008``.
     - :ref:`Credential resolution <sws-wifistack-credentials>`
     - ``test/test_wifi_credentials.c``; inspection of ``WifiIf/WifiIf_EspIdf.c``
   * - ``NEOCAM-SWS-WifiStack-007``
     - Offer join, forget and status services for one external network, serialized by a mutex. A join validates, stores, then selects the network; if storing or selecting fails, the record is erased and the module returns to SoftAP-only. Refines ``SRS_WifiStack_00010``, ``-00011``, ``-00016``, ``-00017``, ``-00018``.
     - :ref:`External network services <sws-wifistack-external>`
     - ``test/test_wifi_manager.c``, cases ``TC_WifiStack_NET_001``, ``-002``, ``-004``, ``-005`` and ``-007`` to ``-010``
   * - ``NEOCAM-SWS-WifiStack-008``
     - Keep the external network in NVS keys ``sta_ssid`` and ``sta_psk``, apart from the SoftAP keys, and select it again in ``WifiMgr_Init`` before the radio starts. A missing, invalid or unreadable record, or a driver refusal, leaves SoftAP-only operation and does not fail initialization. Refines ``SRS_WifiStack_00012``, ``-00013``.
     - :ref:`External network services <sws-wifistack-external>`
     - ``test/test_wifi_manager.c``, cases ``TC_WifiStack_NET_003``, ``-006`` and ``-011``; inspection of ``WifiIf/WifiCred_EspIdf.c``
   * - ``NEOCAM-SWS-WifiStack-009``
     - Create the station interface at initialization and keep the driver in AP mode until a network is selected, then in APSTA mode. Join only WPA2-Personal or stronger. Refines ``SRS_WifiStack_00010``, ``-00011``.
     - :ref:`Station link in WifiIf <sws-wifistack-station>`
     - Inspection of ``WifiIf/WifiIf_EspIdf.c``; firmware build. Test on the board pending.
   * - ``NEOCAM-SWS-WifiStack-010``
     - Derive the link state, the cause of the latest failure and the IPv4 address from driver events and publish them as an atomic snapshot. The status type carries the network name and no passphrase. Refines ``SRS_WifiStack_00014``.
     - :ref:`Station link in WifiIf <sws-wifistack-station>`
     - ``test/test_wifi_manager.c``, case ``TC_WifiStack_NET_005``; inspection of ``WifiIf/WifiIf_EspIdf.c``. Test on the board pending.
   * - ``NEOCAM-SWS-WifiStack-011``
     - Retry a failed or lost link without end: three attempts one second apart, then one every 30 seconds, or every 2 minutes while a client is connected to the SoftAP. Refines ``SRS_WifiStack_00015``.
     - :ref:`Station link in WifiIf <sws-wifistack-station>`
     - Inspection of ``WifiIf/WifiIf_EspIdf.c``. Test on the board pending.
   * - ``NEOCAM-SWS-WifiStack-012``
     - Never log the external network passphrase, and clear the native configuration and every temporary copy after use. Refines ``SRS_WifiStack_00017``.
     - :ref:`External network services <sws-wifistack-external>`
     - Inspection of ``WifiMgr/WifiMgr.c`` and ``WifiIf/WifiIf_EspIdf.c``

7 Functional specification
--------------------------

.. _sws-wifistack-manager:

WifiMgr validation and readiness
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

WifiMgr accepts a 1–27-byte printable SSID prefix, a known provisioning policy, channel 1–11, 1–10 clients and 20 or 40 MHz. Resolved credentials must have a 1–32-byte SSID and a printable 8–63-character passphrase; an empty passphrase (open AP) is rejected. Start and stop poll WifiIf readiness at 10 ms intervals up to the configured deadline. Failed start waiting triggers a best-effort stop.

.. _sws-wifistack-adapter:

.. _sws-wifistack-credentials:

Credential resolution
~~~~~~~~~~~~~~~~~~~~~

``WifiMgr_Init`` calls ``WifiMgr_ResolveCredentials`` before ``WifiIf_Init``:

#. ``WifiCred_Load`` reads namespace ``neo_wifi`` keys ``ssid`` and ``psk``. A valid record is used as-is under either policy.
#. A record that fails validation returns ``NEO_E_PARAM``. Other storage failures are returned unchanged. Neither case writes to storage.
#. When no record exists (``NEO_E_NOT_READY``), the ``WIFIMGR_PROVISION_REQUIRED`` policy returns ``NEO_E_NOT_READY`` and the AP does not start.
#. Under ``WIFIMGR_PROVISION_GENERATE`` the SSID is ``<ssid_prefix>-XXXX``, where ``XXXX`` is the last two SoftAP MAC bytes in upper-case hex. The passphrase is 16 symbols from ``23456789ABCDEFGHJKLMNPQRSTUVWXYZ`` in four dash-separated groups, one random byte per symbol masked to 5 bits. The ESP-IDF backend enables the SAR ADC entropy source around ``esp_fill_random`` because RF is still off. The record is stored with ``WifiCred_Store`` and reused on later boots.

The resolved structure is wiped on every failure, and ``WifiMgr_Init`` wipes its stack copy once ``WifiIf_Init`` returns. ``WifiIf_Init`` clears its native ``wifi_config_t`` after ``esp_wifi_set_config``, logs the SSID, and logs the passphrase only when ``log_credentials`` is true.

WifiIf ownership and events
~~~~~~~~~~~~~~~~~~~~~~~~~~~

WifiIf creates or borrows the default event loop, registers a Wi-Fi and an IP event handler and initializes the driver with RAM storage. AP start and stop events update the atomic ready flag. Cleanup acts on retained handles, while the shared ESP-IDF network stack initialization persists across restarts.

.. _sws-wifistack-external:

External network services
~~~~~~~~~~~~~~~~~~~~~~~~~

``WifiMgr_Init`` creates the service mutex before ``WifiIf_Init`` and deletes it again if the driver cannot be initialized. After a successful ``WifiIf_Init`` it restores the external network: ``WifiCred_LoadStation`` reads the record, ``WifiMgr_ValidateCredentials`` checks it and ``WifiIf_SetStation`` selects it. If any of the three fails, no network is selected and initialization still returns ``NEO_OK``. The stack copy of the record is wiped in every case. Because the network is selected before ``WifiMgr_Start``, the first attempt begins as soon as the radio starts.

``WifiMgr_JoinNetwork`` returns ``NEO_E_STATE`` outside the initialized state and the validation result for an unacceptable network, before it touches storage or the driver. Under the mutex it calls ``WifiCred_StoreStation`` and then ``WifiIf_SetStation``. On success it remembers the network name for status reports. On any failure it calls ``WifiCred_EraseStation`` and ``WifiIf_SetStation(NULL_PTR)`` and forgets the name, so that a half-written or refused record is never kept. Joining replaces a network selected earlier. The service returns when the request is accepted, not when the link is up; the caller follows progress with ``WifiMgr_GetStationStatus``.

``WifiMgr_ForgetNetwork`` erases the record, leaves the network and forgets the name. The network is left even when the erase fails; the erase error is returned so that the caller knows a record may remain.

``WifiMgr_GetStationStatus`` clears the output first. Under the mutex it copies the remembered name and, when a network is selected, the snapshot from ``WifiIf_GetStation``. Without a selected network it reports ``WIFIMGR_STATION_NOT_CONFIGURED``. The passphrase exists in RAM only in the caller's structure, in the stack copy during restore and in the driver.

.. _sws-wifistack-station:

Station link in WifiIf
~~~~~~~~~~~~~~~~~~~~~~

``WifiIf_Init`` creates the station network interface next to the SoftAP interface, attaches the default station handlers, gives the station the SoftAP name as its host name, creates the retry timer and disables Wi-Fi power save, because the camera streams continuously. The driver stays in ``WIFI_MODE_AP``.

``WifiIf_SetStation`` with credentials stops the retry timer, leaves any current network, switches the driver to ``WIFI_MODE_APSTA`` if needed and writes the station configuration: all-channel scan, strongest access point first, authentication threshold WPA2-PSK, protected management frames when the network offers them and both WPA3 password element methods. The native configuration is cleared after ``esp_wifi_set_config``. Only the network name is logged. If the radio is already started the first attempt begins at once; otherwise the station start event begins it. With ``NULL_PTR`` the service leaves the network and returns the driver to ``WIFI_MODE_AP``.

.. list-table:: Station state from driver events
   :header-rows: 1

   * - Event
     - Effect
   * - Station started
     - Begin an attempt if a network is selected.
   * - Address obtained
     - State connected. Store the IPv4 address, clear the failure cause and the attempt count. Log the address.
   * - Station disconnected
     - State connecting. Clear the address and record the cause: reason 201, 210, 211 or 212 is "not found"; reason 202, 14, 15 or 204 is "passphrase rejected"; reason 8 (leaving on request) keeps the previous cause; anything else is "other". Schedule the next attempt.
   * - Address lost
     - State connecting. Clear the address.
   * - Client joined or left the SoftAP
     - Count the SoftAP clients.

The first three attempts after a failure follow one second apart. Later attempts follow 30 seconds after the previous one failed, or 2 minutes after it when a client is connected to the SoftAP at that moment, because each attempt scans and takes the radio away from the SoftAP channel for a moment. Attempts continue until the link is up or the network is forgotten. Selecting a network again resets the attempt count. State, failure cause, address, attempt count and client count are C atomics written from the event and timer contexts; ``WifiIf_GetStation`` reads them without a lock.

Error classification
~~~~~~~~~~~~~~~~~~~~

Validation returns ``NEO_E_PARAM`` for unsupported settings or a corrupt credential record. Missing credentials under the required policy return ``NEO_E_NOT_READY``. Driver failures are logged and mapped to memory or I/O status. The first native failure is retained by WifiIf. The manager reports ``NEO_E_TIMEOUT`` if the requested readiness state does not arrive.

The external network services return ``NEO_E_STATE`` outside the initialized state, ``NEO_E_PARAM`` for a null pointer or an unacceptable network, and the storage or driver status otherwise. A network that cannot be reached is not an error of a service: it is reported through the link state and failure cause.

8 API specification
-------------------

WifiMgr interfaces
~~~~~~~~~~~~~~~~~~

.. list-table:: WifiMgr_ConfigType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_ConfigType``
   * - Kind
     - Structure
   * - Representation / range
     - SSID prefix string pointer, ``WifiMgr_ProvisionPolicyType`` provisioning, ``boolean`` log_credentials, ``uint8`` channel, max client count and bandwidth.
   * - Description
     - Active AP parameters. Holds no SSID or passphrase.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_Config
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_Config``
   * - Kind
     - Product configuration object
   * - Description
     - SoftAP settings compiled by the integration repository.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_ValidateConfig
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_ValidateConfig``
   * - Syntax
     - ``Neo_StatusType WifiMgr_ValidateConfig(const WifiMgr_ConfigType *config)``
   * - Execution and reentrancy
     - Synchronous. Stateless for a stable input structure.
   * - Parameters (in)
     - ``config`` candidate settings.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``
   * - Description
     - Checks the SSID prefix, provisioning policy, channel, max client count and bandwidth.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_CredentialsType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_CredentialsType``
   * - Kind
     - Structure
   * - Representation / range
     - ``char ssid[33]`` and ``char password[64]``, NUL-terminated.
   * - Description
     - Runtime SoftAP credentials. Never part of product configuration.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_ProvisionPolicyType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_ProvisionPolicyType``
   * - Kind
     - Enumeration
   * - Representation / range
     - ``WIFIMGR_PROVISION_REQUIRED`` (0), ``WIFIMGR_PROVISION_GENERATE`` (1).
   * - Description
     - Whether missing credentials stop the AP (release) or are generated once (development).
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_ValidateCredentials
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_ValidateCredentials``
   * - Syntax
     - ``Neo_StatusType WifiMgr_ValidateCredentials(const WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous. Stateless for a stable input structure.
   * - Parameters (in)
     - ``credentials`` candidate credentials.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``
   * - Description
     - Checks SSID length and passphrase length and characters.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_ResolveCredentials
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_ResolveCredentials``
   * - Syntax
     - ``Neo_StatusType WifiMgr_ResolveCredentials(const WifiMgr_ConfigType *config, WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous. Called from the serialized lifecycle context; may write NVS.
   * - Parameters (in)
     - ``config`` product settings.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - ``credentials`` resolved credentials, all zero on failure.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``, ``NEO_E_NOT_READY`` or a WifiCred error.
   * - Description
     - Loads, or under the generate policy creates and stores, the device's credentials.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_WipeCredentials
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_WipeCredentials``
   * - Syntax
     - ``void WifiMgr_WipeCredentials(WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous. Reentrant for distinct structures.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - ``credentials`` structure to clear; ``NULL_PTR`` is ignored.
   * - Parameters (out)
     - None.
   * - Return value
     - None.
   * - Description
     - Zeroes the structure through a volatile pointer.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_Init
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_Init``
   * - Syntax
     - ``Neo_StatusType WifiMgr_Init(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, validation result, credential resolution result or WifiIf error.
   * - Description
     - Checks product settings, resolves credentials and initializes WifiIf.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_Start
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_Start``
   * - Syntax
     - ``Neo_StatusType WifiMgr_Start(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_STATE``, ``NEO_E_TIMEOUT`` May propagate a WifiIf error.
   * - Description
     - Starts AP and waits for readiness.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_Stop
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_Stop``
   * - Syntax
     - ``Neo_StatusType WifiMgr_Stop(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_TIMEOUT`` May propagate a WifiIf error.
   * - Description
     - Stops AP and waits until it is no longer ready.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_Deinit
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_Deinit``
   * - Syntax
     - ``Neo_StatusType WifiMgr_Deinit(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK`` or the failed stop/deinitialization result.
   * - Description
     - Stops AP and releases WifiIf resources.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_IsReady
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_IsReady``
   * - Syntax
     - ``boolean WifiMgr_IsReady(void)``
   * - Execution and reentrancy
     - Synchronous. Safe for concurrent readiness reads.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - Current AP readiness flag.
   * - Description
     - Reads WifiIf readiness.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_StationStateType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_StationStateType``
   * - Kind
     - Enumeration
   * - Representation / range
     - ``WIFIMGR_STATION_NOT_CONFIGURED`` (0), ``WIFIMGR_STATION_CONNECTING`` (1), ``WIFIMGR_STATION_CONNECTED`` (2).
   * - Description
     - External network link: no network selected; joining or waiting for the next attempt; joined and holding an IPv4 address.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_StationFailureType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_StationFailureType``
   * - Kind
     - Enumeration
   * - Representation / range
     - ``WIFIMGR_STATION_FAILURE_NONE`` (0), ``WIFIMGR_STATION_FAILURE_NOT_FOUND`` (1), ``WIFIMGR_STATION_FAILURE_AUTH`` (2), ``WIFIMGR_STATION_FAILURE_OTHER`` (3).
   * - Description
     - Cause of the latest failed attempt. Cleared when an address is obtained.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_StationStatusType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``WifiMgr_StationStatusType``
   * - Kind
     - Structure
   * - Representation / range
     - ``WifiMgr_StationStateType state``, ``WifiMgr_StationFailureType failure``, ``char ssid[33]`` NUL-terminated, ``uint8 address[4]`` IPv4 in network order.
   * - Description
     - Status of the external network link. The name is empty when no network is selected; the address is zero unless connected. Has no passphrase field.
   * - Available via
     - ``WifiMgr_ConfigTypes.h``

.. list-table:: WifiMgr_JoinNetwork
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_JoinNetwork``
   * - Syntax
     - ``Neo_StatusType WifiMgr_JoinNetwork(const WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous for the request, asynchronous for the link. Callable from any task between ``WifiMgr_Init`` and ``WifiMgr_Deinit``; serialized with the other external network services. Writes NVS.
   * - Parameters (in)
     - ``credentials`` name and passphrase of the external network. The caller wipes its copy afterwards.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_STATE``, ``NEO_E_PARAM``, or a WifiCred or WifiIf error.
   * - Description
     - Stores the network and starts joining it next to the SoftAP. On failure no record is kept.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_ForgetNetwork
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_ForgetNetwork``
   * - Syntax
     - ``Neo_StatusType WifiMgr_ForgetNetwork(void)``
   * - Execution and reentrancy
     - Synchronous. Callable from any task between ``WifiMgr_Init`` and ``WifiMgr_Deinit``; serialized with the other external network services. Writes NVS.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_STATE``, or a WifiCred or WifiIf error.
   * - Description
     - Erases the stored network and returns to SoftAP-only operation. Succeeds when no network is stored.
   * - Available via
     - ``WifiMgr.h``

.. list-table:: WifiMgr_GetStationStatus
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiMgr_GetStationStatus``
   * - Syntax
     - ``Neo_StatusType WifiMgr_GetStationStatus(WifiMgr_StationStatusType *status)``
   * - Execution and reentrancy
     - Synchronous. Callable from any task between ``WifiMgr_Init`` and ``WifiMgr_Deinit``; serialized with the other external network services.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - ``status`` link status; "not configured" with an empty name on failure.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``, ``NEO_E_STATE``
   * - Description
     - Reports the external network link.
   * - Available via
     - ``WifiMgr.h``

WifiIf interfaces
~~~~~~~~~~~~~~~~~

.. list-table:: WifiIf_Init
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_Init``
   * - Syntax
     - ``Neo_StatusType WifiIf_Init(const WifiMgr_ConfigType *config, const WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - ``config`` validated AP settings; ``credentials`` resolved SSID and passphrase.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_PARAM``, ``NEO_E_STATE`` ``NEO_E_IO``, ``NEO_E_MEMORY`` on backend failure.
   * - Description
     - Attaches the AP netif, registers events and applies native configuration.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_Start
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_Start``
   * - Syntax
     - ``Neo_StatusType WifiIf_Start(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_STATE`` ``NEO_E_IO``, ``NEO_E_MEMORY`` on backend failure.
   * - Description
     - Requests native AP start. The event publishes readiness.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_Stop
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_Stop``
   * - Syntax
     - ``Neo_StatusType WifiIf_Stop(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK`` ``NEO_E_IO``, ``NEO_E_MEMORY`` on backend failure.
   * - Description
     - Requests native AP stop. The event clears readiness.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_Deinit
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_Deinit``
   * - Syntax
     - ``Neo_StatusType WifiIf_Deinit(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK`` ``NEO_E_IO``, ``NEO_E_MEMORY`` on backend failure.
   * - Description
     - Stops AP and cleans up owned native resources.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_IsReady
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_IsReady``
   * - Syntax
     - ``boolean WifiIf_IsReady(void)``
   * - Execution and reentrancy
     - Synchronous atomic read.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - True after the latest AP start event until stopped.
   * - Description
     - Reads the readiness flag.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_SetStation
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_SetStation``
   * - Syntax
     - ``Neo_StatusType WifiIf_SetStation(const WifiMgr_CredentialsType *credentials)``
   * - Execution and reentrancy
     - Synchronous. Not reentrant: WifiMgr serializes the calls. Valid after ``WifiIf_Init``, before or after ``WifiIf_Start``.
   * - Parameters (in)
     - ``credentials`` external network to join, or ``NULL_PTR`` to leave it.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, ``NEO_E_STATE``, ``NEO_E_PARAM`` ``NEO_E_IO``, ``NEO_E_MEMORY`` on backend failure.
   * - Description
     - Selects the external network and switches between AP and APSTA mode.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_GetStation
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_GetStation``
   * - Syntax
     - ``void WifiIf_GetStation(WifiMgr_StationStateType *state, WifiMgr_StationFailureType *failure, uint8 address[4])``
   * - Execution and reentrancy
     - Synchronous atomic reads. Safe from any task.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - ``state``, ``failure`` and ``address``; a null pointer skips that value.
   * - Return value
     - None.
   * - Description
     - Reads the snapshot written by the Wi-Fi event context.
   * - Available via
     - ``WifiIf.h``

.. list-table:: WifiIf_GetLastNativeError
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``WifiIf_GetLastNativeError``
   * - Syntax
     - ``sint32 WifiIf_GetLastNativeError(void)``
   * - Execution and reentrancy
     - Synchronous. The composition owner serializes lifecycle calls.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``sint32`` native error value, or zero.
   * - Description
     - Returns the first recorded native error in the current initialization attempt.
   * - Available via
     - ``WifiIf.h``

WifiCred interfaces
~~~~~~~~~~~~~~~~~~~

``WifiCred.h`` is the platform credential-store contract. The ESP-IDF backend is ``WifiCred_EspIdf.c``; host tests supply fakes. The SoftAP services run from the serialized lifecycle context. The station services run from the lifecycle context during ``WifiMgr_Init`` and under the WifiMgr service mutex afterwards.

.. list-table:: WifiCred services
   :header-rows: 1

   * - Service
     - Return value
     - Description
   * - ``Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials)``
     - ``NEO_OK``, ``NEO_E_NOT_READY`` when no record exists, ``NEO_E_IO``, ``NEO_E_MEMORY``
     - Reads ``neo_wifi/ssid`` and ``neo_wifi/psk``.
   * - ``Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials)``
     - ``NEO_OK``, ``NEO_E_IO``, ``NEO_E_MEMORY``
     - Writes and commits both keys.
   * - ``Neo_StatusType WifiCred_LoadStation(WifiMgr_CredentialsType *credentials)``
     - ``NEO_OK``, ``NEO_E_NOT_READY`` when no record exists, ``NEO_E_IO``, ``NEO_E_MEMORY``
     - Reads ``neo_wifi/sta_ssid`` and ``neo_wifi/sta_psk``.
   * - ``Neo_StatusType WifiCred_StoreStation(const WifiMgr_CredentialsType *credentials)``
     - ``NEO_OK``, ``NEO_E_IO``, ``NEO_E_MEMORY``
     - Writes and commits both station keys. The SoftAP keys are not touched.
   * - ``Neo_StatusType WifiCred_EraseStation(void)``
     - ``NEO_OK`` also when no record exists, ``NEO_E_IO``, ``NEO_E_MEMORY``
     - Erases the passphrase key first, then the name key, and commits.
   * - ``Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[6])``
     - ``NEO_OK``, ``NEO_E_IO``
     - Returns the SoftAP MAC address.
   * - ``Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length)``
     - ``NEO_OK``, ``NEO_E_PARAM``
     - Fills the buffer from the hardware RNG with a true entropy source enabled.

9 Sequence diagrams
-------------------

#. BootCtrl initializes NVS, then WifiMgr. WifiMgr validates settings, resolves credentials through WifiCred, initializes WifiIf and wipes its credential copy.
#. WifiMgr requests start. WifiIf callbacks set readiness after AP_START and the manager returns success on observing it.
#. On shutdown, WifiMgr requests stop, waits for AP_STOP readiness to clear, then deinitializes the owned resources.
#. First setup: the user's phone is on the SoftAP. The application calls ``WifiMgr_JoinNetwork``. WifiMgr stores the record and WifiIf switches to APSTA and starts joining. The application polls ``WifiMgr_GetStationStatus`` until it reports connected and an address. The user moves the phone to the external network and opens that address.
#. Later starts: ``WifiMgr_Init`` selects the stored network, ``WifiMgr_Start`` starts the radio, and the station joins without user action while the SoftAP comes up as before.
#. External network out of range: attempts fail with "not found". After three quick attempts WifiIf tries every 30 seconds, and every 2 minutes while a client uses the SoftAP.

10 Configuration specification
------------------------------

.. list-table:: SoftAP parameters
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Owner
     - ``Conf/WifiStack/WifiMgr_Cfg.c``
   * - Type
     - ``WifiMgr_ConfigType``
   * - Default
     - SSID prefix ``XIAO-Camera``, generate policy with passphrase logging (development), channel 1, client limit 2 and bandwidth 20 MHz.
   * - Units or allowed values
     - Prefix 1–27 printable bytes, policy required or generate, channel 1–11, 1–10 clients, 20 or 40 MHz. SSID and passphrase come from NVS, not from configuration.
   * - Effective
     - Compiled into firmware and read at WifiMgr_Init.

.. list-table:: External network retry policy
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Owner
     - ``Conf/WifiStack/WifiMgr_Cfg.h``
   * - Type
     - C constants ``WIFI_MGR_STATION_FAST_RETRIES``, ``WIFI_MGR_STATION_FAST_RETRY_MS``, ``WIFI_MGR_STATION_RETRY_MS``, ``WIFI_MGR_STATION_BUSY_RETRY_MS``
   * - Default
     - 3 quick attempts, 1000 ms apart, then one attempt every 30000 ms, or every 120000 ms while a client uses the SoftAP. WifiIf uses these values when the product configuration does not define them.
   * - Units or allowed values
     - Count and milliseconds. The integration repository requires at least 100 ms for the quick interval, at least 5000 ms for the normal interval, and a busy interval no shorter than the normal one.
   * - Effective
     - At firmware build time.

.. list-table:: Readiness timeout and network overrides
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Owner
     - ``Conf/WifiStack/WifiMgr_Cfg.h``
   * - Type
     - C constants
   * - Default
     - 5000 ms, channel 1, bandwidth 20 MHz, ``NEOCAM_WIFI_PROVISIONING=1`` and ``NEOCAM_WIFI_LOG_CREDENTIALS=1``.
   * - Units or allowed values
     - Milliseconds and compile-time channel/bandwidth/provisioning overrides matching the validator. Release builds set ``NEOCAM_WIFI_PROVISIONING=0`` and ``NEOCAM_WIFI_LOG_CREDENTIALS=0``; the build rejects provisioning 0 with logging 1.
   * - Effective
     - At firmware build time.
