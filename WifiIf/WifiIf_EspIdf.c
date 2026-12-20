#include "WifiIf.h"
#include "WifiMgr.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"

/** @brief   TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00015]
 *  @details Defaults of the external network retry policy; product configuration
 *           (WifiMgr_Cfg.h) may override each one. FAST_RETRIES attempts follow
 *           FAST_RETRY_MS apart, later attempts RETRY_MS apart, or BUSY_RETRY_MS apart
 *           while a client is connected to the SoftAP.
 */
#ifndef WIFI_MGR_STATION_FAST_RETRIES
#define WIFI_MGR_STATION_FAST_RETRIES 3U
#endif
#ifndef WIFI_MGR_STATION_FAST_RETRY_MS
#define WIFI_MGR_STATION_FAST_RETRY_MS 1000U
#endif
#ifndef WIFI_MGR_STATION_RETRY_MS
#define WIFI_MGR_STATION_RETRY_MS 30000U
#endif
#ifndef WIFI_MGR_STATION_BUSY_RETRY_MS
#define WIFI_MGR_STATION_BUSY_RETRY_MS 120000U
#endif

static esp_netif_t *ap_netif;
static esp_event_handler_instance_t event_handler;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-009], TRACE[SRS_WifiStack_00010]
 *  @details Station interface towards the external network and its driver attachment.
 *           Both exist from WifiIf_Init to WifiIf_Deinit, also in SoftAP-only mode.
 */
static esp_netif_t *sta_netif;
static boolean sta_attached;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Registration of ip_event, which reports the address the external network gave.
 */
static esp_event_handler_instance_t ip_handler;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00015]
 *  @details One-shot timer that starts the next connection attempt.
 */
static esp_timer_handle_t retry_timer;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Snapshot of the external network link. Written by the Wi-Fi event and timer
 *           contexts and by WifiIf_SetStation, read by any task, hence atomic.
 *           station_address is IPv4 in network byte order and zero when there is none.
 */
static atomic_bool station_selected;
static atomic_int station_state;
static atomic_int station_failure;
static atomic_uint station_address;

/** @brief   TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00015]
 *  @details Inputs of the retry policy: failed attempts since the last success, and the
 *           number of clients connected to the SoftAP.
 */
static atomic_uint station_attempts;
static atomic_int softap_clients;
static boolean netif_initialized;
static boolean owns_event_loop;
static boolean wifi_initialized;
static boolean wifi_started;
static boolean netif_attached;
static atomic_bool ready;
static esp_err_t first_native_error;

static Neo_StatusType record_error(esp_err_t error, const char *operation)
{
    if (error == ESP_OK) return NEO_OK;
    if (first_native_error == ESP_OK) first_native_error = error;
    ESP_LOGE("WifiIf", "%s: %s", operation, esp_err_to_name(error));
    return error == ESP_ERR_NO_MEM ? NEO_E_MEMORY : NEO_E_IO;
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Starts a fresh link snapshot: no failure, no address, no counted attempts.
 *  @param[in] state State to publish, NOT_CONFIGURED or CONNECTING.
 */
static void reset_station(WifiMgr_StationStateType state)
{
    atomic_store(&station_state, (int)state);
    atomic_store(&station_failure, (int)WIFIMGR_STATION_FAILURE_NONE);
    atomic_store(&station_address, 0U);
    atomic_store(&station_attempts, 0U);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00015]
 *  @details Arms the timer for the next connection attempt. The first attempts follow
 *           quickly. Later ones are spaced, and spaced further while a client uses the
 *           SoftAP: each attempt scans, which takes the one radio away from the SoftAP
 *           channel for a moment. Attempts never stop, so the camera returns to the
 *           external network by itself.
 */
static void schedule_retry(void)
{
    if (retry_timer == NULL_PTR) return;
    unsigned attempts = atomic_fetch_add(&station_attempts, 1U);
    uint64_t delay_ms = attempts < WIFI_MGR_STATION_FAST_RETRIES ? WIFI_MGR_STATION_FAST_RETRY_MS
                      : atomic_load(&softap_clients) > 0 ? WIFI_MGR_STATION_BUSY_RETRY_MS
                                                         : WIFI_MGR_STATION_RETRY_MS;
    (void)esp_timer_stop(retry_timer);
    (void)esp_timer_start_once(retry_timer, delay_ms * 1000U);
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00015]
 *  @details Timer callback: starts one connection attempt if a network is still selected
 *           and not connected, and schedules the next one when the driver refuses.
 *  @param[in] arg Unused.
 */
static void retry_station(void *arg)
{
    (void)arg;
    if (!wifi_started || !atomic_load(&station_selected) ||
        atomic_load(&station_state) == (int)WIFIMGR_STATION_CONNECTED) return;
    if (esp_wifi_connect() != ESP_OK) schedule_retry();
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Maps a native disconnect reason to the cause shown to the user.
 *  @param[in] reason   Reason code of the disconnect event.
 *  @param[in] previous Cause published so far; kept when the camera itself left the network.
 *  @return  Network not found, passphrase rejected, or other.
 */
static WifiMgr_StationFailureType failure_from_reason(uint8_t reason, WifiMgr_StationFailureType previous)
{
    switch (reason) {
    case WIFI_REASON_ASSOC_LEAVE: /* Requested locally while changing networks. */
        return previous;
    case WIFI_REASON_NO_AP_FOUND:
    case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
    case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
    case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD:
        return WIFIMGR_STATION_FAILURE_NOT_FOUND;
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_MIC_FAILURE:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
        return WIFIMGR_STATION_FAILURE_AUTH;
    default:
        return WIFIMGR_STATION_FAILURE_OTHER;
    }
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[NEOCAM-SWS-WifiStack-011],
 *           TRACE[SRS_WifiStack_00014], TRACE[SRS_WifiStack_00015]
 *  @details Changed for the external network: counts SoftAP clients, starts the first
 *           attempt when the station starts, and on a lost link publishes the cause and
 *           schedules a retry. SoftAP readiness handling is unchanged.
 *  @param[in] arg  Unused.
 *  @param[in] base Unused; the handler is registered for WIFI_EVENT only.
 *  @param[in] id   Wi-Fi event identifier.
 *  @param[in] data Event payload, may be NULL_PTR.
 */
static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    switch (id) {
    case WIFI_EVENT_AP_START:
        atomic_store(&ready, true);
        break;
    case WIFI_EVENT_AP_STOP:
        atomic_store(&ready, false);
        atomic_store(&softap_clients, 0);
        break;
    case WIFI_EVENT_AP_STACONNECTED:
        atomic_fetch_add(&softap_clients, 1);
        break;
    case WIFI_EVENT_AP_STADISCONNECTED:
        if (atomic_load(&softap_clients) > 0) atomic_fetch_sub(&softap_clients, 1);
        break;
    case WIFI_EVENT_STA_START:
        if (atomic_load(&station_selected) && esp_wifi_connect() != ESP_OK) schedule_retry();
        break;
    case WIFI_EVENT_STA_DISCONNECTED:
        atomic_store(&station_address, 0U);
        if (!atomic_load(&station_selected)) break;
        atomic_store(&station_state, (int)WIFIMGR_STATION_CONNECTING);
        if (data != NULL_PTR) {
            const wifi_event_sta_disconnected_t *event = data;
            atomic_store(&station_failure, (int)failure_from_reason(event->reason,
                (WifiMgr_StationFailureType)atomic_load(&station_failure)));
        }
        schedule_retry();
        break;
    default:
        break;
    }
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Publishes the connected state with the address received from the external
 *           network, and returns to connecting when the address is lost.
 *  @param[in] arg  Unused.
 *  @param[in] base Unused; the handler is registered for IP_EVENT only.
 *  @param[in] id   IP event identifier.
 *  @param[in] data Event payload, may be NULL_PTR.
 */
static void ip_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == IP_EVENT_STA_GOT_IP && data != NULL_PTR && atomic_load(&station_selected)) {
        const ip_event_got_ip_t *event = data;
        atomic_store(&station_address, (unsigned)event->ip_info.ip.addr);
        atomic_store(&station_failure, (int)WIFIMGR_STATION_FAILURE_NONE);
        atomic_store(&station_attempts, 0U);
        atomic_store(&station_state, (int)WIFIMGR_STATION_CONNECTED);
        ESP_LOGI("WifiIf", "External network joined, address " IPSTR, IP2STR(&event->ip_info.ip));
    } else if (id == IP_EVENT_STA_LOST_IP) {
        atomic_store(&station_address, 0U);
        if (atomic_load(&station_selected)) atomic_store(&station_state, (int)WIFIMGR_STATION_CONNECTING);
    }
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-009], TRACE[NEOCAM-SWS-WifiStack-011],
 *           TRACE[SRS_WifiStack_00010], TRACE[SRS_WifiStack_00015]
 *  @details Changed for the external network: also creates the station interface, the
 *           retry timer and the IP event handler, and turns modem sleep off. The driver
 *           still starts in AP mode. The rest of the contract is documented in WifiIf.h.
 */
Neo_StatusType WifiIf_Init(const WifiMgr_ConfigType *config,
                           const WifiMgr_CredentialsType *credentials)
{
    if (WifiMgr_ValidateConfig(config) != NEO_OK ||
        WifiMgr_ValidateCredentials(credentials) != NEO_OK) {
        return NEO_E_PARAM;
    }
    if (wifi_initialized || ap_netif != NULL_PTR || sta_netif != NULL_PTR || owns_event_loop ||
        event_handler != NULL_PTR || ip_handler != NULL_PTR || retry_timer != NULL_PTR) {
        return NEO_E_STATE;
    }
    atomic_store(&station_selected, false);
    atomic_store(&softap_clients, 0);
    reset_station(WIFIMGR_STATION_NOT_CONFIGURED);
    first_native_error = ESP_OK;
    esp_err_t error;
    if (!netif_initialized) {
        error = esp_netif_init();
        if (error != ESP_OK) return record_error(error, "netif init");
        /* ESP-IDF cannot deinitialize its TCP/IP stack; retain it across restarts. */
        netif_initialized = TRUE;
    }
    error = esp_event_loop_create_default();
    if (error == ESP_OK) owns_event_loop = TRUE;
    else if (error != ESP_ERR_INVALID_STATE) return record_error(error, "event loop init");

    esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_WIFI_AP();
    ap_netif = esp_netif_new(&netif_config);
    if (ap_netif == NULL_PTR) {
        error = ESP_ERR_NO_MEM;
        goto failed;
    }
    error = esp_netif_attach_wifi_ap(ap_netif);
    if (error != ESP_OK) goto failed;
    netif_attached = TRUE;
    error = esp_wifi_set_default_wifi_ap_handlers();
    if (error != ESP_OK) goto failed;
    /* The station interface exists from the start; it stays idle in SoftAP-only mode. */
    esp_netif_config_t sta_config = ESP_NETIF_DEFAULT_WIFI_STA();
    sta_netif = esp_netif_new(&sta_config);
    if (sta_netif == NULL_PTR) {
        error = ESP_ERR_NO_MEM;
        goto failed;
    }
    error = esp_netif_attach_wifi_station(sta_netif);
    if (error != ESP_OK) goto failed;
    sta_attached = TRUE;
    error = esp_wifi_set_default_wifi_sta_handlers();
    if (error != ESP_OK) goto failed;
    /* Announce the device name to the access point of the external network. An SSID that
     * is not a valid host name keeps the SDK default, which is not an error. */
    (void)esp_netif_set_hostname(sta_netif, credentials->ssid);
    const esp_timer_create_args_t timer_args = {.callback = retry_station, .name = "wifi_sta_retry"};
    error = esp_timer_create(&timer_args, &retry_timer);
    if (error != ESP_OK) goto failed;
    error = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event,
                                               NULL_PTR, &event_handler);
    if (error != ESP_OK) goto failed;
    error = esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, ip_event,
                                               NULL_PTR, &ip_handler);
    if (error != ESP_OK) goto failed;

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    error = esp_wifi_init(&init);
    if (error != ESP_OK) goto failed;
    wifi_initialized = TRUE;
    error = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (error != ESP_OK) goto failed;
    /* The camera streams continuously; modem sleep would add latency on the station link. */
    error = esp_wifi_set_ps(WIFI_PS_NONE);
    if (error != ESP_OK) goto failed;
    wifi_config_t wifi = {0};
    size_t ssid_length = strlen(credentials->ssid);
    memcpy(wifi.ap.ssid, credentials->ssid, ssid_length);
    memcpy(wifi.ap.password, credentials->password, strlen(credentials->password));
    wifi.ap.ssid_len = ssid_length;
    wifi.ap.channel = config->channel;
    wifi.ap.max_connection = config->max_clients;
    wifi.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_LOGI("WifiIf", "AP SSID: %s", credentials->ssid);
    if (config->log_credentials) {
        ESP_LOGW("WifiIf", "AP passphrase (development logging): %s", credentials->password);
    }
    error = esp_wifi_set_mode(WIFI_MODE_AP);
    if (error == ESP_OK) error = esp_wifi_set_bandwidth(WIFI_IF_AP,
        config->bandwidth_mhz == 40U ? WIFI_BW40 : WIFI_BW20);
    if (error == ESP_OK) error = esp_wifi_set_config(WIFI_IF_AP, &wifi);
    memset(&wifi, 0, sizeof(wifi));
    if (error != ESP_OK) goto failed;
    return NEO_OK;

failed:
    {
        Neo_StatusType result = record_error(error, "AP initialization");
        (void)WifiIf_Deinit();
        return result;
    }
}

Neo_StatusType WifiIf_Start(void)
{
    if (!wifi_initialized) return NEO_E_STATE;
    if (wifi_started) return NEO_OK;
    esp_err_t error = esp_wifi_start();
    if (error != ESP_OK) return record_error(error, "AP start");
    wifi_started = TRUE;
    return NEO_OK;
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00014]
 *  @details Changed for the external network: stops the retry timer and reports a selected
 *           network as connecting without an address. The rest of the contract is
 *           documented in WifiIf.h.
 */
Neo_StatusType WifiIf_Stop(void)
{
    if (!wifi_started) return NEO_OK;
    esp_err_t error = esp_wifi_stop();
    if (error != ESP_OK) return record_error(error, "AP stop");
    wifi_started = FALSE;
    if (retry_timer != NULL_PTR) (void)esp_timer_stop(retry_timer);
    atomic_store(&station_address, 0U);
    if (atomic_load(&station_selected)) atomic_store(&station_state, (int)WIFIMGR_STATION_CONNECTING);
    return NEO_OK;
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-009], TRACE[NEOCAM-SWS-WifiStack-012],
 *           TRACE[SRS_WifiStack_00010], TRACE[SRS_WifiStack_00011], TRACE[SRS_WifiStack_00017]
 *  @details Implements the contract documented in WifiIf.h. The native configuration that
 *           holds the passphrase is cleared after use, and the passphrase is never logged.
 */
Neo_StatusType WifiIf_SetStation(const WifiMgr_CredentialsType *credentials)
{
    if (!wifi_initialized) return NEO_E_STATE;
    if (credentials != NULL_PTR && WifiMgr_ValidateCredentials(credentials) != NEO_OK) return NEO_E_PARAM;
    wifi_mode_t mode = WIFI_MODE_AP;
    esp_err_t error = esp_wifi_get_mode(&mode);
    if (error != ESP_OK) return record_error(error, "station mode");
    /* Quiet the event path while the selection changes. */
    atomic_store(&station_selected, false);
    (void)esp_timer_stop(retry_timer);
    if (mode == WIFI_MODE_APSTA && wifi_started) (void)esp_wifi_disconnect();
    if (credentials == NULL_PTR) {
        reset_station(WIFIMGR_STATION_NOT_CONFIGURED);
        if (mode == WIFI_MODE_APSTA) {
            error = esp_wifi_set_mode(WIFI_MODE_AP);
            if (error != ESP_OK) return record_error(error, "station leave");
        }
        ESP_LOGI("WifiIf", "External network: none");
        return NEO_OK;
    }
    wifi_config_t wifi = {0};
    memcpy(wifi.sta.ssid, credentials->ssid, strlen(credentials->ssid));
    memcpy(wifi.sta.password, credentials->password, strlen(credentials->password));
    wifi.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    wifi.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    /* Open, WEP and WPA-only networks are not joined. */
    wifi.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi.sta.pmf_cfg.capable = true;
    wifi.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    if (mode != WIFI_MODE_APSTA) error = esp_wifi_set_mode(WIFI_MODE_APSTA);
    if (error == ESP_OK) error = esp_wifi_set_config(WIFI_IF_STA, &wifi);
    memset(&wifi, 0, sizeof(wifi));
    if (error != ESP_OK) {
        reset_station(WIFIMGR_STATION_NOT_CONFIGURED);
        return record_error(error, "station configuration");
    }
    reset_station(WIFIMGR_STATION_CONNECTING);
    atomic_store(&station_selected, true);
    /* The passphrase is never logged, whatever log_credentials says. */
    ESP_LOGI("WifiIf", "External network: %s", credentials->ssid);
    /* Before WifiIf_Start the station start event begins the first attempt. */
    if (wifi_started && esp_wifi_connect() != ESP_OK) schedule_retry();
    return NEO_OK;
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Implements the contract documented in WifiIf.h.
 */
void WifiIf_GetStation(WifiMgr_StationStateType *state, WifiMgr_StationFailureType *failure,
                       uint8 address[4])
{
    if (state != NULL_PTR) *state = (WifiMgr_StationStateType)atomic_load(&station_state);
    if (failure != NULL_PTR) *failure = (WifiMgr_StationFailureType)atomic_load(&station_failure);
    if (address != NULL_PTR) {
        uint32_t value = (uint32_t)atomic_load(&station_address);
        memcpy(address, &value, sizeof(value));
    }
}

/** @brief   TRACE[NEOCAM-SWS-WifiStack-009], TRACE[NEOCAM-SWS-WifiStack-011], TRACE[SRS_WifiStack_00010]
 *  @details Changed for the external network: also deletes the retry timer, the IP event
 *           handler and the station interface, and clears the link snapshot. The rest of
 *           the contract is documented in WifiIf.h.
 */
Neo_StatusType WifiIf_Deinit(void)
{
    Neo_StatusType result = WifiIf_Stop();
    if (result != NEO_OK) return result;
    atomic_store(&station_selected, false);
    if (retry_timer != NULL_PTR) {
        (void)esp_timer_stop(retry_timer);
        esp_err_t error = esp_timer_delete(retry_timer);
        if (error != ESP_OK) return record_error(error, "retry timer delete");
        retry_timer = NULL_PTR;
    }
    if (wifi_initialized) {
        esp_err_t error = esp_wifi_deinit();
        if (error != ESP_OK) return record_error(error, "Wi-Fi deinit");
        wifi_initialized = FALSE;
    }
    if (event_handler != NULL_PTR) {
        esp_err_t error = esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, event_handler);
        if (error != ESP_OK) return record_error(error, "event unregister");
        event_handler = NULL_PTR;
    }
    if (ip_handler != NULL_PTR) {
        esp_err_t error = esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, ip_handler);
        if (error != ESP_OK) return record_error(error, "IP event unregister");
        ip_handler = NULL_PTR;
    }
    if (sta_netif != NULL_PTR) {
        if (sta_attached) {
            esp_err_t error = esp_wifi_clear_default_wifi_driver_and_handlers(sta_netif);
            if (error != ESP_OK) return record_error(error, "station netif detach");
            sta_attached = FALSE;
        }
        esp_netif_destroy(sta_netif);
        sta_netif = NULL_PTR;
    }
    if (ap_netif != NULL_PTR) {
        if (netif_attached) {
            esp_err_t error = esp_wifi_clear_default_wifi_driver_and_handlers(ap_netif);
            if (error != ESP_OK) return record_error(error, "netif detach");
            netif_attached = FALSE;
        }
        esp_netif_destroy(ap_netif);
        ap_netif = NULL_PTR;
    }
    if (owns_event_loop) {
        esp_err_t error = esp_event_loop_delete_default();
        if (error != ESP_OK) return record_error(error, "event loop deinit");
        owns_event_loop = FALSE;
    }
    atomic_store(&ready, false);
    atomic_store(&softap_clients, 0);
    reset_station(WIFIMGR_STATION_NOT_CONFIGURED);
    return NEO_OK;
}

boolean WifiIf_IsReady(void)
{
    return atomic_load(&ready);
}

sint32 WifiIf_GetLastNativeError(void)
{
    return (sint32)first_native_error;
}
