# 인터페이스 명세서 (Interface Specification)

| 항목 | 내용 |
|---|---|
| 문서 버전 | 0.2 |
| 공유 헤더 | driver/blackbox_uapi.h (사용자 앱과 공유) |
| 단위 | 가속도 mg (1g = 1000mg), 시간 ms / ns |

## 1. 인터페이스 요약

| 경로 | 종류 | 용도 | 관련 요구사항 |
|---|---|---|---|
| `/dev/blackbox` | misc 문자 장치 | 이벤트 읽기, 명령 | FR-06, FR-07, FR-10 |
| `/sys/devices/platform/blackbox/` | sysfs 속성 | 설정, 통계, 충격 주입 | FR-08, FR-09, FR-11 |

## 2. 데이터 구조 (blackbox_uapi.h)

```c
#include <linux/types.h>
#include <linux/ioctl.h>

#define BB_PRE_SAMPLES   32
#define BB_POST_SAMPLES  32
#define BB_EVENT_SAMPLES (BB_PRE_SAMPLES + BB_POST_SAMPLES)

#define BB_TRIG_AUTO     0  /* trigger_src: 자동 감지 */
#define BB_TRIG_MANUAL   1  /* trigger_src: 수동 (ioctl TRIGGER) */

/* 샘플 1개 (6 bytes) */
struct bb_sample {
    __s16 x;    /* mg */
    __s16 y;
    __s16 z;
};

/* 이벤트 1건 */
struct bb_event {
    __u32 id;               /* 이벤트 번호 (1부터 증가) */
    __u32 trigger_src;      /* 0: 자동 감지, 1: 수동(ioctl TRIGGER) */
    __u64 timestamp_ns;     /* 충격 판단 시각 (부팅 후 ns) */
    __u32 peak_mag_sq;      /* 구간 내 최대 x²+y²+z² 의 상위값 (참고용) */
    __u32 nr_samples;       /* 유효 샘플 수 (보통 64) */
    struct bb_sample samples[BB_EVENT_SAMPLES];
    /* samples[0..31] = 충격 직전, samples[32..63] = 충격 직후 */
};

/* ioctl GET_STATUS 결과 */
struct bb_status {
    __u32 enabled;          /* 샘플링 동작 여부 */
    __u32 events_pending;   /* 아직 읽지 않은 이벤트 수 */
    __u64 samples_total;
    __u32 events_total;
    __u32 events_dropped;
    __u32 threshold_mg;
    __u32 consec_count;
    __u32 sample_period_ms;
    __u32 reserved;         /* 명시적 패딩, 항상 0 */
};
```

- `struct bb_status` 크기는 40 bytes 로 고정한다. 끝의 `reserved` 는 암묵적 패딩(4 bytes)을 명시한 것으로, 커널은 항상 0 으로 채워 복사한다 (커널 스택 메모리 노출 방지)
- 구조체 크기: `bb_sample` 6, `bb_event` 408, `bb_status` 40 bytes (드라이버에서 BUILD_BUG_ON 으로 검사)
- 사용자/커널 공유 구조체는 `__u32` 등 고정 크기 타입만 사용한다
- 샘플 값 범위: -32768 ~ 32767 mg (약 ±32g)

## 3. /dev/blackbox

### open / release
- 여러 프로세스가 동시에 열 수 있다
- 반환: 성공 0

### read
```c
ssize_t n = read(fd, &ev, sizeof(struct bb_event));
```
| 조건 | 동작 / 반환 |
|---|---|
| 읽지 않은 이벤트 있음 | 가장 오래된 이벤트 1건 복사 후 제거, `sizeof(struct bb_event)` 반환 |
| 이벤트 없음 (blocking) | 이벤트가 생길 때까지 대기 (FR-07) |
| 이벤트 없음 + `O_NONBLOCK` | `-EAGAIN` |
| 대기 중 시그널 (Ctrl+C) | `-ERESTARTSYS` (사용자에겐 EINTR) |
| `count < sizeof(struct bb_event)` | `-EINVAL` (NFR-05) |
| 사용자 버퍼 주소 오류 | `-EFAULT` |

- 한 번의 read 는 정확히 이벤트 1건만 반환한다
- 여러 프로세스가 대기 중이면 이벤트 1건은 그중 하나만 가져간다

### write
- 지원하지 않는다 (`-EINVAL`)

### ioctl
매직 넘버: `'B'`

| 명령 | 정의 | 인자 | 동작 |
|---|---|---|---|
| `BB_IOC_GET_STATUS` | `_IOR('B', 1, struct bb_status)` | 상태 구조체 포인터 | 현재 상태 복사 |
| `BB_IOC_CLEAR` | `_IO('B', 2)` | 없음 | 읽지 않은 이벤트 모두 삭제 |
| `BB_IOC_TRIGGER` | `_IO('B', 3)` | 없음 | 현재 시점을 충격으로 간주하여 이벤트 생성 (trigger_src = 1) |

| 조건 | 반환 |
|---|---|
| 성공 | 0 |
| 알 수 없는 명령 | `-ENOTTY` |
| 포인터 오류 | `-EFAULT` |
| 샘플링 중지 상태에서 TRIGGER | `-EBUSY` |

## 4. sysfs (`/sys/devices/platform/blackbox/`)

| 속성 | 권한 | 범위 | 기본값 | 설명 | 요구사항 |
|---|---|---|---|---|---|
| `enable` | rw | 0 / 1 | 1 | 샘플링 시작·정지 | FR-01 |
| `threshold_mg` | rw | 1100 ~ 16000 | 2500 | 충격 임계값 T (중력 1g 보다 커야 함) | FR-03, FR-08 |
| `consec_count` | rw | 1 ~ 10 | 3 | 연속 초과 횟수 N | FR-03, FR-08 |
| `sample_period_ms` | rw | 1 ~ 1000 | 10 | 샘플 주기 (다음 주기부터 적용) | FR-01, FR-08 |
| `samples_total` | r | - | - | 수집한 총 샘플 수 | FR-09 |
| `events_total` | r | - | - | 확정된 총 이벤트 수 | FR-09 |
| `events_dropped` | r | - | - | 로그가 가득 차 덮어쓴 이벤트 수 | FR-05, FR-09 |
| `inject_impact` | w | `"<크기mg> <샘플수>"` | - | 가상 센서에 충격 패턴 주입 (예: `"4000 5"`) | FR-11 |

- 범위 밖 값 쓰기: `-EINVAL` (값 변경 없음)
- 숫자가 아닌 입력: `-EINVAL`
- 쓰기 권한: root

## 5. 사용 예시

```bash
# 설정
echo 3000 > /sys/devices/platform/blackbox/threshold_mg
cat /sys/devices/platform/blackbox/samples_total

# 충격 주입 → 이벤트 발생
echo "4000 5" > /sys/devices/platform/blackbox/inject_impact
```

```c
int fd = open("/dev/blackbox", O_RDONLY);
struct bb_event ev;
read(fd, &ev, sizeof(ev));            /* 이벤트 올 때까지 대기 */

struct bb_status st;
ioctl(fd, BB_IOC_GET_STATUS, &st);
ioctl(fd, BB_IOC_TRIGGER);
```

## 6. 변경 이력
| 버전 | 날짜 | 변경 내용 | 사유 |
|---|---|---|---|
| 0.1 | 2026-11-29 | 초안 작성 | - |
| 0.2 | 2026-11-30 | `struct bb_status` 끝에 `__u32 reserved` 추가 (크기 40 고정), `BB_TRIG_AUTO/MANUAL` 상수 명시 | 암묵적 패딩 제거 → 커널 메모리 노출 방지·레이아웃 고정, trigger_src 값에 이름 부여 |
