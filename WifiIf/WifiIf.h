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

/** @brief   TRACE[NEOCAM-SWS-WifiStack-009], TRACE[SRS_WifiStack_00010], TRACE[SRS_WifiStack_00011]
 *  @details Selects the external network to join next to the SoftAP and switches the driver
 *           between AP and APSTA mode. Only WPA2-Personal or stronger networks are joined.
 *  @param[in] credentials Network to join, or NULL_PTR to leave it and return to SoftAP-only
 *             operation.
 *  @return  NEO_OK; NEO_E_STATE before WifiIf_Init; NEO_E_PARAM for an unacceptable network;
 *           NEO_E_IO or NEO_E_MEMORY on a driver failure.
 *  @pre     Valid after WifiIf_Init, before or after WifiIf_Start. Not reentrant: WifiMgr
 *           serializes the calls.
 */
Neo_StatusType WifiIf_SetStation(const WifiMgr_CredentialsType *credentials);

/** @brief   TRACE[NEOCAM-SWS-WifiStack-010], TRACE[SRS_WifiStack_00014]
 *  @details Reads the lock-free snapshot that the Wi-Fi event context writes.
 *  @param[out] state   Link state; skipped when NULL_PTR.
 *  @param[out] failure Cause of the latest failed attempt; skipped when NULL_PTR.
 *  @param[out] address IPv4 address in network order, zero unless connected; skipped when NULL_PTR.
 */
void WifiIf_GetStation(WifiMgr_StationStateType *state, WifiMgr_StationFailureType *failure,
                       uint8 address[4]);

sint32 WifiIf_GetLastNativeError(void);

#endif
