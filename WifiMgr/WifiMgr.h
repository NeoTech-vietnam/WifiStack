#ifndef WIFI_MGR_H
#define WIFI_MGR_H

#include "WifiMgr_Cfg.h"

/* Lifecycle is serialized by BootCtrl; readiness may be read concurrently. */
Neo_StatusType WifiMgr_ValidateConfig(const WifiMgr_ConfigType *config);
Neo_StatusType WifiMgr_ValidateCredentials(const WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiMgr_ResolveCredentials(const WifiMgr_ConfigType *config,
                                          WifiMgr_CredentialsType *credentials);
void WifiMgr_WipeCredentials(WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiMgr_Init(void);
Neo_StatusType WifiMgr_Start(void);
Neo_StatusType WifiMgr_Stop(void);
Neo_StatusType WifiMgr_Deinit(void);
boolean WifiMgr_IsReady(void);
/* Home network services. Callable from any task between WifiMgr_Init and WifiMgr_Deinit;
 * they are serialized with each other, not with the lifecycle calls above. */
Neo_StatusType WifiMgr_JoinNetwork(const WifiMgr_CredentialsType *credentials);
Neo_StatusType WifiMgr_ForgetNetwork(void);
Neo_StatusType WifiMgr_GetStationStatus(WifiMgr_StationStatusType *status);

#endif
