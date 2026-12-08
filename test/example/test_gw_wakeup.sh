#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

# Run after sourcing the RK3506 SDK environment. Optionally reuse a build.
if [ "$#" -eq 0 ]; then
    export TK8710_BUILD_DIR
    TK8710_BUILD_DIR=$(mktemp -d /tmp/tk8710-wakeup.XXXXXX)
    bash cmake/build_rk3506.sh tk8710_gw
else
    TK8710_BUILD_DIR=$1
fi

cc=arm-buildroot-linux-gnueabihf-gcc
wrap=()
for symbol in fopen TK8710GetMonotonicTimeUs TK8710Reset TK8710GpioIrqEnable \
    TK8710WriteReg TK8710HalInit TK8710HalCfg TK8710HalStart TK8710HalSendWakeup \
    TK8710HalGetWakeupStatus TK8710HalReset GwGpsStartup GwGpsCanConfigurePeriod \
    GwGpsConfigurePeriod GwGpsResetInfo TrmPpsMonitorStart TK8710ScanIpcServerIsRunning \
    IpcCommSetWakeupTxActive IpcCommSetWakeupDataPaused IpcCommExpectConfigRefresh \
    IpcCommSendConfigRefresh IpcCommSendWakeupReply; do
    wrap+=("-Wl,--wrap=$symbol")
done

"$cc" -Wall -Wextra -Werror -Wno-unused-parameter -O2 -DPLATFORM_RK3506 \
    -Isrc/gateway -Itest/example -Iinc -Iinc/driver -Iinc/trm -Iinc/phy -Iport -Iport/rk3506 \
    test/example/test_gw_wakeup.c src/gateway/tk8710_gw_status.c src/gateway/tk8710_gw_gps.c \
    "$TK8710_BUILD_DIR/trm_tx_validator.o" "$TK8710_BUILD_DIR/tk8710_ipc_comm.o" \
    -L"$TK8710_BUILD_DIR" -ltk8710_hal_complete -Llib -lipc_smp -Wl,-rpath,./lib \
    -lpthread -lgpiod -lm "${wrap[@]}" -o "$TK8710_BUILD_DIR/test_gw_wakeup"

qemu-arm-static -L "$("$cc" --print-sysroot)" "$TK8710_BUILD_DIR/test_gw_wakeup"
