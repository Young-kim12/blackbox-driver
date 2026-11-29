#!/bin/bash
# driver/ 폴더를 HTTP로 공유 → QEMU 안에서: wget http://10.0.2.2:8000/xxx.ko
cd "$(dirname "$0")/../driver" && python3 -m http.server 8000
