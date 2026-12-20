#ifndef WIFI_CRED_H
#define WIFI_CRED_H

#include "WifiMgr_ConfigTypes.h"

/* Platform credential store used by WifiMgr while BootCtrl serializes initialization.
 * WifiCred_Load returns NEO_E_NOT_READY when the device holds no credentials. */
Neo_StatusType WifiCred_Load(WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiCred_Store(const WifiMgr_CredentialsType *credentials);
/* Home network record, kept apart from the SoftAP record so neither overwrites the other.
 * WifiCred_EraseStation returns NEO_OK when no record exists. */
Neo_StatusType WifiCred_LoadStation(WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiCred_StoreStation(const WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiCred_EraseStation(void);
Neo_StatusType WifiCred_GetDeviceId(uint8 device_id[WIFIMGR_DEVICE_ID_LENGTH]);
/* Fills buffer from a true random source; called before the Wi-Fi driver starts. */
Neo_StatusType WifiCred_Random(uint8 *buffer, uint32 length);

#endif
