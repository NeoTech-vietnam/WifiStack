#ifndef WIFIMGR_CONFIG_TYPES_H
#define WIFIMGR_CONFIG_TYPES_H
#include "Neo_Types.h"

#define WIFIMGR_SSID_MAX_LENGTH 32U
#define WIFIMGR_SSID_PREFIX_MAX_LENGTH 27U /* Prefix + "-" + 4 hex digits fits 32 bytes. */
#define WIFIMGR_PASSWORD_MIN_LENGTH 8U
#define WIFIMGR_PASSWORD_MAX_LENGTH 63U
#define WIFIMGR_GENERATED_PASSWORD_LENGTH 19U /* XXXX-XXXX-XXXX-XXXX, 80 random bits. */
#define WIFIMGR_DEVICE_ID_LENGTH 6U

typedef enum {
    /* Fail closed: the AP starts only with credentials provisioned at the factory. */
    WIFIMGR_PROVISION_REQUIRED = 0,
    /* Create, persist and reuse per-device credentials on first boot. */
    WIFIMGR_PROVISION_GENERATE
} WifiMgr_ProvisionPolicyType;

/* Runtime credentials. Never stored in product configuration. */
typedef struct {
    char ssid[WIFIMGR_SSID_MAX_LENGTH + 1U];
    char password[WIFIMGR_PASSWORD_MAX_LENGTH + 1U];
} WifiMgr_CredentialsType;

typedef struct {
    const char *ssid_prefix;                 /* Used only for generated credentials. */
    WifiMgr_ProvisionPolicyType provisioning;
    boolean log_credentials;                 /* Development only: logs the passphrase. */
    uint8 channel;
    uint8 max_clients;
    uint8 bandwidth_mhz;
} WifiMgr_ConfigType;

extern const WifiMgr_ConfigType WifiMgr_Config;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014], TRACE[SRS_WifiStack_00010]
 *  @details State of the station link to the external network. The SoftAP stays
 *           available in every state.
 */
typedef enum {
    WIFIMGR_STATION_NOT_CONFIGURED = 0, /* No external network stored: SoftAP only. */
    WIFIMGR_STATION_CONNECTING,         /* Joining, or waiting for the next attempt. */
    WIFIMGR_STATION_CONNECTED           /* Joined and holding an IPv4 address. */
} WifiMgr_StationStateType;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Cause of the latest failed attempt; cleared when an address is obtained.
 */
typedef enum {
    WIFIMGR_STATION_FAILURE_NONE = 0,
    WIFIMGR_STATION_FAILURE_NOT_FOUND,  /* No such network in range. */
    WIFIMGR_STATION_FAILURE_AUTH,       /* Passphrase rejected. */
    WIFIMGR_STATION_FAILURE_OTHER
} WifiMgr_StationFailureType;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014], TRACE[SRS_WifiStack_00017]
 *  @details Report of the external network link. It has no passphrase member, so no
 *           caller can read the passphrase back.
 */
typedef struct {
    WifiMgr_StationStateType state;
    WifiMgr_StationFailureType failure;
    char ssid[WIFIMGR_SSID_MAX_LENGTH + 1U]; /* Empty when not configured. */
    uint8 address[4];                        /* Station IPv4 address; zero unless connected. */
} WifiMgr_StationStatusType;

#endif
