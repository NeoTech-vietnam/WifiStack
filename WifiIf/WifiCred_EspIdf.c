#include "WifiCred.h"

#include <stddef.h>

#include "bootloader_random.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "nvs.h"

/* Factory tooling writes these keys; see neocam_csw TOOLCONF/provision_wifi.py. */
#define WIFI_CRED_NAMESPACE "neo_wifi"
#define WIFI_CRED_SSID_KEY "ssid"
#define WIFI_CRED_PASSWORD_KEY "psk"
/** @brief   TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details NVS keys of the external network record written by WifiMgr_JoinNetwork. They
 *           are apart from the SoftAP keys above, and factory tooling does not use them.
 */
#define WIFI_CRED_STATION_SSID_KEY "sta_ssid"
#define WIFI_CRED_STATION_PASSWORD_KEY "sta_psk"

static Neo_StatusType map_error(esp_err_t error, const char *operation)
{
    if (error == ESP_OK) return NEO_OK;
    if (error == ESP_ERR_NVS_NOT_FOUND) return NEO_E_NOT_READY;
    ESP_LOGE("WifiCred", "%s: %s", operation, esp_err_to_name(error));
    return error == ESP_ERR_NO_MEM ? NEO_E_MEMORY : NEO_E_IO;
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-003], TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Reads one name and passphrase pair from the Wi-Fi namespace. Shared by the SoftAP
 *           record and the external network record, which differ only in their keys.
 *  @param[in]  ssid_key     NVS key of the network name.
 *  @param[in]  password_key NVS key of the passphrase.
 *  @param[out] credentials  Receives the record; its content is undefined on failure.
 *  @return  NEO_OK, NEO_E_PARAM for a null pointer, NEO_E_NOT_READY when no record exists,
 *           NEO_E_MEMORY or NEO_E_IO when the storage fails.
 */
static Neo_StatusType load(const char *ssid_key, const char *password_key,
                           WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    nvs_handle_t handle;
    esp_err_t error = nvs_open(WIFI_CRED_NAMESPACE, NVS_READONLY, &handle);
    if (error != ESP_OK) return map_error(error, "open");
    size_t length = sizeof(credentials->ssid);
    error = nvs_get_str(handle, ssid_key, credentials->ssid, &length);
    if (error == ESP_OK) {
        length = sizeof(credentials->password);
        error = nvs_get_str(handle, password_key, credentials->password, &length);
    }
    nvs_close(handle);
    return map_error(error, "load");
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-003], TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Writes one name and passphrase pair to the Wi-Fi namespace and commits it.
 *  @param[in] ssid_key     NVS key of the network name.
 *  @param[in] password_key NVS key of the passphrase.
 *  @param[in] credentials  Validated record to store.
 *  @return  NEO_OK, NEO_E_PARAM for a null pointer, NEO_E_MEMORY or NEO_E_IO when the
 *           storage fails. The caller erases the record after a failure.
 */
static Neo_StatusType store(const char *ssid_key, const char *password_key,
                            const WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    nvs_handle_t handle;
    esp_err_t error = nvs_open(WIFI_CRED_NAMESPACE, NVS_READWRITE, &handle);
    if (error != ESP_OK) return map_error(error, "open");
    error = nvs_set_str(handle, ssid_key, credentials->ssid);
    if (error == ESP_OK) error = nvs_set_str(handle, password_key, credentials->password);
    if (error == ESP_OK) error = nvs_commit(handle);
    nvs_close(handle);
    return map_error(error, "store");
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-003]
 *  @details Behavior unchanged; the body moved to load() so the external network record
 *           can share it. Implements the contract documented in WifiCred.h.
 */
Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials)
{
    return load(WIFI_CRED_SSID_KEY, WIFI_CRED_PASSWORD_KEY, credentials);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-003]
 *  @details Behavior unchanged; the body moved to store() so the external network record
 *           can share it. Implements the contract documented in WifiCred.h.
 */
Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials)
{
    return store(WIFI_CRED_SSID_KEY, WIFI_CRED_PASSWORD_KEY, credentials);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Implements the contract documented in WifiCred.h.
 */
Neo_StatusType WifiCred_LoadStation(WifiMgr_CredentialsType *credentials)
{
    return load(WIFI_CRED_STATION_SSID_KEY, WIFI_CRED_STATION_PASSWORD_KEY, credentials);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Implements the contract documented in WifiCred.h.
 */
Neo_StatusType WifiCred_StoreStation(const WifiMgr_CredentialsType *credentials)
{
    return store(WIFI_CRED_STATION_SSID_KEY, WIFI_CRED_STATION_PASSWORD_KEY, credentials);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-007], TRACE[NEOCAM-SWS-WifiStack-008],
 *           TRACE[SRS_WifiStack_00016], TRACE[SRS_WifiStack_00017]
 *  @details Implements the contract documented in WifiCred.h.
 */
Neo_StatusType WifiCred_EraseStation(void)
{
    nvs_handle_t handle;
    esp_err_t error = nvs_open(WIFI_CRED_NAMESPACE, NVS_READWRITE, &handle);
    if (error != ESP_OK) return map_error(error, "open");
    /* Erase the passphrase first: a partial erase must not leave a usable secret. */
    error = nvs_erase_key(handle, WIFI_CRED_STATION_PASSWORD_KEY);
    if (error == ESP_OK || error == ESP_ERR_NVS_NOT_FOUND) {
        error = nvs_erase_key(handle, WIFI_CRED_STATION_SSID_KEY);
    }
    if (error == ESP_ERR_NVS_NOT_FOUND) error = ESP_OK;
    if (error == ESP_OK) error = nvs_commit(handle);
    nvs_close(handle);
    return map_error(error, "erase");
}

Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH])
{
    if (device_id == NULL_PTR) return NEO_E_PARAM;
    return map_error(esp_read_mac(device_id, ESP_MAC_WIFI_SOFTAP), "device id");
}

Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length)
{
    if (buffer == NULL_PTR) return NEO_E_PARAM;
    /* RF is still off here, so enable the SAR ADC entropy source for true randomness.
     * Safe because neither Wi-Fi nor the ADC is in use during this boot step. */
    bootloader_random_enable();
    esp_fill_random(buffer, length);
    bootloader_random_disable();
    return NEO_OK;
}
