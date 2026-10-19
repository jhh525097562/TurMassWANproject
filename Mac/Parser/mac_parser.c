#include <stdlib.h>
#include <string.h>
#include "tk86xx_api.h"
#include "tk8620_soc.h"
#include "mac_api.h"
#include "mac_parser.h"

MacRet MacDecodeHeader(void *macHeader, uint8_t *data, uint16_t dataLen)
{
    if (dataLen >= sizeof(MacHeader)) {
        memcpy((uint8_t *)macHeader, data, sizeof(MacHeader));

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

MacRet MacDecode(MacPkt *macPkt, uint8_t *data, uint16_t dataLen)
{
    uint16_t offset = 0;

    memset(macPkt, 0, sizeof(MacPkt));
    if (dataLen >= MAC_HEADER_LEN) {
        memcpy(&macPkt->macHeader, data, MAC_HEADER_LEN);
        offset += MAC_HEADER_LEN;
        if ((macPkt->macHeader.part1.frameType < FRAME_TYPE_MAX) && (macPkt->macHeader.part2.hopCnt < macPkt->macHeader.part2.hopLimit) &&
            (macPkt->macHeader.part3.securityMode <= MAC_MIC_AES)) {
            uint16_t frameHeaderLen = 10;
            if (dataLen >= frameHeaderLen) {
                if (BROADCAST == macPkt->macHeader.part1.frameType) {
                    macPkt->frameHeader.srcAddr = *(uint32_t *)&data[offset];
                    macPkt->frameHeader.dstAddr = *(uint32_t *)&data[offset + 4];
                    offset += 8;
                } else {
                    macPkt->frameHeader.srcAddr = 0;
                    macPkt->frameHeader.dstAddr = *(uint32_t *)&data[offset];
                    offset += 4;
                }
                macPkt->frameHeader.frameCtrl = *(FrameCtrl *)&data[offset];
                macPkt->frameHeader.frameCnt  = data[offset + 1];
                offset += 2;
                if ((CONFIRM_DATA == macPkt->macHeader.part1.frameType) || (UNCONFIRM_DATA == macPkt->macHeader.part1.frameType) ||
                    (LOOPBACK_REQUEST == macPkt->macHeader.part1.frameType) || (LOOPBACK_RESPONSE == macPkt->macHeader.part1.frameType)) {
                    macPkt->frameHeader.subPkt  = *(SubPkt *)&data[offset];
                    macPkt->frameHeader.retrans = *(Retrans *)&data[offset + 1];
                    offset += 2;
                }
                if (macPkt->frameHeader.frameCtrl.fOptsNum > 0) {
                    for (int i = 0; i < macPkt->frameHeader.frameCtrl.fOptsNum; i++) {
                        if (dataLen >= offset + 3) {
                            macPkt->frameHeader.opts[i].ctrl = *(OptsCtrl *)&data[offset];
                            if ((macPkt->frameHeader.opts[i].ctrl.len > 0) && (dataLen >= offset + macPkt->frameHeader.opts[i].ctrl.len + 2)) {
                                if (((OPTS_SET_SLOT == macPkt->frameHeader.opts[i].ctrl.type) && (macPkt->frameHeader.opts[i].ctrl.len % 2 == 0) && (macPkt->frameHeader.opts[i].ctrl.len / 2 <= MAX_SLOT_NUM - 2)) ||
                                    (OPTS_SET_TXP == macPkt->frameHeader.opts[i].ctrl.type) ||
                                    ((OPTS_MASTER_CHAN_FREQ == macPkt->frameHeader.opts[i].ctrl.type) && (macPkt->frameHeader.opts[i].ctrl.len % 4 == 0)) ||
                                    ((OPTS_SLAVE_CHAN_FREQ == macPkt->frameHeader.opts[i].ctrl.type) && (macPkt->frameHeader.opts[i].ctrl.len % 4 == 0)) ||
                                    (OPTS_UP_REMAIN_TAB == macPkt->frameHeader.opts[i].ctrl.type) ||
                                    ((OPTS_WAKEUP == macPkt->frameHeader.opts[i].ctrl.type) && (macPkt->frameHeader.opts[i].ctrl.len == sizeof(OptsWakeupValue))) ||
                                    ((OPTS_TEST_MODE == macPkt->frameHeader.opts[i].ctrl.type) && (macPkt->frameHeader.opts[i].ctrl.len == sizeof(OptsTestModeValue))) ||
                                    (macPkt->frameHeader.opts[i].ctrl.type >= OPTS_MAX)) {
                                    macPkt->frameHeader.opts[i].valueOffset = offset + 2;
                                    offset += macPkt->frameHeader.opts[i].ctrl.len + 2;
                                } else {
                                    return MAC_FAILED;
                                }
                            } else {
                                return MAC_FAILED;
                            }
                        } else {
                            return MAC_FAILED;
                        }
                    }
                }
                if ((macPkt->frameHeader.subPkt.idx == macPkt->frameHeader.subPkt.num) &&
                    ((MAC_MIC == macPkt->macHeader.part3.securityMode) || (MAC_MIC_TEA == macPkt->macHeader.part3.securityMode) ||
                     (MAC_MIC_AES == macPkt->macHeader.part3.securityMode))) {
                    macPkt->mic = *(uint16_t *)&data[dataLen - 2];
                    dataLen -= 2;
                }
                if (dataLen >= offset + 2) {
                    macPkt->port       = data[offset];
                    macPkt->payload    = &data[offset + 1];
                    macPkt->payloadLen = dataLen - offset - 1;

                    return MAC_SUCCESS;
                } else if (dataLen == offset) {
                    macPkt->payloadLen = 0;

                    return MAC_SUCCESS;
                } else {
                    return MAC_FAILED;
                }
            } else {
                return MAC_FAILED;
            }
        } else {
            return MAC_FAILED;
        }
    } else {
        return MAC_FAILED;
    }
}

void MacEncodeJoin(MacJoinRequestParam *param, uint8_t *data, uint16_t *dataLen)
{
    MacJoinRequest request = {
        .macHeader.part1.version      = MAC_VERSION,
        .macHeader.part1.deviceType   = 0,
        .macHeader.part1.frameType    = JOIN_REQUEST,
        .macHeader.part2.hopCnt       = 0,
        .macHeader.part2.hopLimit     = 8,
        .macHeader.part3.rfu          = 0,
        .macHeader.part3.nwkMode      = 0,
        .macHeader.part3.addrMode     = ADDR_LONG,
        .macHeader.part3.securityMode = param->securityMode,
        .payload.capacity.rfu         = 0,
        .payload.capacity.resNum      = param->resNum,
        .payload.capacity.joinType    = param->joinType,
        .payload.deviceNonce[0]       = param->deviceNonce[0],
        .payload.deviceNonce[1]       = param->deviceNonce[1],
    };
    memcpy(request.payload.deviceEUI, param->deviceEUI, sizeof(request.payload.deviceEUI));
    *dataLen = sizeof(request.macHeader) + sizeof(request.payload);
    memcpy(data, (uint8_t *)&request, *dataLen);
}

MacRet MacDecodeJoinPayload(JoinAcceptPayload *joinAcceptPayload, uint8_t *data, uint16_t dataLen)
{
    uint16_t offset = 1;

    joinAcceptPayload->result = *(JoinResult *)data;
    if (dataLen >= 1 + joinAcceptPayload->result.resNum * 2 + sizeof(joinAcceptPayload->deviceEUI) +
                       sizeof(joinAcceptPayload->gatewayId) + sizeof(joinAcceptPayload->joinNonce) +
                       sizeof(joinAcceptPayload->nwkId) + sizeof(joinAcceptPayload->nwkAddr)) {
        memcpy(joinAcceptPayload->upIdx, &data[offset], joinAcceptPayload->result.resNum);
        offset += joinAcceptPayload->result.resNum;
        memcpy(joinAcceptPayload->downIdx, &data[offset], joinAcceptPayload->result.resNum);
        offset += joinAcceptPayload->result.resNum;
        memcpy(joinAcceptPayload->deviceEUI, &data[offset], sizeof(joinAcceptPayload->deviceEUI));
        offset += sizeof(joinAcceptPayload->deviceEUI);
        memcpy(joinAcceptPayload->gatewayId, &data[offset], sizeof(joinAcceptPayload->gatewayId));
        offset += sizeof(joinAcceptPayload->gatewayId);
        memcpy(joinAcceptPayload->joinNonce, &data[offset], sizeof(joinAcceptPayload->joinNonce));
        offset += sizeof(joinAcceptPayload->joinNonce);
        memcpy((uint8_t *)&joinAcceptPayload->nwkId, &data[offset], sizeof(joinAcceptPayload->nwkId));
        offset += sizeof(joinAcceptPayload->nwkId);
        memcpy((uint8_t *)&joinAcceptPayload->nwkAddr, &data[offset], sizeof(joinAcceptPayload->nwkAddr));
        offset += sizeof(joinAcceptPayload->nwkAddr);
        if (dataLen >= offset + sizeof(OptsWakeupValue)) {
            joinAcceptPayload->wORCfg.mode   = ((OptsWakeupValue *)&data[offset])->ctrl.mode;
            joinAcceptPayload->wORCfg.id     = ((OptsWakeupValue *)&data[offset])->ctrl.id;
            joinAcceptPayload->wORCfg.freq   = ((OptsWakeupValue *)&data[offset])->freq;
            joinAcceptPayload->wORCfg.period = ((OptsWakeupValue *)&data[offset])->period;
        }

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

void MacEncodeDisassociation(MacDisassociationParam *param, uint8_t *data, uint16_t *dataLen)
{
    MacDisassociation request = {
        .macHeader.part1.version      = MAC_VERSION,
        .macHeader.part1.deviceType   = 0,
        .macHeader.part1.frameType    = DISASSOCIATION,
        .macHeader.part2.hopCnt       = 0,
        .macHeader.part2.hopLimit     = 8,
        .macHeader.part3.rfu          = 0,
        .macHeader.part3.nwkMode      = 0,
        .macHeader.part3.addrMode     = ADDR_LONG,
        .macHeader.part3.securityMode = param->securityMode,
        .payload.status.leaveMode     = param->leaveMode,
    };
    memcpy(request.payload.deviceEUI, param->deviceEUI, sizeof(request.payload.deviceEUI));
    *dataLen = sizeof(request.macHeader) + sizeof(request.payload);
    memcpy(data, (uint8_t *)&request, *dataLen);
}

MacRet MacDecodeDisassociationPayload(DisassociationPayload *disassociationPayload, uint16_t *nwkId, uint16_t *nwkAddr, uint8_t *data, uint16_t dataLen)
{
    if (dataLen >= sizeof(DisassociationPayload)) {
        memcpy(disassociationPayload, data, sizeof(DisassociationPayload));
        if (dataLen >= sizeof(DisassociationPayload) + 4) {
            memcpy((uint8_t *)nwkId, &data[sizeof(DisassociationPayload)], 2);
            memcpy((uint8_t *)nwkAddr, &data[sizeof(DisassociationPayload) + 2], 2);
        }

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

void MacEncodeData(MacDataRequestParam *param, uint8_t *data, uint16_t *dataLen)
{
    MacHeader macHeader = {
        .part1.version      = MAC_VERSION,
        .part1.deviceType   = 0,
        .part1.frameType    = param->frameType,
        .part2.hopCnt       = 0,
        .part2.hopLimit     = 8,
        .part3.rfu          = 0,
        .part3.nwkMode      = 0,
        .part3.addrMode     = param->addrMode,
        .part3.securityMode = param->securityMode,
    };
    FrameCtrl frameCtrl = {.rfu = 0, .fOptsNum = 0, .ack = param->ack};

    memcpy(data, (uint8_t *)&macHeader, sizeof(MacHeader));
    *dataLen                     = sizeof(MacHeader);
    *(uint32_t *)&data[*dataLen] = param->srcAddr;
    *dataLen += 4;
    *(FrameCtrl *)&data[*dataLen] = frameCtrl;
    *dataLen += 1;
    data[*dataLen] = param->frameCnt;
    *dataLen += 1;
    if (param->frameType != BROADCAST) {
        *(SubPkt *)&data[*dataLen] = param->subPkt;
        *dataLen += 1;
        *(Retrans *)&data[*dataLen] = param->retrans;
        *dataLen += 1;
    }
    if (param->payloadLen > 0) {
        data[*dataLen] = param->port;
        *dataLen += 1;
        memcpy(&data[*dataLen], param->payload, param->payloadLen);
        *dataLen += param->payloadLen;
    }
}

void MacEncodeTestData(uint8_t ackFlag, AddrMode addrMode, uint32_t srcAddr, uint8_t frameCnt, uint32_t sendNum, uint32_t rcvNum, uint8_t testCnt, uint16_t payloadLen, uint8_t *data, uint16_t *dataLen)
{
    MacHeader macHeader = {
        .part1.version      = MAC_VERSION,
        .part1.deviceType   = 0,
        .part1.frameType    = ackFlag ? CONFIRM_DATA : UNCONFIRM_DATA,
        .part2.hopCnt       = 0,
        .part2.hopLimit     = 8,
        .part3.rfu          = 0,
        .part3.nwkMode      = 0,
        .part3.addrMode     = addrMode,
        .part3.securityMode = MAC_SECURITY_NONE,
    };
    FrameCtrl frameCtrl = {.rfu = 0, .fOptsNum = 0, .ack = 0};

    memcpy(data, (uint8_t *)&macHeader, sizeof(MacHeader));
    *dataLen                     = sizeof(MacHeader);
    *(uint32_t *)&data[*dataLen] = srcAddr;
    *dataLen += 4;
    *(FrameCtrl *)&data[*dataLen] = frameCtrl;
    *dataLen += 1;
    data[*dataLen] = frameCnt;
    *dataLen += 1;
    ((SubPkt *)&data[*dataLen])->num = 1;
    ((SubPkt *)&data[*dataLen])->idx = 1;
    *dataLen += 1;
    data[*dataLen] = 0; // Retrans
    *dataLen += 1;
    data[*dataLen] = 0; // Port
    *dataLen += 1;
    data[*dataLen]     = (sendNum >> 24) & 0xFF;
    data[*dataLen + 1] = (sendNum >> 16) & 0xFF;
    data[*dataLen + 2] = (sendNum >> 8) & 0xFF;
    data[*dataLen + 3] = sendNum & 0xFF;
    data[*dataLen + 4] = testCnt;
    if (ackFlag) {
        data[*dataLen + 5] = (rcvNum >> 24) & 0xFF;
        data[*dataLen + 6] = (rcvNum >> 16) & 0xFF;
        data[*dataLen + 7] = (rcvNum >> 8) & 0xFF;
        data[*dataLen + 8] = rcvNum & 0xFF;
        *dataLen += 9;
        payloadLen -= 9;
    } else {
        *dataLen += 5;
        payloadLen -= 5;
    }

    for (int i = 0; i < payloadLen / 4; i++) {
        *((uint32_t *)(&data[*dataLen])) = rand();
        *dataLen += 4;
    }
    for (int i = 0; i < payloadLen % 4; i++) {
        data[*dataLen] = rand() & 0xFF;
        *dataLen += 1;
    }
}

void MacWanDecodeBrdHeader(WanBrdHeader *brdHeader, uint8_t *data)
{
    brdHeader->tddNum         = data[0];
    brdHeader->tddIdx         = data[1];
    brdHeader->freqNum        = data[2];
    brdHeader->accessCtrl     = *(AccessCtrl *)&data[3];
    brdHeader->rateCtrl.part1 = *(RateModePart *)&data[4];
    brdHeader->rateCtrl.part2 = *(RateModePart *)&data[5];
    brdHeader->packetNum1     = *(PacketNum *)&data[6];
    brdHeader->packetNum2     = *(PacketNum *)&data[7];
    brdHeader->packetNum3     = *(PacketNum *)&data[8];
    brdHeader->packetNum4     = *(PacketNum *)&data[9];
    brdHeader->testCtrl       = *(TestCtrl *)&data[10];
    brdHeader->rfu1           = data[11];
    brdHeader->rfu2           = data[12];
}

void MacWanEncodeJoin(MacJoinRequestParam *param, uint8_t *data, uint16_t *dataLen)
{
    MacWanJoinRequest request = {
        .macHeader.part1.version      = MAC_WAN_VERSION,
        .macHeader.part1.deviceType   = 0,
        .macHeader.part1.frameType    = JOIN_REQUEST,
        .macHeader.part2.hopCnt       = 0,
        .macHeader.part2.hopLimit     = 3,
        .macHeader.part2.qosTtl       = 0,
        .macHeader.part2.qosPri       = 0,
        .macHeader.part3.rfu          = 0,
        .macHeader.part3.powerCtrl    = 0,
        .macHeader.part3.nwkMode      = 1,
        .macHeader.part3.addrMode     = ADDR_LONG,
        .macHeader.part3.securityMode = param->securityMode,
        .payload.capacity.rfu         = 0,
        .payload.capacity.resNum      = param->resNum,
        .payload.capacity.joinType    = param->joinType,
        .payload.deviceNonce[0]       = param->deviceNonce[0],
        .payload.deviceNonce[1]       = param->deviceNonce[1],
        .payload.power.rfu            = 0,
        .payload.power.powerClass     = 0,
    };
    memcpy(request.payload.deviceEUI, param->deviceEUI, sizeof(request.payload.deviceEUI));
    *dataLen = sizeof(request.macHeader) + sizeof(request.payload);
    memcpy(data, (uint8_t *)&request, *dataLen);
}

MacRet MacWanDecodeJoinPayload(WanJoinAcceptPayload *joinAcceptPayload, uint8_t *data, uint16_t dataLen)
{
    if (dataLen >= sizeof(WanJoinAcceptPayload)) {
        joinAcceptPayload->result = *(JoinResult *)data;
        memcpy(joinAcceptPayload->deviceEUI, &data[1], sizeof(joinAcceptPayload->deviceEUI));
        memcpy(joinAcceptPayload->joinNonce, &data[9], sizeof(joinAcceptPayload->joinNonce));
        joinAcceptPayload->nwkId = data[12];
        memcpy(joinAcceptPayload->nwkAddr, &data[13], sizeof(joinAcceptPayload->nwkAddr));
        joinAcceptPayload->resCfg.tddNum         = data[16];
        joinAcceptPayload->resCfg.uplinkTddIdx   = data[17];
        joinAcceptPayload->resCfg.downlinkTddIdx = data[18];
        joinAcceptPayload->resCfg.freqIdx        = data[19];
        joinAcceptPayload->resCfg.resCtrl        = *(ResCtrl *)&data[20];
        joinAcceptPayload->resCfg.resRate        = *(ResRate *)&data[21];
        joinAcceptPayload->resCfg.rfu            = data[22];

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

MacRet MacWanDecode(MacWanPkt *macPkt, uint8_t *data, uint16_t dataLen)
{
    uint16_t offset = 0;

    memcpy(&macPkt->macHeader, data, MAC_HEADER_LEN);
    offset += MAC_HEADER_LEN;
    macPkt->frameHeader.addr = (((uint32_t)data[offset]) << 24) + data[offset + 1] + (((uint32_t)data[offset + 2]) << 8) + (((uint32_t)data[offset + 3]) << 16);
    offset += 4;
    macPkt->frameHeader.frameCtrl = *(WanFrameCtrl *)&data[offset];
    macPkt->frameHeader.frameCnt  = data[offset + 1];
    offset += 2;
    if (macPkt->frameHeader.frameCtrl.subPktFlag) {
        macPkt->frameHeader.subPkt = *(SubPkt *)&data[offset];
        offset++;
    } else {
        macPkt->frameHeader.subPkt.idx = 1;
        macPkt->frameHeader.subPkt.num = 1;
    }
    if (macPkt->frameHeader.frameCtrl.retransFlag) {
        macPkt->frameHeader.retrans = *(Retrans *)&data[offset];
        offset++;
    } else {
        macPkt->frameHeader.retrans.idx = 0;
        macPkt->frameHeader.retrans.num = 1;
    }
    macPkt->frameHeader.sendCtrl = *(SendCtrl *)&data[offset];
    offset++;
    if (1 == macPkt->frameHeader.subPkt.idx) {
        macPkt->port       = data[offset];
        macPkt->payloadLen = *(uint16_t *)&data[offset + 1];
        offset += 3;
    }
    macPkt->payload   = &data[offset];
    macPkt->subPktLen = dataLen - offset;

    return MAC_SUCCESS;
}

void MacWanEncodeDisassociation(MacDisassociationParam *param, uint8_t *data, uint16_t *dataLen)
{
    MacWanDisassociation request = {
        .macHeader.part1.version      = MAC_WAN_VERSION,
        .macHeader.part1.deviceType   = 0,
        .macHeader.part1.frameType    = DISASSOCIATION,
        .macHeader.part2.hopCnt       = 0,
        .macHeader.part2.hopLimit     = 3,
        .macHeader.part2.qosTtl       = 0,
        .macHeader.part2.qosPri       = 0,
        .macHeader.part3.rfu          = 0,
        .macHeader.part3.powerCtrl    = 0,
        .macHeader.part3.nwkMode      = 1,
        .macHeader.part3.addrMode     = ADDR_LONG,
        .macHeader.part3.securityMode = param->securityMode,
        .payload.status.leaveMode     = param->leaveMode,
    };
    memcpy(request.payload.deviceEUI, param->deviceEUI, sizeof(request.payload.deviceEUI));
    *dataLen = sizeof(request.macHeader) + sizeof(request.payload);
    memcpy(data, (uint8_t *)&request, *dataLen);
}

void MacWanEncodeData(MacDataRequestParam *param, uint8_t *data, uint16_t *dataLen, SendCtrl sendCtrl, uint16_t sendFirstLen, uint16_t sendMiddleLen)
{
    MacWanHeader macHeader = {
        .part1.version      = MAC_WAN_VERSION,
        .part1.deviceType   = 0,
        .part1.frameType    = param->frameType,
        .part2.hopCnt       = 0,
        .part2.hopLimit     = 3,
        .part2.qosTtl       = 0,
        .part2.qosPri       = 0,
        .part3.rfu          = 0,
        .part3.powerCtrl    = 0,
        .part3.nwkMode      = 1,
        .part3.addrMode     = param->addrMode,
        .part3.securityMode = param->securityMode,
    };
    WanFrameCtrl frameCtrl     = {.rfu = 0, .subPktFlag = (param->subPkt.num > 1), .retransFlag = 0, .fOptsNum = 0, .ack = param->ack};
    uint16_t     payloadMicLen = (param->securityMode % 2) ? (param->payloadLen + 2) : param->payloadLen;

    memcpy(data, (uint8_t *)&macHeader, sizeof(MacWanHeader));
    *dataLen           = sizeof(MacWanHeader);
    data[*dataLen]     = (param->srcAddr >> 24) & 0xFF;
    data[*dataLen + 1] = param->srcAddr & 0xFF;
    data[*dataLen + 2] = (param->srcAddr >> 8) & 0xFF;
    data[*dataLen + 3] = (param->srcAddr >> 16) & 0xFF;
    *dataLen += 4;
    *(WanFrameCtrl *)&data[*dataLen] = frameCtrl;
    *dataLen += 1;
    data[*dataLen] = param->frameCnt;
    *dataLen += 1;
    if (param->subPkt.num > 1) {
        *(SubPkt *)&data[*dataLen] = param->subPkt;
        *dataLen += 1;
    }
    *(SendCtrl *)&data[*dataLen] = sendCtrl;
    *dataLen += 1;

    if (param->payload != NULL) {
        if (1 == param->subPkt.idx) {
            data[*dataLen] = param->port;
            *dataLen += 1;
            *(uint16_t *)&data[*dataLen] = param->payloadLen;
            *dataLen += 2;
            if (param->subPkt.num > 1) {
                memcpy(&data[*dataLen], param->payload, sendFirstLen);
                *dataLen += sendFirstLen;
            } else {
                memcpy(&data[*dataLen], param->payload, payloadMicLen);
                *dataLen += payloadMicLen;
            }
        } else if (param->subPkt.idx < param->subPkt.num) {
            memcpy(&data[*dataLen], &param->payload[sendFirstLen + (param->subPkt.idx - 2) * sendMiddleLen], sendMiddleLen);
            *dataLen += sendMiddleLen;
        } else {
            uint16_t remain = payloadMicLen - sendFirstLen - (param->subPkt.idx - 2) * sendMiddleLen;
            memcpy(&data[*dataLen], &param->payload[sendFirstLen + (param->subPkt.idx - 2) * sendMiddleLen], remain);
            *dataLen += remain;
        }
    }
}
