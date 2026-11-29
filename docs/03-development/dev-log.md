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

---

## 2026-11-30 · 3-1 드라이버 골격 + blackbox_uapi.h

### 결정
- `driver/Makefile` 기본값을 Buildroot 크로스 빌드로 고정 (`BR_DIR`, `KDIR`, `CROSS` 는 `?=` 로 덮어쓰기 가능)
  - 이유: `make -C driver` 한 번으로 ARM 빌드, env.sh source 를 잊어 호스트용으로 빌드되는 실수 방지
- `struct bb_status` 끝에 `__u32 reserved` 추가 (interface-spec v0.2)
  - 이유: `__u64` 정렬로 생기는 끝 4 bytes 암묵적 패딩이 copy_to_user 시 커널 스택 내용을 노출할 수 있음. 명시하면 0 초기화가 확실하고 32/64비트 간 레이아웃이 같음
- uapi 구조체 크기는 `BUILD_BUG_ON` (커널) 으로 고정: 6 / 408 / 40
- `platform_device_register_simple(..., PLATFORM_DEVID_NONE, ...)` → sysfs 경로가 명세대로 `/sys/devices/platform/blackbox/`
- 내부 헤더 `blackbox.h` 추가 (architecture v0.2)

### 확인 결과
- `make -C driver W=1`: 경고 0, `blackbox.ko` = ARM aarch64, vermagic 6.12.27
- uapi 헤더를 호스트 gcc · aarch64 gcc 로 유저공간 컴파일 (`-Wall -Wextra -Werror`, `_Static_assert` 크기 검사) 통과
- 막힌 문제 없음

### 문제: review.sh 실행 시 Gemini CLI 가 OOM 으로 종료
- 증상: `FATAL ERROR: ... JavaScript heap out of memory` (약 1.9GB 에서 abort, exit 134)
- 원인: gemini CLI(Node) 기본 힙 한도 초과. 서버 오류(503·한도)가 아닌 클라이언트 측 문제
- 해결: `NODE_OPTIONS=--max-old-space-size=4096 ./scripts/review.sh` 로 재실행 → 정상 완료

### 결정: platform_driver 에 `.driver.suppress_bind_attrs = true`
- 문제: `/sys/bus/platform/drivers/blackbox/unbind` 로 remove 가 호출되면 bb_dev 가 해제되지만, 이미 열려 있는 파일은 남아 있어 이후 release(및 다른 fops)에서 해제된 bb_dev 에 접근 가능 (use-after-free)
- 해결: bind/unbind sysfs 속성을 만들지 않도록 `suppress_bind_attrs = true` 설정. remove 는 모듈 언로드 경로로만 불리고, 이때는 열린 파일이 모듈 참조(fops owner)를 잡고 있어 rmmod 가 거부됨
