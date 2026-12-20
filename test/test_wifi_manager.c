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
/* Home network fakes: one stored record and the selection handed to the driver. */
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

static void set_credentials(WifiMgr_CredentialsType *credentials, const char *ssid,
                            const char *password)
{
    memset(credentials, 0, sizeof(*credentials));
    strcpy(credentials->ssid, ssid);
    strcpy(credentials->password, password);
}

static void test_home_network(void)
{
    WifiMgr_CredentialsType home;
    WifiMgr_StationStatusType status;
    set_credentials(&home, "Home Network", "home-passphrase");

    /* Services are refused outside Init..Deinit and report an empty status. */
    memset(&status, 0xFF, sizeof(status));
    assert(WifiMgr_JoinNetwork(&home) == NEO_E_STATE);
    assert(WifiMgr_ForgetNetwork() == NEO_E_STATE);
    assert(WifiMgr_GetStationStatus(NULL_PTR) == NEO_E_PARAM);
    assert(WifiMgr_GetStationStatus(&status) == NEO_E_STATE);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(station_sets == 0U && !station_stored);

    /* The lock is created before the driver and released when the driver refuses. */
    mutex_create_result = NEO_E_MEMORY;
    assert(WifiMgr_Init() == NEO_E_MEMORY);
    mutex_create_result = NEO_OK;
    init_result = NEO_E_IO;
    assert(WifiMgr_Init() == NEO_E_IO);
    assert(mutexes == 0U);
    init_result = NEO_OK;

    /* Without a record the camera starts with its SoftAP only. */
    assert(WifiMgr_Init() == NEO_OK);
    assert(mutexes == 1U && station_sets == 0U);
    driver_state = WIFIMGR_STATION_CONNECTED;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(status.address[0] == 0U && status.failure == WIFIMGR_STATION_FAILURE_NONE);

    /* Invalid requests change nothing. */
    WifiMgr_CredentialsType invalid;
    set_credentials(&invalid, "Home Network", "short");
    assert(WifiMgr_JoinNetwork(&invalid) == NEO_E_PARAM);
    set_credentials(&invalid, "", "home-passphrase");
    assert(WifiMgr_JoinNetwork(&invalid) == NEO_E_PARAM);
    assert(WifiMgr_JoinNetwork(NULL_PTR) == NEO_E_PARAM);
    assert(station_sets == 0U && !station_stored && station_erases == 0U);

    /* Joining stores the record, selects it in the driver and reports it. */
    assert(WifiMgr_JoinNetwork(&home) == NEO_OK);
    assert(station_stored && strcmp(stored_station.password, "home-passphrase") == 0);
    assert(driver_selected && strcmp(driver_station, "Home Network") == 0);
    driver_state = WIFIMGR_STATION_CONNECTING;
    driver_failure = WIFIMGR_STATION_FAILURE_AUTH;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_CONNECTING);
    assert(status.failure == WIFIMGR_STATION_FAILURE_AUTH);
    assert(strcmp(status.ssid, "Home Network") == 0);
    driver_state = WIFIMGR_STATION_CONNECTED;
    driver_failure = WIFIMGR_STATION_FAILURE_NONE;
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_CONNECTED);
    assert(memcmp(status.address, driver_address, 4U) == 0);
    /* The status type has no room for the passphrase. */
    assert(sizeof(status.ssid) == WIFIMGR_SSID_MAX_LENGTH + 1U);

    /* A restart restores the stored network before the radio starts. */
    assert(WifiMgr_Deinit() == NEO_OK);
    assert(mutexes == 0U);
    driver_selected = FALSE;
    driver_station[0] = '\0';
    assert(WifiMgr_Init() == NEO_OK);
    assert(driver_selected && strcmp(driver_station, "Home Network") == 0);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(strcmp(status.ssid, "Home Network") == 0);

    /* A second join replaces the first network. */
    set_credentials(&home, "Other Network", "other-passphrase");
    assert(WifiMgr_JoinNetwork(&home) == NEO_OK);
    assert(strcmp(stored_station.ssid, "Other Network") == 0);
    assert(strcmp(driver_station, "Other Network") == 0);

    /* A failed store or a driver refusal leaves no network configured at all. */
    uint32 erases = station_erases;
    station_store_result = NEO_E_IO;
    assert(WifiMgr_JoinNetwork(&home) == NEO_E_IO);
    station_store_result = NEO_OK;
    assert(station_erases == erases + 1U && !station_stored && !driver_selected);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    station_set_result = NEO_E_IO;
    assert(WifiMgr_JoinNetwork(&home) == NEO_E_IO);
    station_set_result = NEO_OK;
    assert(station_erases == erases + 2U && !station_stored && !driver_selected);

    /* Forgetting erases the record and leaves the network. */
    assert(WifiMgr_JoinNetwork(&home) == NEO_OK);
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    assert(!station_stored && !driver_selected);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED && status.ssid[0] == '\0');
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    /* A failed erase is reported, and the camera still leaves the network. */
    assert(WifiMgr_JoinNetwork(&home) == NEO_OK);
    station_erase_result = NEO_E_IO;
    assert(WifiMgr_ForgetNetwork() == NEO_E_IO);
    station_erase_result = NEO_OK;
    assert(!driver_selected);
    assert(WifiMgr_ForgetNetwork() == NEO_OK);
    assert(WifiMgr_Deinit() == NEO_OK);

    /* A record the store cannot read, a corrupt record or a driver refusal never stops
     * the SoftAP from coming up. */
    uint32 sets = station_sets;
    station_load_result = NEO_E_IO;
    assert(WifiMgr_Init() == NEO_OK);
    assert(station_sets == sets);
    assert(WifiMgr_Deinit() == NEO_OK);
    station_load_result = NEO_OK;
    set_credentials(&stored_station, "Home Network", "short");
    station_stored = TRUE;
    assert(WifiMgr_Init() == NEO_OK);
    assert(station_sets == sets);
    assert(WifiMgr_GetStationStatus(&status) == NEO_OK);
    assert(status.state == WIFIMGR_STATION_NOT_CONFIGURED);
    assert(WifiMgr_Deinit() == NEO_OK);
    set_credentials(&stored_station, "Home Network", "home-passphrase");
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
    test_home_network();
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
