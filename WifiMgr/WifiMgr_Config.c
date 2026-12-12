#include "WifiMgr.h"

static uint32 bounded_length(const char *text, uint32 limit)
{
    uint32 length = 0U;
    while (length <= limit && text[length] != '\0') ++length;
    return length;
}

static boolean printable(const char *text, uint32 length)
{
    for (uint32 index = 0U; index < length; ++index) {
        if ((uint8)text[index] < 0x20U || (uint8)text[index] > 0x7EU) return FALSE;
    }
    return TRUE;
}

Neo_StatusType WifiMgr_ValidateConfig(const WifiMgr_ConfigType *config)
{
    if (config == NULL_PTR || config->ssid_prefix == NULL_PTR) return NEO_E_PARAM;
    uint32 prefix_length = bounded_length(config->ssid_prefix, WIFIMGR_SSID_PREFIX_MAX_LENGTH);
    if (prefix_length == 0U || prefix_length > WIFIMGR_SSID_PREFIX_MAX_LENGTH ||
        !printable(config->ssid_prefix, prefix_length) ||
        (config->provisioning != WIFIMGR_PROVISION_REQUIRED &&
         config->provisioning != WIFIMGR_PROVISION_GENERATE) ||
        config->channel == 0U || config->channel > 11U ||
        (config->bandwidth_mhz != 20U && config->bandwidth_mhz != 40U) ||
        config->max_clients == 0U || config->max_clients > 10U) {
        return NEO_E_PARAM;
    }
    return NEO_OK;
}

Neo_StatusType WifiMgr_ValidateCredentials(const WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    uint32 ssid_length = bounded_length(credentials->ssid, WIFIMGR_SSID_MAX_LENGTH);
    uint32 password_length = bounded_length(credentials->password, WIFIMGR_PASSWORD_MAX_LENGTH);
    /* An open AP is no longer accepted: every device needs a WPA2 passphrase. */
    if (ssid_length == 0U || ssid_length > WIFIMGR_SSID_MAX_LENGTH ||
        password_length < WIFIMGR_PASSWORD_MIN_LENGTH ||
        password_length > WIFIMGR_PASSWORD_MAX_LENGTH ||
        !printable(credentials->password, password_length)) {
        return NEO_E_PARAM;
    }
    return NEO_OK;
}
