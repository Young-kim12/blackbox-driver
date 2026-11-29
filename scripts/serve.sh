#!/bin/bash
# 레포 루트를 HTTP로 공유 → 타깃에서 bbget 실행
cd "$(dirname "$0")/.." && python3 -m http.server 8000
