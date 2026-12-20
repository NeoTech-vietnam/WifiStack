#ifndef WIFI_CRED_H
#define WIFI_CRED_H

#include "WifiMgr_ConfigTypes.h"

/* Platform credential store used by WifiMgr while BootCtrl serializes initialization.
 * WifiCred_Load returns NEO_E_NOT_READY when the device holds no credentials. */
Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Reads the external network record. It is kept apart from the SoftAP record so
 *           that neither can overwrite the other.
 *  @param[out] credentials Stored name and passphrase.
 *  @return  NEO_OK; NEO_E_NOT_READY when no record exists; NEO_E_PARAM, NEO_E_IO, NEO_E_MEMORY.
 */
Neo_StatusType WifiCred_LoadStation(WifiMgr_CredentialsType *credentials);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-008], TRACE[SRS_WifiStack_00012]
 *  @details Writes and commits the external network record. The SoftAP record is not touched.
 *  @param[in] credentials Name and passphrase to store.
 *  @return  NEO_OK; NEO_E_PARAM, NEO_E_IO, NEO_E_MEMORY.
 */
Neo_StatusType WifiCred_StoreStation(const WifiMgr_CredentialsType *credentials);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-007], TRACE[NEOCAM-SWS-WifiStack-008],
 *           TRACE[SRS_WifiStack_00016], TRACE[SRS_WifiStack_00017]
 *  @details Erases the external network record, passphrase first.
 *  @return  NEO_OK, also when no record exists; NEO_E_IO, NEO_E_MEMORY.
 */
Neo_StatusType WifiCred_EraseStation(void);

Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH]);
/* Fills buffer from a true random source; called before the Wi-Fi driver starts. */
Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length);

#endif
