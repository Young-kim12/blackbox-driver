#!/bin/bash
# 사용법: ./scripts/run-qemu.sh [CPU개수]   (기본 1, 레이스 테스트 땐 2 이상)
source "$(dirname "$0")/env.sh"
SMP=${1:-1}

qemu-system-aarch64 \
    -M virt -cpu cortex-a53 -smp "$SMP" -m 128M \
    -nographic \
    -kernel "$IMAGES/Image" \
    -append "rootwait root=/dev/vda console=ttyAMA0" \
    -drive file="$IMAGES/rootfs.ext4",if=none,format=raw,id=hd0 \
    -device virtio-blk-device,drive=hd0 \
    -netdev user,id=eth0 \
    -device virtio-net-device,netdev=eth0
