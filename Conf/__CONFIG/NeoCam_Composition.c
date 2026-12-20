#include "NeoCam_Composition.h"
#include "CamHmi.h"
#include "CamDev.h"
#include "CamDiag.h"
#include "CamSupv.h"
#include "CamIo.h"
#include "CamPipe.h"
#include "MediaBuf.h"
#include "WifiMgr.h"
#include "HttpSrv.h"
#include "Rte.h"

static const Rte_DevicePortsType device_ports = {CamDev_Capture, CamDev_Release, CamDev_GetInfo, CamDev_Next};
static const Rte_DiagnosticPortsType diagnostic_ports = {
    CamDiag_Init, CamDiag_Captured, CamDiag_Failed, CamDiag_StreamOpened,
    CamDiag_StreamFrame, CamDiag_GetJson
};
/** @brief   TRACE[SRS_NeoCam_00003], TRACE[SRS_NeoCam_00005], TRACE[SRS_NeoCam_00006],
 *           TRACE[NEOCAM-SWS-Rte-003], TRACE[NEOCAM-SWS-CamApp-005]
 *  @details Supervisor services the Rte offers to the user interface. Changed for the
 *           external network: the table now also connects the status report
 *           (network_json), the join request (join_network) and the forget request
 *           (forget_network) to CamSupv. The members are named, so a port can never be
 *           connected to the wrong service when the table grows.
 */
static const Rte_SupervisorPortsType supervisor_ports = {
    .select_profile = CamSupv_SelectProfile, .photo = CamSupv_Photo,
    .profile_json = CamSupv_ProfileJson, .network_json = CamSupv_NetworkJson,
    .join_network = CamSupv_JoinNetwork, .forget_network = CamSupv_ForgetNetwork
};
static Neo_StatusType connect_rte(void)
{
    return Rte_Init(&CamHmi_HttpPorts, &device_ports, &diagnostic_ports, &supervisor_ports);
}
static Neo_StatusType start_http(void) { return HttpSrv_Start(Rte_GetHttpPorts()); }

#define NEOCAM_START_SEC_CONST_UNSPECIFIED
#include "MemMap.h"
NEOCAM_SECTION static const BootCtrl_StepType startup[] = {
    {"NVS", BootCtrl_PlatformInit, BootCtrl_PlatformDeinit},
    {"JPEG pool", MediaBuf_Init, MediaBuf_Deinit},
    {"camera", CamIo_Init, CamIo_Deinit},
    {"RTE", connect_rte, Rte_Deinit},
    {"application", CamHmi_Init, CamHmi_Deinit},
    {"Wi-Fi init", WifiMgr_Init, WifiMgr_Deinit},
    {"Wi-Fi start", WifiMgr_Start, WifiMgr_Stop},
    {"producer", CamPipe_Start, CamPipe_Stop},
    {"HTTP", start_http, HttpSrv_Stop},
};
NEOCAM_SECTION static const BootCtrl_ConfigType config = {
    .steps = startup,
    .count = sizeof(startup) / sizeof(startup[0])
};
#define NEOCAM_STOP_SEC_CONST_UNSPECIFIED
#include "MemMap.h"

Neo_StatusType NeoCam_Start(void) { return BootCtrl_Start(&config); }
Neo_StatusType NeoCam_Stop(void) { return BootCtrl_Stop(); }
