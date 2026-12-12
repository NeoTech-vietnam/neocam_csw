#include "WifiMgr_Cfg.h"

/* No SSID or passphrase lives in firmware: WifiMgr reads per-device credentials
 * from NVS (factory provisioned) or, under the generate policy, creates them once. */
const WifiMgr_ConfigType WifiMgr_Config = {
    .ssid_prefix = NEOCAM_WIFI_SSID_PREFIX,
    .provisioning = NEOCAM_WIFI_PROVISIONING,
    .log_credentials = NEOCAM_WIFI_LOG_CREDENTIALS,
    .channel = NEOCAM_WIFI_CHANNEL,
    .max_clients = 2U,
    .bandwidth_mhz = NEOCAM_WIFI_BANDWIDTH,
};
