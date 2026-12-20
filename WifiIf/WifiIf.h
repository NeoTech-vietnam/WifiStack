#ifndef WIFI_IF_H
#define WIFI_IF_H

#include "WifiMgr_Cfg.h"

/* Project adapter, not the AUTOSAR 802.11p WEth driver. */
Neo_StatusType WifiIf_Init(const WifiMgr_ConfigType *config,
                           const WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiIf_Start(void);
Neo_StatusType WifiIf_Stop(void);
Neo_StatusType WifiIf_Deinit(void);
boolean WifiIf_IsReady(void);
/* Selects the home network to join next to the SoftAP; NULL_PTR leaves it and returns to
 * SoftAP-only operation. Valid after WifiIf_Init, before or after WifiIf_Start. */
Neo_StatusType WifiIf_SetStation(const WifiMgr_CredentialsType *credentials);
/* Lock-free snapshot written by the Wi-Fi event context. */
void WifiIf_GetStation(WifiMgr_StationStateType *state, WifiMgr_StationFailureType *failure,
                       uint8 address[4]);
sint32 WifiIf_GetLastNativeError(void);

#endif
