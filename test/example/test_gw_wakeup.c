/* Exercise the gateway state machine with simulated radio, GPS and time. */
#define main production_gateway_main
#include "../../src/gateway/tk8710_gw.c"
#undef main
#include <assert.h>

static uint64_t now_us = 1000000;
static unsigned int sends, launches, queries, gps_calls, resets, hal_inits, forced_refreshes;
static unsigned int ipc_full, fail_launch, fail_reset;
static uint32_t rf_freq;
static uint8_t radio_sync;
static int upload_paused, transmitting;
static WakeupReply last_reply;
static TK8710WakeupStatus tx_status;

FILE* __real_fopen(const char* path, const char* mode);
FILE* __wrap_fopen(const char* path, const char* mode)
{
    if (strcmp(path, "/var/run/tk8710_gps_policy.tmp") == 0) return NULL;
    return __real_fopen(path, mode);
}

uint64_t __wrap_TK8710GetMonotonicTimeUs(void) { return now_us; }
int __wrap_TK8710Reset(uint8_t type) { (void)type; return TK8710_OK; }
int __wrap_TK8710GpioIrqEnable(uint8_t pin, uint8_t enable)
{ (void)pin; (void)enable; return TK8710_OK; }
int __wrap_TK8710WriteReg(uint8_t type, uint16_t addr, uint32_t value)
{ (void)type; (void)addr; (void)value; return TK8710_OK; }

TK8710HalError __wrap_TK8710HalInit(const TK8710HalInitCfg* config)
{
    const ChipConfig* chip = config->chipInitCfg;
    rf_freq = chip->rfConfig->Freq;
    ++hal_inits;
    return TK8710_HAL_OK;
}
TK8710HalError __wrap_TK8710HalCfg(const void* config)
{
    radio_sync = ((const slotCfg_t*)config)->local_sync;
    return TK8710_HAL_OK;
}
TK8710HalError __wrap_TK8710HalStart(void) { ++launches; return TK8710_HAL_OK; }
TK8710HalError __wrap_TK8710HalSendWakeup(const wakeUpParam_t* params)
{
    assert(radio_sync == TK8710_SYNC_MODE_LOCAL);
    assert(upload_paused && transmitting && params->wakeUpId == 222);
    ++sends;
    tx_status = (TK8710WakeupStatus){ .state = TK8710_WAKEUP_SENDING };
    return fail_launch ? TK8710_HAL_ERROR_START : TK8710_HAL_OK;
}
TK8710HalError __wrap_TK8710HalGetWakeupStatus(TK8710WakeupStatus* status)
{ *status = tx_status; return TK8710_HAL_OK; }
TK8710HalError __wrap_TK8710HalReset(void)
{ ++resets; return fail_reset ? TK8710_HAL_ERROR_RESET : TK8710_HAL_OK; }

int __wrap_GwGpsStartup(GwGpsManager* manager, const TK8710PpsConfig* pps_config,
    const GwGpsPolicy* policy, const volatile int* running, char* version, uint32_t size)
{
    (void)pps_config; (void)policy; (void)running; (void)version; (void)size;
    assert(!transmitting);
    ++gps_calls;
    manager->mode = GW_GPS_MODE_EXTERNAL_READY;
    return 0;
}
uint8_t __wrap_GwGpsCanConfigurePeriod(const GwGpsManager* manager)
{ return manager->mode == GW_GPS_MODE_EXTERNAL_READY; }
int __wrap_GwGpsConfigurePeriod(GwGpsManager* manager, uint32_t period)
{ (void)manager; assert(period != 0); return 0; }
int __wrap_GwGpsResetInfo(void) { return 0; }
int __wrap_TrmPpsMonitorStart(const TrmPpsConfig* config)
{ (void)config; return 0; }
int __wrap_TK8710ScanIpcServerIsRunning(void) { return 1; }

void __wrap_IpcCommSetWakeupTxActive(int active) { transmitting = active; }
void __wrap_IpcCommSetWakeupDataPaused(int paused) { upload_paused = paused; }
void __wrap_IpcCommExpectConfigRefresh(void) { ++forced_refreshes; }
int __wrap_IpcCommSendConfigRefresh(IpcCommContext* ctx)
{
    (void)ctx;
    assert(!transmitting);
    ++queries;
    if (ipc_full) {
        --ipc_full;
        return -1;
    }
    return 0;
}
int __wrap_IpcCommSendWakeupReply(IpcCommContext* ctx, const WakeupReply* reply)
{ (void)ctx; last_reply = *reply; return IPC_SMP_OK; }

int main(void)
{
    NsConfigDown_t business = {
        .freq = 477808000, .nwk_num = 1, .tdd_num = 1, .rate_num = 1,
        .rate_cfgs = {{ .rate = 3, .uplink_pkt = 2, .downlink_pkt = 2 }},
        .gps_enable = 1
    };
    WakeupRequest wakeup = {
        .msg_type = IPC_WAKEUP_REQUEST, .request_id = "wake-001",
        .freq_hz = 492300000, .mode = 3, .duration_ms = 5000, .wakeup_id = 222
    };
    g_wakeup_allowed = 1;
    g_applied_ns_valid = 1;
    g_applied_ns_config = business;
    g_ns_config_started = 1;
    g_init_state = GW_INIT_SUCCESS;
    g_hal_initialized = 1;

    HandleWakeupRequest(&wakeup);
    assert(last_reply.state == WAKEUP_ACCEPTED && sends == 1);
    assert(rf_freq == wakeup.freq_hz && gps_calls == 0 && queries == 0);
    assert(StartManagedScan(470000000, 470500000, 3) != 0);
    HandleWakeupRequest(&wakeup);
    assert(last_reply.state == WAKEUP_ACCEPTED && sends == 1);
    wakeup.freq_hz++;
    HandleWakeupRequest(&wakeup);
    assert(last_reply.error == WAKEUP_ERROR_ID_CONFLICT);
    wakeup.freq_hz--;

    tx_status = (TK8710WakeupStatus){ .state = TK8710_WAKEUP_DONE, .stopped = 1 };
    ipc_full = 1;
    PollWakeup();
    assert(queries == 1 && forced_refreshes == 1 && upload_paused && !transmitting);
    now_us += 1000000;
    PollWakeup();
    assert(queries == 2 && launches == 0);
    assert(HandleNsConfig(&business) == 0);
    assert(last_reply.state == WAKEUP_COMPLETED && last_reply.recovery == WAKEUP_RECOVERY_NS);
    assert(launches == 1 && gps_calls == 1 && radio_sync == TK8710_SYNC_MODE_EXTERNAL);
    assert(!upload_paused && rf_freq == business.freq);
    HandleWakeupRequest(&wakeup);
    assert(last_reply.state == WAKEUP_COMPLETED && sends == 1);

    strcpy(wakeup.request_id, "wake-002");
    HandleWakeupRequest(&wakeup);
    now_us += 10000000;
    fail_reset = 1;
    unsigned int inits_before = hal_inits;
    PollWakeup();
    assert(resets == 1 && hal_inits == inits_before + 1 && !transmitting);
    now_us += 29999999;
    PollWakeup();
    assert(launches == 1);
    now_us++;
    PollWakeup();
    assert(launches == 2 && gps_calls == 2 && g_wakeup_refresh_pending);
    assert(last_reply.state == WAKEUP_FAILED && last_reply.recovery == WAKEUP_RECOVERY_CACHED);
    assert(last_reply.error == WAKEUP_ERROR_STOP);

    business.gps_enable = 0;
    assert(HandleNsConfig(&business) == 0);
    assert(launches == 3 && gps_calls == 2 && radio_sync == TK8710_SYNC_MODE_LOCAL);
    assert(!g_wakeup_refresh_pending);

    strcpy(wakeup.request_id, "wake-003");
    fail_reset = 0;
    fail_launch = 1;
    HandleWakeupRequest(&wakeup);
    assert(resets == 2 && !transmitting && upload_paused);
    assert(HandleNsConfig(&business) == 0);
    assert(last_reply.state == WAKEUP_FAILED && last_reply.error == WAKEUP_ERROR_START);
    assert(last_reply.recovery == WAKEUP_RECOVERY_NS && launches == 4 && !upload_paused);
    puts("Gateway wakeup lifecycle passed");
    return 0;
}
