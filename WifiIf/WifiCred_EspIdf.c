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

static Neo_StatusType map_error(esp_err_t error, const char *operation)
{
    if (error == ESP_OK) return NEO_OK;
    if (error == ESP_ERR_NVS_NOT_FOUND) return NEO_E_NOT_READY;
    ESP_LOGE("WifiCred", "%s: %s", operation, esp_err_to_name(error));
    return error == ESP_ERR_NO_MEM ? NEO_E_MEMORY : NEO_E_IO;
}

Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    nvs_handle_t handle;
    esp_err_t error = nvs_open(WIFI_CRED_NAMESPACE, NVS_READONLY, &handle);
    if (error != ESP_OK) return map_error(error, "open");
    size_t length = sizeof(credentials->ssid);
    error = nvs_get_str(handle, WIFI_CRED_SSID_KEY, credentials->ssid, &length);
    if (error == ESP_OK) {
        length = sizeof(credentials->password);
        error = nvs_get_str(handle, WIFI_CRED_PASSWORD_KEY, credentials->password, &length);
    }
    nvs_close(handle);
    return map_error(error, "load");
}

Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials)
{
    if (credentials == NULL_PTR) return NEO_E_PARAM;
    nvs_handle_t handle;
    esp_err_t error = nvs_open(WIFI_CRED_NAMESPACE, NVS_READWRITE, &handle);
    if (error != ESP_OK) return map_error(error, "open");
    error = nvs_set_str(handle, WIFI_CRED_SSID_KEY, credentials->ssid);
    if (error == ESP_OK) error = nvs_set_str(handle, WIFI_CRED_PASSWORD_KEY, credentials->password);
    if (error == ESP_OK) error = nvs_commit(handle);
    nvs_close(handle);
    return map_error(error, "store");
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
