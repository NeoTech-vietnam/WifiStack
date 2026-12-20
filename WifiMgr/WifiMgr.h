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

/* External network services. Callable from any task between WifiMgr_Init and WifiMgr_Deinit;
 * they are serialized with each other, not with the lifecycle calls above. */

/** @brief   TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00010], TRACE[SRS_WifiStack_00011],
 *           TRACE[SRS_WifiStack_00017], TRACE[SRS_WifiStack_00018]
 *  @details Stores the external network and starts joining it next to the SoftAP. Joining
 *           continues after the call; follow it with WifiMgr_GetStationStatus. If the
 *           record cannot be stored or the driver refuses it, no record is kept.
 *  @param[in] credentials Name (1 to 32 bytes) and printable passphrase (8 to 63 characters).
 *             The caller wipes its copy afterwards.
 *  @return  NEO_OK; NEO_E_STATE outside Init..Deinit; NEO_E_PARAM for a null pointer or an
 *           unacceptable network; otherwise the storage or driver status.
 *  @pre     Task context. Writes NVS.
 */
Neo_StatusType WifiMgr_JoinNetwork(const WifiMgr_CredentialsType *credentials);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-007], TRACE[SRS_WifiStack_00016], TRACE[SRS_WifiStack_00018]
 *  @details Erases the stored external network and returns to SoftAP-only operation. The
 *           network is left even when the erase fails.
 *  @return  NEO_OK, also when no network is stored; NEO_E_STATE outside Init..Deinit;
 *           otherwise the storage or driver status.
 *  @pre     Task context. Writes NVS.
 */
Neo_StatusType WifiMgr_ForgetNetwork(void);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-007], TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014],
 *           TRACE[SRS_WifiStack_00018]
 *  @details Reports the external network link: state, cause of the latest failure, name and
 *           IPv4 address. Never the passphrase.
 *  @param[out] status Link status; "not configured" with an empty name on failure.
 *  @return  NEO_OK; NEO_E_PARAM for a null pointer; NEO_E_STATE outside Init..Deinit.
 *  @pre     Task context.
 */
Neo_StatusType WifiMgr_GetStationStatus(WifiMgr_StationStatusType *status);

#endif
