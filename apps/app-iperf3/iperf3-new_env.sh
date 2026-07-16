#!/bin/bash
set -x

KERNEL="./build/app-iperf3_qemu-arm64"
SMP=1
MEM=8192
ARGS="-s -4"

# 如果系統標準的 qemu-system-aarch64 還是報錯，請把這裡改成：
QEMU="/tmp2/vsock-net/qemu/build/qemu-system-aarch64"
# QEMU="qemu-system-aarch64"

$QEMU \
    -nographic \
    -machine virt \
    -cpu host \
    -smp $SMP \
    -m $MEM \
    -enable-kvm \
    -kernel $KERNEL \
    -append "-- ${ARGS}" \
    -device vhost-vsock-pci,guest-cid=3,indirect_desc=off
