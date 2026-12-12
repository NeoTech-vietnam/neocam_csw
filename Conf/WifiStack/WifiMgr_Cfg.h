#ifndef WIFIMGR_CFG_H
#define WIFIMGR_CFG_H
#include "WifiMgr_ConfigTypes.h"

#define WIFI_MGR_STATE_TIMEOUT_MS 5000U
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
_Static_assert(sizeof(NEOCAM_WIFI_SSID_PREFIX) - 1U <= WIFIMGR_SSID_PREFIX_MAX_LENGTH,
               "SSID prefix leaves no room for the device suffix");

#endif
