#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "CamHmi.h"
#include "CamDev.h"
#include "CamDiag.h"
#include "CamSupv.h"
#include "CamIo.h"
#include "CamPipe.h"
#include "EbOs.h"
#include "Rte.h"
#include "WifiMgr.h"

struct EbOs_Mutex { boolean held; };
static uint64 now_us;
static unsigned captures, releases;
static Neo_StatusType capture_result = NEO_OK;
static const uint8 jpeg[] = {0xff, 0xd8, 0xff, 0xd9};
static Neo_ProfileIdType active_profile = NEO_PROFILE_SAFE;

Neo_StatusType EbOs_MutexCreate(EbOs_MutexType *value)
{
    *value = calloc(1, sizeof(**value));
    return *value ? NEO_OK : NEO_E_MEMORY;
}
Neo_StatusType EbOs_MutexLock(EbOs_MutexType value, uint32 wait)
{
    (void)wait;
    assert(value && !value->held);
    value->held = TRUE;
    return NEO_OK;
}
void EbOs_MutexUnlock(EbOs_MutexType value) { assert(value && value->held); value->held = FALSE; }
void EbOs_MutexDelete(EbOs_MutexType value) { free(value); }
uint64 LocalTime_GetUs(void) { return now_us; }
Neo_StatusType CamPipe_AcquireLatest(uint64 after_sequence, uint32 timeout_ms, Neo_FrameType *frame)
{
    (void)after_sequence;
    (void)timeout_ms;
    if (capture_result != NEO_OK) return capture_result;
    ++captures;
    const Neo_ProfileType *profile = Neo_ProfileGet(active_profile);
    *frame = (Neo_FrameType){.data = jpeg, .length = sizeof(jpeg), .width = 640,
        .height = 480, .capture_ms = 42, .token = {0, captures},
        .sequence = captures, .profile_epoch = 1, .target_fps = profile->target_fps};
    return NEO_OK;
}
Neo_StatusType CamPipe_Release(Neo_BufferTokenType token) { assert(token.generation); ++releases; return NEO_OK; }
Neo_StatusType CamPipe_RequestProfile(Neo_ProfileIdType profile)
{
    active_profile = profile;
    return NEO_OK;
}
Neo_StatusType CamPipe_Photo(Neo_FrameType *frame)
{
    Neo_StatusType result = CamPipe_AcquireLatest(0, 0, frame);
    if (result == NEO_OK) { frame->width = 2048; frame->height = 1536; frame->target_fps = 0; }
    return result;
}
Neo_StatusType CamPipe_GetStats(Neo_PipelineStatsType *stats)
{
    *stats = (Neo_PipelineStatsType){.state = NEO_PIPE_RUNNING, .active_profile = active_profile,
        .requested_profile = active_profile, .epoch = 1, .captured = captures, .capture_fps_x100 = 3000,
        .acquire_p95_us = 42000, .copy_p95_us = 100, .free_internal = 100000,
        .free_psram = 1000000, .min_free_internal = 88000, .min_free_psram = 800000,
        .cpu_mhz = 160, .psram_mhz = 40};
    return NEO_OK;
}
Neo_StatusType CamIo_GetInfo(Neo_CameraInfoType *info)
{
    *info = (Neo_CameraInfoType){.width = 640, .height = 480, .sensor_pid = 0x3660,
        .sensor_name = "OV3660"};
    return NEO_OK;
}

/* Wi-Fi stack stand-in for TC_NeoCam_NET_001 to TC_NeoCam_NET_010: it remembers what the
 * application asked for and reports the link status the test sets. The Wi-Fi stack itself
 * is verified by TC_WifiStack_NET_001 to TC_WifiStack_NET_011 in WifiStack. */
static WifiMgr_StationStatusType station;
static char joined_password[WIFIMGR_PASSWORD_MAX_LENGTH + 1U];
static unsigned joins, forgets;
static Neo_StatusType join_result = NEO_OK;
void WifiMgr_WipeCredentials(WifiMgr_CredentialsType *credentials) { memset(credentials, 0, sizeof(*credentials)); }
Neo_StatusType WifiMgr_JoinNetwork(const WifiMgr_CredentialsType *credentials)
{
    ++joins;
    if (join_result != NEO_OK) return join_result;
    station = (WifiMgr_StationStatusType){.state = WIFIMGR_STATION_CONNECTING};
    strcpy(station.ssid, credentials->ssid);
    strcpy(joined_password, credentials->password);
    return NEO_OK;
}
Neo_StatusType WifiMgr_ForgetNetwork(void)
{
    ++forgets;
    station = (WifiMgr_StationStatusType){0};
    return NEO_OK;
}
Neo_StatusType WifiMgr_GetStationStatus(WifiMgr_StationStatusType *status) { *status = station; return NEO_OK; }

/** @brief   Test cases TC_NeoCam_NET_003 to TC_NeoCam_NET_010.
 *  @details Integration test of the external network path from the HTTP ports of the user
 *           interface (CamHmi) through the Rte and the supervisor (CamSupv) to the Wi-Fi
 *           stack services: NEOCAM-SWS-CamApp-005 and NEOCAM-SWS-Rte-003 against
 *           SRS_NeoCam_00003, -00005, -00006, -00007 and -00010. Each case names the
 *           requirement it verifies. TC_NeoCam_NET_001 and TC_NeoCam_NET_002 are in main().
 *  @param[in] ports HTTP ports of the user interface, as the HTTP server receives them.
 */
static void test_external_network(const Neo_HttpPortsType *ports)
{
    char text[6144];
    uint32 length = 0;
    /* TC_NeoCam_NET_003: with no network stored the status reads "not_configured" with an
     * empty name and address; a missing or too small buffer is refused.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00005] */
    assert(ports->network(NULL_PTR, 0, &length) == NEO_E_PARAM);
    assert(ports->network(text, 8, &length) == NEO_E_TOO_LARGE);
    assert(ports->network(text, sizeof(text), &length) == NEO_OK && length == strlen(text));
    assert(strcmp(text, "{\"state\":\"not_configured\",\"ssid\":\"\",\"address\":\"\",\"failure\":\"none\"}") == 0);

    /* TC_NeoCam_NET_004: the supervisor refuses a missing or empty name, a name above 32
     * bytes and a passphrase outside 8 to 63 characters before the Wi-Fi stack is asked.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00003] */
    assert(ports->join_network(NULL_PTR, "test-passphrase") == NEO_E_PARAM);
    assert(ports->join_network("Test", NULL_PTR) == NEO_E_PARAM);
    assert(ports->join_network("", "test-passphrase") == NEO_E_PARAM);
    assert(ports->join_network("Test", "short") == NEO_E_PARAM);
    assert(ports->join_network("abcdefghijklmnopqrstuvwxyz0123456", "test-passphrase") == NEO_E_PARAM);
    assert(ports->join_network("Test",
        "0123456789012345678901234567890123456789012345678901234567890123") == NEO_E_PARAM);
    assert(joins == 0);

    /* TC_NeoCam_NET_005: a join request reaches the Wi-Fi stack with its name and
     * passphrase, and the status then reports "connecting" with the name. A name with
     * quotes, a backslash, a control character and UTF-8 stays valid JSON.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00003],
     * TRACE[SRS_NeoCam_00005] */
    assert(ports->join_network("Qu\xc3\xa1n \"A\\B\"\x01", "test-passphrase") == NEO_OK);
    assert(joins == 1 && strcmp(joined_password, "test-passphrase") == 0);
    assert(ports->network(text, sizeof(text), &length) == NEO_OK && length == strlen(text));
    assert(strcmp(text, "{\"state\":\"connecting\",\"ssid\":\"Qu\xc3\xa1n \\\"A\\\\B\\\"\\u0001\","
                        "\"address\":\"\",\"failure\":\"none\"}") == 0);

    /* TC_NeoCam_NET_006: the passphrase is never part of what the user interface can read back.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00007] */
    assert(strstr(text, "test-passphrase") == NULL);

    /* TC_NeoCam_NET_007: the status names the cause of a failed attempt: passphrase
     * rejected ("auth") or network not found ("not_found").
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00005] */
    station.failure = WIFIMGR_STATION_FAILURE_AUTH;
    assert(ports->network(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"failure\":\"auth\""));
    station.failure = WIFIMGR_STATION_FAILURE_NOT_FOUND;
    assert(ports->network(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"failure\":\"not_found\""));

    /* TC_NeoCam_NET_008: once connected the status reports "connected" and the address to
     * open. The longest name (32 bytes) made only of characters that need escaping, with
     * the longest passphrase (63 characters), is accepted and its status still fits.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00003],
     * TRACE[SRS_NeoCam_00005] */
    char longest[WIFIMGR_SSID_MAX_LENGTH + 1U];
    memset(longest, 0x1f, WIFIMGR_SSID_MAX_LENGTH); longest[WIFIMGR_SSID_MAX_LENGTH] = '\0';
    assert(ports->join_network(longest, "0123456789012345678901234567890123456789012345678901234567890ab") == NEO_OK);
    assert(strlen(joined_password) == 63);
    station.state = WIFIMGR_STATION_CONNECTED;
    station.failure = WIFIMGR_STATION_FAILURE_NONE;
    memcpy(station.address, (uint8[]){192, 168, 1, 57}, 4);
    assert(ports->network(text, sizeof(text), &length) == NEO_OK && length == strlen(text));
    assert(strstr(text, "\"state\":\"connected\"") && strstr(text, "\"address\":\"192.168.1.57\""));
    assert(length == 73U + 32U * 6U); /* Fixed part plus 32 six-character escapes. */

    /* TC_NeoCam_NET_009: when the Wi-Fi stack cannot store or apply a join request, its
     * error reaches the user interface unchanged.
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00010] */
    join_result = NEO_E_IO;
    assert(ports->join_network("Test", "test-passphrase") == NEO_E_IO);
    join_result = NEO_OK;

    /* TC_NeoCam_NET_010: a forget request reaches the Wi-Fi stack, and the status returns
     * to "not_configured".
     * TRACE[NEOCAM-SWS-CamApp-005], TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00006] */
    assert(ports->forget_network() == NEO_OK && forgets == 1);
    assert(ports->network(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"state\":\"not_configured\""));
}

int main(void)
{
    const Rte_DevicePortsType device = {CamDev_Capture, CamDev_Release, CamDev_GetInfo, CamDev_Next};
    const Rte_DiagnosticPortsType diagnostics = {CamDiag_Init, CamDiag_Captured, CamDiag_Failed,
        CamDiag_StreamOpened, CamDiag_StreamFrame, CamDiag_GetJson};
    const Rte_SupervisorPortsType supervisor = {
        .select_profile = CamSupv_SelectProfile, .photo = CamSupv_Photo, .profile_json = CamSupv_ProfileJson,
        .network_json = CamSupv_NetworkJson, .join_network = CamSupv_JoinNetwork,
        .forget_network = CamSupv_ForgetNetwork};
    /* TC_NeoCam_NET_001: before Rte_Init the external network services answer
     * NEO_E_NOT_READY (NEO_E_PARAM for a null pointer), and Rte_Init refuses a supervisor
     * table without a network port.
     * TRACE[NEOCAM-SWS-Rte-003], TRACE[SRS_NeoCam_00003], TRACE[SRS_NeoCam_00005],
     * TRACE[SRS_NeoCam_00006] */
    Rte_SupervisorPortsType incomplete = supervisor;
    incomplete.join_network = NULL_PTR;
    Neo_NetworkStatusType early;
    assert(Rte_NetworkStatus(&early) == NEO_E_NOT_READY && Rte_NetworkStatus(NULL_PTR) == NEO_E_PARAM);
    assert(Rte_NetworkJoin("Test", "test-passphrase") == NEO_E_NOT_READY);
    assert(Rte_NetworkForget() == NEO_E_NOT_READY && Rte_ForgetNetwork() == NEO_E_NOT_READY);
    assert(Rte_GetHttpPorts() == NULL_PTR);
    assert(Rte_Init(NULL_PTR, &device, &diagnostics, &supervisor) == NEO_E_PARAM);
    assert(Rte_Init(&CamHmi_HttpPorts, NULL_PTR, &diagnostics, &supervisor) == NEO_E_PARAM);
    assert(Rte_Init(&CamHmi_HttpPorts, &device, NULL_PTR, &supervisor) == NEO_E_PARAM);
    assert(Rte_Init(&CamHmi_HttpPorts, &device, &diagnostics, NULL_PTR) == NEO_E_PARAM);
    assert(Rte_Init(&CamHmi_HttpPorts, &device, &diagnostics, &incomplete) == NEO_E_PARAM);
    assert(Rte_Init(&CamHmi_HttpPorts, &device, &diagnostics, &supervisor) == NEO_OK);
    assert(CamHmi_Init() == NEO_OK);
    assert(Rte_Init(&CamHmi_HttpPorts, &device, &diagnostics, &supervisor) == NEO_E_STATE);
    const Neo_HttpPortsType *ports = Rte_GetHttpPorts();
    char text[6144];
    uint32 length;
    assert(ports->page(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "OV3660"));
    assert(strstr(text, "src=/stream"));
    assert(strstr(text, "Download 3 MP photo"));
    assert(strstr(text, "/api/profile"));
    /* TC_NeoCam_NET_002: the dashboard carries the "Wi-Fi network" section and its
     * /api/network requests, and still fits the 6144-byte page buffer of the HTTP server
     * with a margin for a long sensor name.
     * TRACE[NEOCAM-SWS-CamApp-006], TRACE[SRS_NeoCam_00003], TRACE[SRS_NeoCam_00005],
     * TRACE[SRS_NeoCam_00006] */
    assert(strstr(text, "/api/network") && strstr(text, "Wi-Fi network"));
    assert(length < 6144U - 32U);
    assert(ports->page(text, 8, &length) == NEO_E_TOO_LARGE);
    assert(ports->metrics(NULL_PTR, 0, &length) == NEO_E_PARAM);
    assert(ports->metrics(text, 2, &length) == NEO_E_TOO_LARGE);
    Neo_FrameType frame;
    assert(ports->frame(TRUE, &frame) == NEO_OK);
    assert(ports->release(frame.token) == NEO_OK);
    ports->stream_opened(); /* Time zero must be a valid first-open instant. */
    now_us = 1000000;
    assert(ports->frame(FALSE, &frame) == NEO_OK);
    ports->stream_frame(&frame, TRUE, 8000);
    assert(ports->release(frame.token) == NEO_OK);
    assert(ports->metrics(text, sizeof(text), &length) == NEO_OK);
    assert(length == strlen(text));
    assert(strstr(text, "\"captures\":1"));
    assert(strstr(text, "\"stream_frames\":1"));
    assert(strstr(text, "\"latest_capture_ms\":42"));
    assert(strstr(text, "\"stream_fps\":1.00"));
    now_us = 2000000;
    ports->stream_opened(); /* Reopening does not restart the lifetime average. */
    ports->stream_frame(&frame, FALSE, 8000);
    capture_result = NEO_E_BUSY;
    assert(ports->frame(TRUE, &frame) == NEO_E_BUSY);
    capture_result = NEO_E_IO;
    assert(ports->frame(FALSE, &frame) == NEO_E_IO);
    assert(ports->metrics(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"failures\":1"));
    assert(strstr(text, "\"stream_frames\":1"));
    assert(strstr(text, "\"stream_fps\":0.50"));
    assert(captures == releases);
    assert(ports->profile(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"performance_validated\":false"));
    assert(strstr(text, "\"id\":\"photo\""));
    assert(ports->select_profile("unknown") == NEO_E_PARAM);
    assert(ports->select_profile("photo") == NEO_E_PARAM);
    assert(ports->select_profile("balanced") == NEO_OK);
    assert(active_profile == NEO_PROFILE_BALANCED);
    capture_result = NEO_OK;
    assert(ports->stream_next(0, 100, &frame) == NEO_OK);
    assert(ports->release(frame.token) == NEO_OK);
    assert(ports->photo(&frame) == NEO_OK && frame.width == 2048 && frame.height == 1536);
    assert(ports->release(frame.token) == NEO_OK);
    assert(ports->metrics(text, sizeof(text), &length) == NEO_OK);
    assert(strstr(text, "\"photos\":1"));
    assert(strstr(text, "\"cpu_mhz\":160"));
    assert(strstr(text, "\"send_p95_us\":8000"));
    assert(captures == releases);
    test_external_network(ports);
    assert(CamHmi_Deinit() == NEO_OK);
    assert(Rte_Deinit() == NEO_OK);
    assert(Rte_Deinit() == NEO_OK);
    assert(Rte_GetHttpPorts() == NULL_PTR);
    return 0;
}
