#ifndef WIFIMGR_CFG_H
#define WIFIMGR_CFG_H
#include "WifiMgr_ConfigTypes.h"

#define WIFI_MGR_STATE_TIMEOUT_MS 5000U

/** @brief   TRACE[SRS_NeoCam_00008], TRACE[SRS_WifiStack_00015], TRACE[NEOCAM-SWS-WifiStack-011]
 *  @details Number of quick attempts to join the external network after the link fails or
 *           is lost, before the camera falls back to the spaced attempts below.
 */
#define WIFI_MGR_STATION_FAST_RETRIES 3U

/** @brief   TRACE[SRS_NeoCam_00008], TRACE[SRS_WifiStack_00015], TRACE[NEOCAM-SWS-WifiStack-011]
 *  @details Time between two quick attempts, in milliseconds.
 */
#define WIFI_MGR_STATION_FAST_RETRY_MS 1000U

/** @brief   TRACE[SRS_NeoCam_00008], TRACE[SRS_WifiStack_00015], TRACE[NEOCAM-SWS-WifiStack-011]
 *  @details Time between two spaced attempts while no client uses the SoftAP, in
 *           milliseconds. Attempts never stop.
 */
#define WIFI_MGR_STATION_RETRY_MS 30000U

/** @brief   TRACE[SRS_NeoCam_00008], TRACE[SRS_NeoCam_00002], TRACE[SRS_WifiStack_00015],
 *           TRACE[NEOCAM-SWS-WifiStack-011]
 *  @details Time between two spaced attempts while a client uses the SoftAP, in
 *           milliseconds. It is longer because each attempt scans, which takes the one
 *           radio away from the SoftAP channel for a moment and disturbs that client.
 */
#define WIFI_MGR_STATION_BUSY_RETRY_MS 120000U

#ifndef NEOCAM_WIFI_CHANNEL
#define NEOCAM_WIFI_CHANNEL 1
#endif
#ifndef NEOCAM_WIFI_BANDWIDTH
#define NEOCAM_WIFI_BANDWIDTH 20
#endif
/* Generated SSIDs are "<prefix>-XXXX", where XXXX is the end of the SoftAP MAC. */
#define NEOCAM_WIFI_SSID_PREFIX "XIAO-Camera"
/* 0 = REQUIRED (release: factory provisioning only), 1 = GENERATE (development). */
#ifndef NEOCAM_WIFI_PROVISIONING
#define NEOCAM_WIFI_PROVISIONING 1
#endif
#ifndef NEOCAM_WIFI_LOG_CREDENTIALS
#define NEOCAM_WIFI_LOG_CREDENTIALS 1
#endif

_Static_assert(NEOCAM_WIFI_CHANNEL >= 1 && NEOCAM_WIFI_CHANNEL <= 11,
               "SoftAP benchmark channel must be 1..11");
_Static_assert(NEOCAM_WIFI_BANDWIDTH == 20 || NEOCAM_WIFI_BANDWIDTH == 40,
               "SoftAP bandwidth must be 20 or 40 MHz");
_Static_assert(NEOCAM_WIFI_PROVISIONING == WIFIMGR_PROVISION_REQUIRED ||
               NEOCAM_WIFI_PROVISIONING == WIFIMGR_PROVISION_GENERATE,
               "SoftAP provisioning must be 0 (required) or 1 (generate)");
_Static_assert(NEOCAM_WIFI_LOG_CREDENTIALS == 0 || NEOCAM_WIFI_LOG_CREDENTIALS == 1,
               "Credential logging must be 0 or 1");
_Static_assert(NEOCAM_WIFI_PROVISIONING == WIFIMGR_PROVISION_GENERATE ||
               NEOCAM_WIFI_LOG_CREDENTIALS == 0,
               "Release (required) provisioning must not log the passphrase");

/** @brief   TRACE[SRS_NeoCam_00008], TRACE[SRS_NeoCam_00002], TRACE[NEOCAM-SWS-WifiStack-011]
 *  @details Build-time check of the retry settings above: attempts must leave the radio to
 *           the SoftAP between them, and never follow faster while a client uses it.
 */
_Static_assert(WIFI_MGR_STATION_FAST_RETRY_MS >= 100U && WIFI_MGR_STATION_RETRY_MS >= 5000U &&
               WIFI_MGR_STATION_BUSY_RETRY_MS >= WIFI_MGR_STATION_RETRY_MS,
               "External network retries must leave the radio to the SoftAP between attempts");

_Static_assert(sizeof(NEOCAM_WIFI_SSID_PREFIX) - 1U <= WIFIMGR_SSID_PREFIX_MAX_LENGTH,
               "SSID prefix leaves no room for the device suffix");

#endif
