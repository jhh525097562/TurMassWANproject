/* Host test. Build with -ffunction-sections -fdata-sections -Wl,--gc-sections.
 * Include Tests/stubs, Mac, Mac/{Common,Mem,Parser,Security,WAN},
 * Drivers/Peripheral/Phy and Drivers/Common/tk_printf. Link Mac/Parser/mac_parser.c.
 */
#include <assert.h>
#include <stdio.h>
#include "mac_wan_sync.c"

MacInitCfg gMacInitCfg;
MacWorkInfo gMacWorkInfo;
uint32_t gTimeoutMax = 134217;
uint32_t gPrintMask;

static uint8_t broadcast[WAN_BRD_LEN];
static uint32_t slotFreq;
static unsigned failOpenForSlots;
static unsigned slotCount;
static uint64_t ticks;
static uint32_t txFreq;
static uint32_t rxFreq;
static unsigned hopDraws;
static APIRet sendResult = API_SUCCESS;

uint64_t SysTimer_GetLoadValue(void) { return ticks; }
int rand(void) { return (int)++hopDraws; }
void delay_ms(uint32_t ms) { (void)ms; }
void timer_disable(unsigned timer) { (void)timer; }
void timer_enable(unsigned timer) { (void)timer; }
void timer_init(unsigned timer, timer_init_t *cfg) { (void)timer; assert(cfg->load > 0); }
void timer_callback_register(unsigned timer, void (*callback)(void)) { (void)timer; (void)callback; }
void tk_printf(const char *fmt, ...) { (void)fmt; }

APIRet Tk86xxInit(InitCfg *cfg) { slotCount = cfg->slotNum; return API_SUCCESS; }
APIRet Tk86xxSetSlot(UINT8 start, UINT8 count, SlotCfg *cfg)
{
    if (start == 2 && count == 2) {
        txFreq = cfg[0].freq;
        rxFreq = cfg[1].freq;
        return API_SUCCESS;
    }
    assert(start == 0);
    assert(slotCount == count);
    slotFreq = cfg[0].freq;
    return API_SUCCESS;
}

APIRet Tk86xxSendData(UINT8 index, UINT8 *data, UINT16 len)
{
    assert(index == 2 && data && len);
    return sendResult;
}

APIRet Tk86xxOpenRadio(void) { return slotCount == failOpenForSlots ? API_FAILED : API_SUCCESS; }
APIRet Tk86xxCloseRadio(void) { return API_SUCCESS; }
APIRet Tk86xxGetChipInfo(ChipInfo *info) { info->slotPeriodLen = 100000; return API_SUCCESS; }
APIRet Tk86xxSetReg(UINT32 addr, UINT32 value) { (void)addr; (void)value; return API_SUCCESS; }
APIRet Tk86xxTestMode(TestMode mode, TestCfg *cfg) { (void)mode; (void)cfg; return API_SUCCESS; }
APIRet Tk86xxGetSignalQuality(SignalQuality *bcn, SignalQuality *data)
{
    *bcn = (SignalQuality){0};
    *data = (SignalQuality){0};
    return API_SUCCESS;
}

UINT16 Tk86xxRcvData(UINT8 *buf, UINT16 len, SignalQuality *quality)
{
    (void)quality;
    assert(len >= sizeof(broadcast));
    memcpy(buf, broadcast, sizeof(broadcast));
    return sizeof(broadcast);
}

void SetSignalQuality(SignalQuality *bcn, SignalQuality *brd, SignalQuality *join)
{
    (void)bcn;
    (void)brd;
    (void)join;
}

int GetRandIndex(uint8_t *flags, uint16_t len, uint16_t seed)
{
    (void)seed;
    for (unsigned i = 0; i < len; ++i) {
        if (flags[i]) {
            return i;
        }
    }
    return -1;
}

static void MakeBroadcast(uint8_t tddNum, uint8_t tddIdx, uint8_t up, uint8_t down)
{
    MacWanHeader header = {0};
    WanBrdHeader config = {0};
    header.part1.frameType = BROADCAST;
    config.tddNum = tddNum;
    config.tddIdx = tddIdx;
    config.packetNum1 = (PacketNum){.downlinkNum = down, .uplinkNum = up};
    memcpy(broadcast, &header, MAC_HEADER_LEN);
    memcpy(broadcast + MAC_HEADER_LEN, &config, sizeof(config));
}

static void SendAt(uint64_t timeUs)
{
    ticks = timeUs << 5;
    assert(MacWanSyncSendSubPkt() == MAC_SUCCESS);
    assert(txFreq == rxFreq);
}

static void TestNoAckFrequencyHold(void)
{
    gMacInitCfg.basicCfg.deviceMode = MAC_WAN_SYNC_A;
    gMacWorkInfo.slotPeriodLen = 100000;
    gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = 2;
    gMacWorkInfo.nwkStatusInfoExt.txLenMax = 39;
    gMacWorkInfo.sendDataLen = 20;
    gMacWorkInfo.sendSubPkt = (SubPkt){1, 1};
    gMacWorkInfo.sendAckReq = 0;
    sTestCtrl.mode = NORMAL_MODE;

    SendAt(100000);
    uint32_t firstHop = txFreq;
    unsigned firstDraw = hopDraws;
    SendAt(200000);
    assert(txFreq == firstHop && hopDraws == firstDraw);
    SendAt(4099999);
    assert(txFreq == firstHop);
    SendAt(4100000);
    assert(txFreq != firstHop && hopDraws == firstDraw + 1);

    // An ACK packet opens its own hop window and invalidates the old no-ACK hold.
    gMacWorkInfo.sendAckReq = 1;
    SendAt(4200000);
    uint32_t ackHop = txFreq;
    gMacWorkInfo.sendAckReq = 0;
    gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout = 250;
    SendAt(4300000);
    uint32_t overrideHop = txFreq;
    assert(overrideHop != ackHop);
    SendAt(4549999);
    assert(txFreq == overrideHop);
    SendAt(4550000);
    assert(txFreq != overrideHop);

    // The default duration can also be greater than four seconds.
    gMacWorkInfo.sendAckReq = 1;
    SendAt(4600000);
    gMacWorkInfo.sendAckReq = 0;
    gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout = 0;
    gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = 10;
    SendAt(5000000);
    uint32_t longerHop = txFreq;
    SendAt(9999999);
    assert(txFreq == longerHop);
    SendAt(10000000);
    assert(txFreq != longerHop);

    gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout = 100;
    ticks = (uint64_t)16000000 << 5;
    sendResult = API_FAILED;
    assert(MacWanSyncSendSubPkt() == MAC_FAILED);
    uint32_t failedHop = txFreq;
    sendResult = API_SUCCESS;
    SendAt(16000001);
    assert(txFreq != failedHop);

    gMacWorkInfo.sendSubPkt = (SubPkt){2, 1};
    sSendFirstLen = 10;
    sSendMiddleLen = 13;
    SendAt(16200000);
    uint32_t fragmentHop = txFreq;
    gMacWorkInfo.sendSubPkt.idx = 2;
    SendAt(16300001);
    assert(txFreq == fragmentHop);
    gMacWorkInfo.sendSubPkt = (SubPkt){1, 1};
    SendAt(16400000);
    assert(txFreq != fragmentHop);

    // The one-way broadcast test sends at a new random hop even within a hold.
    MacWanInitTest((TestCtrl){.mode = ONE_WAY_MODE});
    MacWanSendTest();
    uint32_t testHop = txFreq;
    MacWanSendTest();
    assert(txFreq != testHop);
    puts("Class A no-ACK frequency hold, timeout and one-way hopping: PASS");
}

static void TestNoAckBursts(uint64_t pauseUs, unsigned packetsOnFirstHop)
{
    const uint64_t startUs = 1000000;
    const uint32_t packetPeriodUs = 100000;
    const unsigned packetsPerBurst = 20;
    uint32_t firstHop = 0;
    uint32_t nextHop = 0;
    unsigned drawsBefore = hopDraws;

    gMacInitCfg.basicCfg.deviceMode = MAC_WAN_SYNC_A;
    gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout = 0;
    gMacWorkInfo.slotPeriodLen = packetPeriodUs;
    gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = 1;
    gMacWorkInfo.sendSubPkt = (SubPkt){1, 1};
    gMacWorkInfo.sendAckReq = 0;
    sTestCtrl.mode = NORMAL_MODE;
    sNoAckHopDeadline = 0;

    for (unsigned packet = 0; packet < packetsPerBurst; ++packet) {
        SendAt(startUs + packet * packetPeriodUs);
        if (packet == 0) {
            firstHop = txFreq;
        }
        assert(txFreq == firstHop && hopDraws == drawsBefore + 1);
    }

    uint64_t secondStartUs = startUs + (packetsPerBurst - 1) * packetPeriodUs + pauseUs;
    for (unsigned packet = 0; packet < packetsPerBurst; ++packet) {
        SendAt(secondStartUs + packet * packetPeriodUs);
        if (packet < packetsOnFirstHop) {
            assert(txFreq == firstHop && hopDraws == drawsBefore + 1);
        } else {
            if (packet == packetsOnFirstHop) {
                nextHop = txFreq;
                assert(nextHop != firstHop);
            }
            assert(txFreq == nextHop && hopDraws == drawsBefore + 2);
        }
    }
    printf("20 + %lu ms pause + 20: PASS (%u packets in the second burst reuse the first hop)\n",
           (unsigned long)(pauseUs / 1000), packetsOnFirstHop);
}

int main(void)
{
    MacStatusInfo info;
    MacStatusEvent event;
    Status status = {.slotIdx = FIXED_BRD_SLOT_INDEX, .slotIrq = RX_DONE};
    const uint32_t firstFreq = 470300000;
    const uint32_t priorFreq = 475300000;

    gMacInitCfg.basicCfg.freqCfg.num = 2;
    gMacInitCfg.basicCfg.freqCfg.list[0] = firstFreq;
    gMacInitCfg.basicCfg.freqCfg.list[1] = priorFreq;
    gMacInitCfg.basicCfg.rateMode[0] = MAC_RATE_MODE_5;
    gMacInitCfg.basicCfg.rateMode[1] = MAC_RATE_MODE_5;
    gMacWorkInfo.nwkStatusInfo.status = NWK_SUCCESS;
    gMacWorkInfo.nwkStatusInfo.bcnInfo.freq = priorFreq;
    gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = 2;
    gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx = 2;
    gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx = 0xFF;
    gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr = 0x123456;
    gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey[0] = 0x5A;
    gMacWorkInfo.frameCnt = 91;
    gMacWorkInfo.txStatus = TX_SEND;
    gMacWorkInfo.sendDataLen = 30;
    gMacWorkInfo.rcvSubPkt.num = 2;
    gMacWorkInfo.rcvSubFlag = 1;
    sSendType = SEND_DATA;

    MacWanSyncMonitorTimeout(&event, &info);
    assert(slotFreq == priorFreq);
    assert(sSendType == SEND_IDLE && gMacWorkInfo.rcvSubPkt.num == 0);
    assert(gMacWorkInfo.sendDataLen == 0 && gMacWorkInfo.rcvSubFlag == 0);
    MacWanSyncBrdTimeout(&event, &info);
    assert(slotFreq == firstFreq);

    MakeBroadcast(2, 1, 2, 3);
    MacWanSyncBrdProcess(&event, &info, &status);
    assert(gMacWorkInfo.nwkStatusInfo.status == NWK_SEARCH_BRD);
    assert(sJoinFlag == 0);
    assert(gMacWorkInfo.nwkStatusInfoExt.txLenMax == 3 * WAN_PKT_LEN - 13);
    assert(((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[6])->len == 4 * WAN_PKT_LEN);

    MakeBroadcast(2, 2, 2, 3);
    assert(MacWanSyncBrdProcess(&event, &info, &status) == 1);
    assert(event == NWK_EVENT && info.nwkStatusInfo.status == NWK_SUCCESS);
    assert(sJoinFlag == 0 && sTddIdx == 2);
    assert(gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr == 0x123456);
    assert(gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx == 2 && gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx == 0xFF);
    assert(gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey[0] == 0x5A && gMacWorkInfo.frameCnt == 91);
    puts("Secondary channel and payload changes: PASS");

    MacWanSyncMonitorTimeout(&event, &info);
    assert(slotFreq == firstFreq);
    MakeBroadcast(2, 1, 0, 1);
    failOpenForSlots = 4;
    MacWanSyncBrdProcess(&event, &info, &status);
    assert(gMacWorkInfo.nwkStatusInfo.status == NWK_SEARCH_BRD && slotCount == 2);
    failOpenForSlots = 0;
    MacWanSyncBrdProcess(&event, &info, &status);
    assert(gMacWorkInfo.nwkStatusInfo.status == NWK_SEARCH_BRD);
    MacWanSyncBrdProcess(&event, &info, &status);
    assert(info.nwkStatusInfo.status == NWK_SUCCESS);
    assert(gMacWorkInfo.nwkStatusInfoExt.txLenMax == WAN_PKT_LEN - 13);
    puts("Same channel, smaller payload and PHY retry: PASS");

    MacWanSyncMonitorTimeout(&event, &info);
    MakeBroadcast(3, 1, 1, 1);
    assert(MacWanSyncBrdProcess(&event, &info, &status) == 1);
    assert(info.nwkStatusInfo.status == NWK_JOIN && sJoinFlag == 1);
    puts("TDD count change requires join: PASS");
    TestNoAckFrequencyHold();
    TestNoAckBursts(600000, 15);
    TestNoAckBursts(4500000, 0);
    return 0;
}
