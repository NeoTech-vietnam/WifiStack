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

.. contents:: Contents
   :local:
   :depth: 2
   :class: this-will-duplicate-information-and-it-is-still-useful-here

1 Introduction and functional overview
--------------------------------------

WifiStack provides a local Wi-Fi access point. WifiMgr validates product settings, resolves the device's own SoftAP credentials and waits for readiness transitions. WifiCred stores those credentials in NVS. WifiIf owns the ESP-IDF network interface, driver and event registrations.

The requirements this specification refines are in the software requirements document ``NEOCAM-SRS-WifiStack``.

2 Acronyms and abbreviations
----------------------------

.. list-table:: Terminology
   :header-rows: 1

   * - Term
     - Meaning
   * - AP
     - Access point.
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

* The released implementation runs in SoftAP mode.
* BootCtrl serializes lifecycle operations. The readiness flag can be read concurrently.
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
     - Delays readiness polls.
   * - `LocalTime <https://neotech-vietnam.github.io/LocalTime/specification.html>`__
     - Measures the readiness wait deadline.
   * - ESP-IDF esp_wifi, esp_netif, esp_event and C atomics
     - ESP-IDF networking backend.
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

WifiIf creates or borrows the default event loop, registers an AP event handler and initializes the driver with RAM storage. AP start and stop events update the atomic ready flag. Cleanup acts on retained handles, while the shared ESP-IDF network stack initialization persists across restarts.

Error classification
~~~~~~~~~~~~~~~~~~~~

Validation returns ``NEO_E_PARAM`` for unsupported settings or a corrupt credential record. Missing credentials under the required policy return ``NEO_E_NOT_READY``. Driver failures are logged and mapped to memory or I/O status. The first native failure is retained by WifiIf. The manager reports ``NEO_E_TIMEOUT`` if the requested readiness state does not arrive.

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

``WifiCred.h`` is the platform credential-store contract. The ESP-IDF backend is ``WifiCred_EspIdf.c``; host tests supply fakes. All services run from the serialized lifecycle context.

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
