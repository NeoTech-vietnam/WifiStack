#include <assert.h>
#include <string.h>

#include "EbOs.h"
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
/* Stand-ins for TC_WifiStack_NET_001 to TC_WifiStack_NET_011: one stored external network
 * record, the selection handed to the driver, the link snapshot the driver reports, and
 * the results each stand-in returns. */
static WifiMgr_CredentialsType stored_station;
static boolean station_stored;
static Neo_StatusType station_load_result = NEO_OK;
static Neo_StatusType station_store_result = NEO_OK;
static Neo_StatusType station_erase_result = NEO_OK;
static Neo_StatusType station_set_result = NEO_OK;
static char driver_station[WIFIMGR_SSID_MAX_LENGTH + 1U];
static boolean driver_selected;
static uint32 station_sets;
static uint32 station_erases;
static WifiMgr_StationStateType driver_state;
static WifiMgr_StationFailureType driver_failure;
static const uint8 driver_address[4] = {192U, 168U, 1U, 57U};
static struct EbOs_Mutex { uint32 depth; } fake_mutex;
static uint32 mutexes;
static Neo_StatusType mutex_create_result = NEO_OK;

/* Mutex stand-in. It asserts what SRS_WifiStack_00018 requires of the lock: one lock, held
 * exactly once at a time, and never deleted while held. */
Neo_StatusType EbOs_MutexCreate(EbOs_MutexType *out)
{
    if (mutex_create_result != NEO_OK) return mutex_create_result;
    assert(mutexes == 0U);
    ++mutexes;
    *out = &fake_mutex;
    return NEO_OK;
}
Neo_StatusType EbOs_MutexLock(EbOs_MutexType mutex, uint32 timeout_ms)
{
    assert(mutex == &fake_mutex && mutexes == 1U && timeout_ms == EBOS_WAIT_FOREVER);
    assert(fake_mutex.depth == 0U);
    ++fake_mutex.depth;
    return NEO_OK;
}
void EbOs_MutexUnlock(EbOs_MutexType mutex)
{
    assert(mutex == &fake_mutex && fake_mutex.depth == 1U);
    --fake_mutex.depth;
}
void EbOs_MutexDelete(EbOs_MutexType mutex)
{
    assert(mutex == &fake_mutex && mutexes == 1U && fake_mutex.depth == 0U);
    --mutexes;
}

/* Credential store stand-in for the external network record (NEOCAM-SWS-WifiStack-008).
 * Writing and erasing assert that the caller holds the lock. */
Neo_StatusType WifiCred_LoadStation(WifiMgr_CredentialsType *credentials)
{
    if (station_load_result != NEO_OK) return station_load_result;
    if (!station_stored) return NEO_E_NOT_READY;
    *credentials = stored_station;
    return NEO_OK;
}
Neo_StatusType WifiCred_StoreStation(const WifiMgr_CredentialsType *credentials)
{
    assert(fake_mutex.depth == 1U);
    if (station_store_result != NEO_OK) return station_store_result;
    stored_station = *credentials;
    station_stored = TRUE;
    return NEO_OK;
}
Neo_StatusType WifiCred_EraseStation(void)
{
    assert(fake_mutex.depth == 1U);
    ++station_erases;
    if (station_erase_result != NEO_OK) return station_erase_result;
    station_stored = FALSE;
    return NEO_OK;
}
/* Driver adapter stand-in (NEOCAM-SWS-WifiStack-009, -010): records the selected network
 * and reports the link snapshot the test sets. */
Neo_StatusType WifiIf_SetStation(const WifiMgr_CredentialsType *credentials)
{
    ++station_sets;
    if (credentials == NULL_PTR) {
        driver_selected = FALSE;
        driver_station[0] = '\0';
        return NEO_OK;
    }
    if (station_set_result != NEO_OK) return station_set_result;
    assert(WifiMgr_ValidateCredentials(credentials) == NEO_OK);
    strcpy(driver_station, credentials->ssid);
    driver_selected = TRUE;
    return NEO_OK;
}
void WifiIf_GetStation(WifiMgr_StationStateType *state, WifiMgr_StationFailureType *failure,
                       uint8 address[4])
{
    assert(fake_mutex.depth == 1U);
    *state = driver_state;
    *failure = driver_failure;
    memcpy(address, driver_address, 4U);
}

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

/* Builds a network name and passphrase pair for a test case. */
static void set_credentials(WifiMgr_CredentialsType *credentials, const char *ssid,
                            const char *password)
{
    memset(credentials, 0, sizeof(*credentials));
    strcpy(credentials->ssid, ssid);
    strcpy(credentials->password, password);
}

/** @brief   Test cases TC_WifiStack_NET_001 to TC_WifiStack_NET_011.
 *  @details Verifies the external network services of WifiMgr (NEOCAM-SWS-WifiStack-007,
 *           -008, -010) against SRS_WifiStack_00010 to SRS_WifiStack_00014 and
 *           SRS_WifiStack_00016 to SRS_WifiStack_00018, with the credential store, the
 *           driver adapter and the mutex replaced by the stand-ins above. Each case names
 *           the requirement it verifies. The driver adapter itself (NEOCAM-SWS-WifiStack-009,
 *           -011, -012; SRS_WifiStack_00015) is not covered on the host: it needs the board.
 */
static void test_external_network(void)
{
    WifiMgr_CredentialsType network;
    WifiMgr_StationStatusType status;
    set_credentials(&network, "Test Network", "test-passphrase");

    /* TC_WifiStack_NET_001: services are refused outside Init..Deinit and report an empty status.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00018] */
    memset(&status, 0xFF, sizeof(status));
    assert(WifiMgr_JoinNetwork(&network) == NEO_E_STATE);
    assert(WifiMgr_ForgetNetwork() == NEO_E_STATE);
    assert(WifiMgr_GetStationStatus(NULL_PTR) == NEO_E_PARAM);
    assert(WifiMgr_GetStationStatus(&status) == NEO_E_STATE);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(station_sets == 0U && !station_stored);

    /* TC_WifiStack_NET_002: the lock is created before the driver starts and released again when the
     * lock or the driver cannot be created.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00018] */
    mutex_create_result = NEO_E_MEMORY;
    assert(WifiMgr_Init() == NEO_E_MEMORY);
    mutex_create_result = NEO_OK;
    init_result = NEO_E_IO;
    assert(WifiMgr_Init() == NEO_E_IO);
    assert(mutexes == 0U);
    init_result = NEO_OK;

    /* TC_WifiStack_NET_003: without a stored record the camera starts with its SoftAP only.
     * TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00013] */
    assert(WifiMgr_Init() == NEO_OK);
    assert(mutexes == 1U && station_sets == 0U);
    driver_state = WIFIMGR_STATION_CONNECTED;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(status.address[0] == 0U && status.failure == WIFIMGR_STATION_FAILURE_NONE);

    /* TC_WifiStack_NET_004: a short passphrase, an empty name or a null request is refused and
     * changes neither the record nor the driver.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00011] */
    WifiMgr_CredentialsType invalid;
    set_credentials(&invalid, "Test Network", "short");
    assert(WifiMgr_JoinNetwork(&invalid) == NEO_E_PARAM);
    set_credentials(&invalid, "", "test-passphrase");
    assert(WifiMgr_JoinNetwork(&invalid) == NEO_E_PARAM);
    assert(WifiMgr_JoinNetwork(NULL_PTR) == NEO_E_PARAM);
    assert(station_sets == 0U && !station_stored && station_erases == 0U);

    /* TC_WifiStack_NET_005: joining stores the record, selects it in the driver and reports the
     * state, failure cause, name and address, and never the passphrase.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[NEOCAM-SWS-WifiStack-010],
     * TRACE[SRS_WifiStack_00010], TRACE[SRS_WifiStack_00012], TRACE[SRS_WifiStack_00014] */
    assert(WifiMgr_JoinNetwork(&network) == NEO_OK);
    assert(station_stored && strcmp(stored_station.password, "test-passphrase") == 0);
    assert(driver_selected && strcmp(driver_station, "Test Network") == 0);
    driver_state = WIFIMGR_STATION_CONNECTING;
    driver_failure = WIFIMGR_STATION_FAILURE_AUTH;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_CONNECTING);
    assert(status.failure == WIFIMGR_STATION_FAILURE_AUTH);
    assert(strcmp(status.ssid, "Test Network") == 0);
    driver_state = WIFIMGR_STATION_CONNECTED;
    driver_failure = WIFIMGR_STATION_FAILURE_NONE;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_CONNECTED);
    assert(memcmp(status.address, driver_address, 4U) == 0);
    /* The status type has no room for the passphrase. */
    assert(sizeof(status.ssid) == WIFIMGR_SSID_MAX_LENGTH + 1U);

    /* TC_WifiStack_NET_006: a restart selects the stored network again before the radio starts.
     * TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012] */
    assert(WifiMgr_Deinit() == NEO_OK);
    assert(mutexes == 0U);
    driver_selected = FALSE;
    driver_station[0] = '\0';
    assert(WifiMgr_Init() == NEO_OK);
    assert(driver_selected && strcmp(driver_station, "Test Network") == 0);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(strcmp(status.ssid, "Test Network") == 0);

    /* TC_WifiStack_NET_007: a second join replaces the first network in the record and the driver.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00010] */
    set_credentials(&network, "Other Network", "other-passphrase");
    assert(WifiMgr_JoinNetwork(&network) == NEO_OK);
    assert(strcmp(stored_station.ssid, "Other Network") == 0);
    assert(strcmp(driver_station, "Other Network") == 0);

    /* TC_WifiStack_NET_008: a failed store or a driver refusal leaves no record and no selection.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00017] */
    uint32 erases = station_erases;
    station_store_result = NEO_E_IO;
    assert(WifiMgr_JoinNetwork(&network) == NEO_E_IO);
    station_store_result = NEO_OK;
    assert(station_erases == erases + 1U && !station_stored && !driver_selected);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    station_set_result = NEO_E_IO;
    assert(WifiMgr_JoinNetwork(&network) == NEO_E_IO);
    station_set_result = NEO_OK;
    assert(station_erases == erases + 2U && !station_stored && !driver_selected);

    /* TC_WifiStack_NET_009: forgetting erases the record and leaves the network; forgetting again
     * succeeds.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00016] */
    assert(WifiMgr_JoinNetwork(&network) == NEO_OK);
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    assert(!station_stored && !driver_selected);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    /* TC_WifiStack_NET_010: a failed erase is reported, and the camera still leaves the network.
     * TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00016] */
    assert(WifiMgr_JoinNetwork(&network) == NEO_OK);
    station_erase_result = NEO_E_IO;
    assert(WifiMgr_ForgetNetwork() == NEO_E_IO);
    station_erase_result = NEO_OK;
    assert(!driver_selected);
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    assert(WifiMgr_Deinit() == NEO_OK);

    /* TC_WifiStack_NET_011: a record the store cannot read, a corrupt record or a driver
     * refusal never stops the SoftAP from coming up.
     * TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00013] */
    uint32 sets = station_sets;
    station_load_result = NEO_E_IO;
    assert(WifiMgr_Init() == NEO_OK);
    assert(station_sets == sets);
    assert(WifiMgr_Deinit() == NEO_OK);
    station_load_result = NEO_OK;
    set_credentials(&stored_station, "Test Network", "short");
    station_stored = TRUE;
    assert(WifiMgr_Init() == NEO_OK);
    assert(station_sets == sets);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED);
    assert(WifiMgr_Deinit() == NEO_OK);
    set_credentials(&stored_station, "Test Network", "test-passphrase");
    station_set_result = NEO_E_IO;
    assert(WifiMgr_Init() == NEO_OK);
    station_set_result = NEO_OK;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(WifiMgr_Deinit() == NEO_OK);
    station_stored = FALSE;
    assert(mutexes == 0U && fake_mutex.depth == 0U);
}

int main(void)
{
    test_external_network();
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
