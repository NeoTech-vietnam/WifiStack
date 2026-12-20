#include "WifiMgr.h"

#include "EbOs.h"
#include "LocalTime.h"
#include "WifiCred.h"
#include "WifiIf.h"

static boolean initialized;
/* Serializes the home network services; the SSID is the only part of the record kept in RAM. */
static EbOs_MutexType station_lock;
static char station_ssid[WIFIMGR_SSID_MAX_LENGTH + 1U];

static void remember_station(const char *ssid)
{
    uint32 index = 0U;
    if (ssid != NULL_PTR) {
        for (; index < WIFIMGR_SSID_MAX_LENGTH && ssid[index] != '\0'; ++index) {
            station_ssid[index] = ssid[index];
        }
    }
    for (; index <= WIFIMGR_SSID_MAX_LENGTH; ++index) station_ssid[index] = '\0';
}

/* A missing, unreadable or rejected home network record leaves the SoftAP as the only
 * network; it never prevents the camera from starting. */
static void restore_station(void)
{
    WifiMgr_CredentialsType station;
    WifiMgr_WipeCredentials(&station);
    if (WifiCred_LoadStation(&station) == NEO_OK &&
        WifiMgr_ValidateCredentials(&station) == NEO_OK &&
        WifiIf_SetStation(&station) == NEO_OK) {
        remember_station(station.ssid);
    }
    WifiMgr_WipeCredentials(&station);
}

static Neo_StatusType wait_for_state(boolean ready)
{
    uint64 deadline = LocalTime_GetUs() + (uint64)WIFI_MGR_STATE_TIMEOUT_MS * 1000U;
    while (WifiIf_IsReady() != ready) {
        if (LocalTime_GetUs() >= deadline) return NEO_E_TIMEOUT;
        EbOs_Delay(10U);
    }
    return NEO_OK;
}

Neo_StatusType WifiMgr_Init(void)
{
    if (initialized) return NEO_OK;
    Neo_StatusType result = WifiMgr_ValidateConfig(&WifiMgr_Config);
    if (result != NEO_OK) return result;
    WifiMgr_CredentialsType credentials;
    result = WifiMgr_ResolveCredentials(&WifiMgr_Config, &credentials);
    if (result == NEO_OK) result = EbOs_MutexCreate(&station_lock);
    if (result == NEO_OK) {
        result = WifiIf_Init(&WifiMgr_Config, &credentials);
        if (result != NEO_OK) {
            EbOs_MutexDelete(station_lock);
            station_lock = NULL_PTR;
        }
    }
    /* The driver keeps its own copy; do not leave the passphrase on the stack. */
    WifiMgr_WipeCredentials(&credentials);
    if (result != NEO_OK) return result;
    remember_station(NULL_PTR);
    restore_station();
    initialized = TRUE;
    return NEO_OK;
}

Neo_StatusType WifiMgr_Start(void)
{
    if (!initialized) return NEO_E_STATE;
    Neo_StatusType result = WifiIf_Start();
    if (result != NEO_OK) return result;
    result = wait_for_state(TRUE);
    if (result != NEO_OK) (void)WifiIf_Stop();
    return result;
}

Neo_StatusType WifiMgr_Stop(void)
{
    Neo_StatusType result = WifiIf_Stop();
    if (result != NEO_OK) return result;
    return wait_for_state(FALSE);
}

Neo_StatusType WifiMgr_Deinit(void)
{
    Neo_StatusType result = WifiMgr_Stop();
    if (result != NEO_OK) return result;
    result = WifiIf_Deinit();
    if (result != NEO_OK) return result;
    if (initialized) {
        initialized = FALSE;
        EbOs_MutexDelete(station_lock);
        station_lock = NULL_PTR;
        remember_station(NULL_PTR);
    }
    return NEO_OK;
}

boolean WifiMgr_IsReady(void)
{
    return WifiIf_IsReady();
}

Neo_StatusType WifiMgr_JoinNetwork(const WifiMgr_CredentialsType *credentials)
{
    if (!initialized) return NEO_E_STATE;
    Neo_StatusType result = WifiMgr_ValidateCredentials(credentials);
    if (result != NEO_OK) return result;
    result = EbOs_MutexLock(station_lock, EBOS_WAIT_FOREVER);
    if (result != NEO_OK) return result;
    /* Persist first: a network that is in use is also the one restored after a restart. */
    result = WifiCred_StoreStation(credentials);
    if (result == NEO_OK) result = WifiIf_SetStation(credentials);
    if (result == NEO_OK) {
        remember_station(credentials->ssid);
    } else {
        /* All or nothing: never keep a record that is half written or that the driver
         * refused. The camera stays reachable on its SoftAP. */
        (void)WifiCred_EraseStation();
        (void)WifiIf_SetStation(NULL_PTR);
        remember_station(NULL_PTR);
    }
    EbOs_MutexUnlock(station_lock);
    return result;
}

Neo_StatusType WifiMgr_ForgetNetwork(void)
{
    if (!initialized) return NEO_E_STATE;
    Neo_StatusType result = EbOs_MutexLock(station_lock, EBOS_WAIT_FOREVER);
    if (result != NEO_OK) return result;
    result = WifiCred_EraseStation();
    /* Leave the network even when the erase failed; the caller learns about the record. */
    Neo_StatusType left = WifiIf_SetStation(NULL_PTR);
    if (result == NEO_OK) result = left;
    remember_station(NULL_PTR);
    EbOs_MutexUnlock(station_lock);
    return result;
}

Neo_StatusType WifiMgr_GetStationStatus(WifiMgr_StationStatusType *status)
{
    if (status == NULL_PTR) return NEO_E_PARAM;
    status->state = WIFIMGR_STATION_NOT_CONFIGURED;
    status->failure = WIFIMGR_STATION_FAILURE_NONE;
    for (uint32 index = 0U; index <= WIFIMGR_SSID_MAX_LENGTH; ++index) status->ssid[index] = '\0';
    for (uint32 index = 0U; index < 4U; ++index) status->address[index] = 0U;
    if (!initialized) return NEO_E_STATE;
    Neo_StatusType result = EbOs_MutexLock(station_lock, EBOS_WAIT_FOREVER);
    if (result != NEO_OK) return result;
    /* Read under the lock so the SSID and the link state describe the same selection. */
    for (uint32 index = 0U; index <= WIFIMGR_SSID_MAX_LENGTH; ++index) {
        status->ssid[index] = station_ssid[index];
    }
    if (station_ssid[0] != '\0') {
        WifiIf_GetStation(&status->state, &status->failure, status->address);
    }
    EbOs_MutexUnlock(station_lock);
    return NEO_OK;
}
