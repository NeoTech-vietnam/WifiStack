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

#endif
