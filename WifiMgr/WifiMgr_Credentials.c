#include "WifiMgr.h"
#include "WifiCred.h"

/* 32 symbols without 0/O and 1/I, so one random byte masked to 5 bits is unbiased. */
_Static_assert(sizeof("23456789ABCDEFGHJKLMNPQRSTUVWXYZ") == 33U, "alphabet must hold 32 symbols");
static const char password_alphabet[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
static const char hex_digits[] = "0123456789ABCDEF";

void WifiMgr_WipeCredentials(WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return;
    volatile uint8 *bytes = (volatile uint8 *)credentials;
    for (uint32 index = 0U; index < (uint32)sizeof(*credentials); ++index) bytes[index] = 0U;
}

static Neo_StatusType generate(const WifiMgr_ConfigType *config, WifiMgr_CredentialsType *credentials)
{
    uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH];
    Neo_StatusType result = WifiCred_GetDeviceId(device_id);
    if (result != NEO_OK) return result;

    uint32 length = 0U;
    while (config->ssid_prefix[length] != '\0') {
        credentials->ssid[length] = config->ssid_prefix[length];
        ++length;
    }
    credentials->ssid[length++] = '-';
    for (uint32 index = 4U; index < WIFIMGR_DEVICE_ID_LENGTH; ++index) {
        credentials->ssid[length++] = hex_digits[device_id[index] >> 4U];
        credentials->ssid[length++] = hex_digits[device_id[index] & 0x0FU];
    }
    credentials->ssid[length] = '\0';

    uint8 random[16];
    result = WifiCred_Random(random, (uint32)sizeof(random));
    if (result != NEO_OK) return result;
    length = 0U;
    for (uint32 index = 0U; index < (uint32)sizeof(random); ++index) {
        if (index != 0U && index % 4U == 0U) credentials->password[length++] = '-';
        credentials->password[length++] = password_alphabet[random[index] & 0x1FU];
        random[index] = 0U;
    }
    credentials->password[length] = '\0';
    return WifiCred_Store(credentials);
}

Neo_StatusType WifiMgr_ResolveCredentials(const WifiMgr_ConfigType *config,
                                          WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    WifiMgr_WipeCredentials(credentials);
    Neo_StatusType result = WifiMgr_ValidateConfig(config);
    if (result != NEO_OK) return result;

    result = WifiCred_Load(credentials);
    if (result == NEO_OK) {
        /* A corrupt record is reported, never silently replaced by a new passphrase. */
        result = WifiMgr_ValidateCredentials(credentials);
    } else if (result == NEO_E_NOT_READY && config->provisioning == WIFIMGR_PROVISION_GENERATE) {
        result = generate(config, credentials);
        if (result == NEO_OK) result = WifiMgr_ValidateCredentials(credentials);
    }
    if (result != NEO_OK) WifiMgr_WipeCredentials(credentials);
    return result;
}
