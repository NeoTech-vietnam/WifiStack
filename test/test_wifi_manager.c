#include <assert.h>
#include <string.h>

#include "WifiCred.h"
#include "WifiIf.h"
#include "WifiMgr.h"

static boolean ready;
static boolean events_enabled = TRUE;
static uint64 now_us;
static uint32 stops;
static Neo_StatusType init_result = NEO_OK;
static Neo_StatusType stop_result = NEO_OK;
static Neo_StatusType deinit_result = NEO_OK;
static Neo_StatusType load_result = NEO_OK;

Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials)
{
    if (load_result != NEO_OK) return load_result;
    strcpy(credentials->ssid, "Factory-SSID");
    strcpy(credentials->password, "factory-passphrase");
    return NEO_OK;
}
Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials)
{
    (void)credentials;
    return NEO_OK;
}
Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH])
{
    memset(device_id, 0, WIFIMGR_DEVICE_ID_LENGTH);
    return NEO_OK;
}
Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length)
{
    memset(buffer, 0, length);
    return NEO_OK;
}

uint64 LocalTime_GetUs(void) { return now_us; }
void EbOs_Delay(uint32 ms) { now_us += (uint64)ms * 1000U; }
Neo_StatusType WifiIf_Init(const WifiMgr_ConfigType *config,
                           const WifiMgr_CredentialsType *credentials)
{
    assert(config == &WifiMgr_Config);
    assert(WifiMgr_ValidateCredentials(credentials) == NEO_OK);
    if (load_result == NEO_OK) {
        assert(strcmp(credentials->ssid, "Factory-SSID") == 0);
        assert(strcmp(credentials->password, "factory-passphrase") == 0);
    }
    assert(config->channel == NEOCAM_WIFI_CHANNEL);
    assert(config->bandwidth_mhz == NEOCAM_WIFI_BANDWIDTH);
    return init_result;
}
Neo_StatusType WifiIf_Start(void)
{
    if (events_enabled) ready = TRUE;
    return NEO_OK;
}
Neo_StatusType WifiIf_Stop(void)
{
    ++stops;
    if (stop_result == NEO_OK && events_enabled) ready = FALSE;
    return stop_result;
}
Neo_StatusType WifiIf_Deinit(void) { return deinit_result; }
boolean WifiIf_IsReady(void) { return ready; }

int main(void)
{
    assert(WifiMgr_Start() == NEO_E_STATE);
    assert(WifiMgr_Stop() == NEO_OK);
    /* Missing credentials follow the product provisioning policy. */
    load_result = NEO_E_NOT_READY;
    assert(WifiMgr_Init() == (WifiMgr_Config.provisioning == WIFIMGR_PROVISION_REQUIRED ?
                              NEO_E_NOT_READY : NEO_OK));
    if (WifiMgr_Config.provisioning == WIFIMGR_PROVISION_GENERATE) assert(WifiMgr_Deinit() == NEO_OK);
    load_result = NEO_OK;
    init_result = NEO_E_MEMORY;
    assert(WifiMgr_Init() == NEO_E_MEMORY);
    assert(WifiMgr_Start() == NEO_E_STATE);
    init_result = NEO_OK;
    assert(WifiMgr_Init() == NEO_OK);
    assert(WifiMgr_Init() == NEO_OK);
    assert(WifiMgr_Start() == NEO_OK);
    assert(WifiMgr_IsReady());
    stop_result = NEO_E_IO;
    assert(WifiMgr_Deinit() == NEO_E_IO);
    assert(WifiMgr_IsReady());
    stop_result = NEO_OK;
    assert(WifiMgr_Stop() == NEO_OK);
    assert(!WifiMgr_IsReady());
    events_enabled = FALSE;
    uint32 previous_stops = stops;
    assert(WifiMgr_Start() == NEO_E_TIMEOUT);
    assert(now_us >= (uint64)WIFI_MGR_STATE_TIMEOUT_MS * 1000U);
    assert(stops == previous_stops + 1U);
    deinit_result = NEO_E_IO;
    assert(WifiMgr_Deinit() == NEO_E_IO);
    deinit_result = NEO_OK;
    assert(WifiMgr_Deinit() == NEO_OK);
    assert(WifiMgr_Deinit() == NEO_OK);
    assert(WifiMgr_Start() == NEO_E_STATE);
    events_enabled = TRUE;
    assert(WifiMgr_Init() == NEO_OK);
    assert(WifiMgr_Start() == NEO_OK);
    assert(WifiMgr_Deinit() == NEO_OK);
    return 0;
}
