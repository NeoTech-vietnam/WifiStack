#include <assert.h>
#include <string.h>

#include "WifiMgr.h"

static void check_config(void)
{
    WifiMgr_ConfigType config = WifiMgr_Config;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    assert(config.channel == NEOCAM_WIFI_CHANNEL);
    assert(config.bandwidth_mhz == NEOCAM_WIFI_BANDWIDTH);
    config.bandwidth_mhz = 40U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    config.bandwidth_mhz = 20U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    config.bandwidth_mhz = 0U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.bandwidth_mhz = 80U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.bandwidth_mhz = WifiMgr_Config.bandwidth_mhz;
    assert(WifiMgr_ValidateConfig(NULL_PTR) == NEO_E_PARAM);
    config.ssid_prefix = NULL_PTR;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.ssid_prefix = "";
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    char prefix[29];
    memset(prefix, 's', sizeof(prefix));
    prefix[27] = '\0';
    config.ssid_prefix = prefix;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    prefix[27] = 's';
    prefix[28] = '\0';
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.ssid_prefix = "cam\n";
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.ssid_prefix = "camera";
    config.provisioning = (WifiMgr_ProvisionPolicyType)2;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.provisioning = WIFIMGR_PROVISION_REQUIRED;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    config.log_credentials = FALSE;
    assert(WifiMgr_ValidateConfig(&config) == NEO_OK);
    config.channel = 0U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.channel = 12U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.channel = 1U;
    config.max_clients = 0U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
    config.max_clients = 11U;
    assert(WifiMgr_ValidateConfig(&config) == NEO_E_PARAM);
}

static void check_credentials(void)
{
    WifiMgr_CredentialsType credentials;
    memset(&credentials, 0, sizeof(credentials));
    assert(WifiMgr_ValidateCredentials(NULL_PTR) == NEO_E_PARAM);
    strcpy(credentials.password, "12345678");
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_E_PARAM); /* empty SSID */
    memset(credentials.ssid, 's', WIFIMGR_SSID_MAX_LENGTH);
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_OK);
    strcpy(credentials.ssid, "camera");
    credentials.password[0] = '\0';
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_E_PARAM); /* open AP refused */
    strcpy(credentials.password, "1234567");
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_E_PARAM);
    memset(credentials.password, 'p', WIFIMGR_PASSWORD_MAX_LENGTH);
    credentials.password[WIFIMGR_PASSWORD_MAX_LENGTH] = '\0';
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_OK);
    credentials.password[WIFIMGR_PASSWORD_MAX_LENGTH] = 'p'; /* unterminated: 64+ bytes */
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_E_PARAM);
    strcpy(credentials.password, "1234\t678");
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_E_PARAM);
}

int main(void)
{
    check_config();
    check_credentials();
    return 0;
}
