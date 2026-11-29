# 개발 일지 (Dev Log)

개발 중 막힌 문제, 원인, 해결, 내린 결정을 기록한다.

---

## 2026-11-29 · 타깃 커널 디버깅 설정

### 문제 1: menuconfig 실행 불가
- 증상: `Your display is too small to run Menuconfig!`
- 원인: 터미널 크기 부족 (최소 19x80)
- 결정: 수동 설정 대신 **설정 조각(fragment) 파일**로 관리
  - 이유: 설정 내역이 파일로 남아 재현·리뷰 가능
  - 파일: `configs/linux-debug.config`

### 문제 2: CONFIG_DEBUG_KMEMLEAK=y 가 반영되지 않음
- 증상: fragment에 넣었으나 커널 .config 에 `CONFIG_DEBUG_KMEMLEAK` 없음
- 진단: menuconfig `/` 검색 → `Depends on: DEBUG_KERNEL [=n]`
- 원인: 상위 옵션 DEBUG_KERNEL 이 꺼져 있으면 하위 옵션은 경고 없이 무시됨
- 해결: fragment에 `CONFIG_DEBUG_KERNEL=y` 추가 후 `make linux-reconfigure`
- 교훈: 설정 후 반드시 .config 를 grep 하여 실제 반영 여부 확인

### 문제 3: 타깃에서 /sys/kernel/debug, tracing 이 비어 있음
- 원인: Buildroot 최소 rootfs 는 debugfs/tracefs 를 자동 마운트하지 않음
- 임시 해결: `mount -t debugfs none /sys/kernel/debug`, `mount -t tracefs none /sys/kernel/tracing`
- 후속: rootfs overlay 로 자동 마운트 설정 예정 (3단계)

### 확인 결과
- kmemleak: `/sys/kernel/debug/kmemleak` 존재, 부팅 시 스캔 스레드 시작
- ftrace: available_tracers = `function_graph function nop`
