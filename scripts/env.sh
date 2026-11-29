#!/bin/bash
# 빌드 환경 경로 (Buildroot 위치가 바뀌면 여기만 수정)
export BR_DIR="$HOME/buildroot"
export KDIR="$BR_DIR/output/build/linux-6.12.27"
export CROSS_COMPILE="$BR_DIR/output/host/bin/aarch64-buildroot-linux-gnu-"
export ARCH=arm64
export IMAGES="$BR_DIR/output/images"
