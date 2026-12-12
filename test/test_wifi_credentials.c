#include <assert.h>
#include <string.h>

#include "WifiCred.h"
#include "WifiMgr.h"

static WifiMgr_CredentialsType stored;
static boolean has_stored;
static uint32 stores;
static uint32 random_calls;
static Neo_StatusType load_result = NEO_OK;
static Neo_StatusType store_result = NEO_OK;
static Neo_StatusType id_result = NEO_OK;
static uint8 random_seed;

Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials)
{
    if (load_result != NEO_OK) {
        memset(credentials, 'x', sizeof(*credentials)); /* partial reads must be wiped */
        return load_result;
    }
    if (!has_stored) return NEO_E_NOT_READY;
    *credentials = stored;
    return NEO_OK;
}
Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials)
{
    ++stores;
    if (store_result != NEO_OK) return store_result;
    stored = *credentials;
    has_stored = TRUE;
    return NEO_OK;
}
Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH])
{
    static const uint8 mac[WIFIMGR_DEVICE_ID_LENGTH] = {0x24, 0x0A, 0xC4, 0x12, 0x1A, 0x2B};
    memcpy(device_id, mac, sizeof(mac));
    return id_result;
}
Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length)
{
    ++random_calls;
    for (uint32 index = 0U; index < length; ++index) buffer[index] = (uint8)(random_seed + index * 37U);
    return NEO_OK;
}

static boolean all_zero(const WifiMgr_CredentialsType *credentials)
{
    const uint8 *bytes = (const uint8 *)credentials;
    for (uint32 index = 0U; index < sizeof(*credentials); ++index) {
        if (bytes[index] != 0U) return FALSE;
    }
    return TRUE;
}

static void reset(void)
{
    memset(&stored, 0, sizeof(stored));
    has_stored = FALSE;
    stores = 0U;
    random_calls = 0U;
    load_result = store_result = id_result = NEO_OK;
}

int main(void)
{
    WifiMgr_ConfigType config = WifiMgr_Config;
    config.ssid_prefix = "XIAO-Camera";
    WifiMgr_CredentialsType credentials;

    /* Parameter checks. */
    assert(WifiMgr_ResolveCredentials(&config, NULL_PTR) == NEO_E_PARAM);
    assert(WifiMgr_ResolveCredentials(NULL_PTR, &credentials) == NEO_E_PARAM);

    /* Required policy fails closed when nothing was provisioned. */
    reset();
    config.provisioning = WIFIMGR_PROVISION_REQUIRED;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_E_NOT_READY);
    assert(all_zero(&credentials));
    assert(stores == 0U && random_calls == 0U);

    /* Provisioned credentials win under either policy and are never rewritten. */
    strcpy(stored.ssid, "Factory-SSID");
    strcpy(stored.password, "factory-passphrase");
    has_stored = TRUE;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(strcmp(credentials.ssid, "Factory-SSID") == 0);
    assert(strcmp(credentials.password, "factory-passphrase") == 0);
    config.provisioning = WIFIMGR_PROVISION_GENERATE;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(strcmp(credentials.password, "factory-passphrase") == 0);
    assert(stores == 0U && random_calls == 0U);

    /* A corrupt record is reported and not replaced. */
    strcpy(stored.password, "short");
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_E_PARAM);
    assert(all_zero(&credentials));
    assert(stores == 0U);

    /* Storage errors are reported, not treated as "missing". */
    reset();
    load_result = NEO_E_IO;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_E_IO);
    assert(all_zero(&credentials));
    assert(stores == 0U);

    /* First boot under the generate policy creates per-device credentials. */
    reset();
    random_seed = 0U;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(strcmp(credentials.ssid, "XIAO-Camera-1A2B") == 0);
    assert(strlen(credentials.password) == WIFIMGR_GENERATED_PASSWORD_LENGTH);
    for (uint32 index = 0U; index < WIFIMGR_GENERATED_PASSWORD_LENGTH; ++index) {
        char symbol = credentials.password[index];
        if (index % 5U == 4U) {
            assert(symbol == '-');
        } else {
            assert(strchr("23456789ABCDEFGHJKLMNPQRSTUVWXYZ", symbol) != NULL);
        }
    }
    assert(WifiMgr_ValidateCredentials(&credentials) == NEO_OK);
    assert(stores == 1U && random_calls == 1U);
    WifiMgr_CredentialsType first = credentials;

    /* Later boots reuse the stored record. */
    random_seed = 99U;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(memcmp(&first, &credentials, sizeof(first)) == 0);
    assert(stores == 1U && random_calls == 1U);

    /* Different random input gives a different passphrase. */
    reset();
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(strcmp(first.password, credentials.password) != 0);

    /* Longest prefix still produces a 32-byte SSID. */
    reset();
    char prefix[WIFIMGR_SSID_PREFIX_MAX_LENGTH + 1U];
    memset(prefix, 'p', WIFIMGR_SSID_PREFIX_MAX_LENGTH);
    prefix[WIFIMGR_SSID_PREFIX_MAX_LENGTH] = '\0';
    config.ssid_prefix = prefix;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_OK);
    assert(strlen(credentials.ssid) == WIFIMGR_SSID_MAX_LENGTH);
    config.ssid_prefix = "XIAO-Camera";

    /* Store and device-id failures leave nothing behind. */
    reset();
    store_result = NEO_E_IO;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_E_IO);
    assert(all_zero(&credentials));
    reset();
    id_result = NEO_E_IO;
    assert(WifiMgr_ResolveCredentials(&config, &credentials) == NEO_E_IO);
    assert(all_zero(&credentials));
    assert(stores == 0U);

    /* Wipe tolerates NULL. */
    WifiMgr_WipeCredentials(NULL_PTR);
    return 0;
}
