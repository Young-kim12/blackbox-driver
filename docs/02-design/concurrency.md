# 동시성 설계 (Concurrency Design)

| 항목 | 내용 |
|---|---|
| 문서 버전 | 0.1 |
| 관련 요구사항 | NFR-01 (데이터 손상 없음), NFR-03 (즉시 깨움), NFR-04 (안전한 정리) |
| 전제 | SMP 2 CPU, hrtimer 콜백은 하드 인터럽트 컨텍스트 |

## 1. 실행 주체
| 주체 | 컨텍스트 | 잠들기 |
|---|---|---|
| H: hrtimer 콜백 (top half) | 하드 인터럽트 | ❌ |
| W: 이벤트 work (bottom half) | 프로세스 (kworker) | ✅ |
| R: read() | 프로세스 | ✅ |
| I: ioctl() | 프로세스 | ✅ |
| S: sysfs show/store | 프로세스 | ✅ |
| P: probe / remove | 프로세스 | ✅ |

## 2. 공유 자원과 보호 방식

| # | 자원 | 쓰는 주체 | 읽는 주체 | 보호 방식 | 이유 |
|---|---|---|---|---|---|
| 1 | 상시 링버퍼 (샘플 배열, head) | H | W, I(TRIGGER) | **spinlock `ring_lock`** — H: `spin_lock` / W·I: `spin_lock_irqsave` | 인터럽트와 공유 → irqsave 없으면 같은 CPU에서 데드락 |
| 2 | 충격 판단 상태 (연속 카운트, 남은 POST 수) | H | H | 락 없음 | H 한 곳에서만 접근 (hrtimer 콜백은 자기 자신과 동시 실행 안 됨) |
| 3 | 수동 트리거 요청 플래그 | I | H | **atomic 비트 연산** (`set_bit` / `test_and_clear_bit`) | 단순 플래그, 락 불필요 |
| 4 | 이벤트 로그 (배열, head/tail/count) | W | R, I(CLEAR, STATUS) | **mutex `log_lock`** | 모두 프로세스 컨텍스트, 잠들 수 있음 |
| 5 | 통계 (samples_total, events_total, events_dropped) | H, W | S, I | **atomic64_t / atomic_t** | 단순 카운터, 락보다 가벼움 |
| 6 | 설정값 (threshold, consec, period) | S | H | **READ_ONCE / WRITE_ONCE** | 정렬된 단일 값, 찢어진 읽기 없음. 설정값끼리 일관성은 불필요 |
| 7 | 충격 주입 상태 (크기 + 남은 샘플 수) | S | H | **spinlock `inj_lock`** — S: irqsave | 두 값이 함께 일관돼야 함 |
| 8 | 샘플링 on/off, 주기 변경 | S | - | **mutex `cfg_lock`** | sysfs 쓰기끼리 직렬화, hrtimer 시작·취소 |

## 3. 핵심 규칙

### 규칙 1 — 인터럽트와 공유하는 락은 irqsave
프로세스 컨텍스트(W, I, S)에서 #1, #7 을 잡을 때는 반드시 `spin_lock_irqsave`.
H 에서는 이미 인터럽트 컨텍스트이므로 `spin_lock`.

### 규칙 2 — spinlock 안에서는 잠들지 않는다
spinlock 보유 중 금지: `copy_to_user`, `mutex_lock`, `kmalloc(GFP_KERNEL)`, `msleep`.
→ W 는 링버퍼 구간을 **임시 버퍼로 복사 → spinlock 해제 → mutex 획득 → 로그에 저장** 순서로 처리한다.

### 규칙 3 — 락 중첩 금지
`ring_lock` 과 `log_lock` 은 동시에 잡지 않는다 (데드락 원천 차단).
불가피하게 중첩할 경우 순서: `cfg_lock` → `log_lock` → `ring_lock`.

### 규칙 4 — copy_to_user 는 락 밖에서
R 은 `log_lock` 안에서 이벤트 1건을 로컬 버퍼로 꺼낸 뒤, 락을 풀고 `copy_to_user` 한다.

### 규칙 5 — 인터럽트 컨텍스트에서 메모리 할당 금지
링버퍼, 이벤트 로그, 임시 버퍼는 probe 에서 미리 할당한다 (`GFP_KERNEL`).
H 와 W 는 할당하지 않는다.

## 4. 대기·깨움 (read 블로킹)

```
R: wait_event_interruptible(read_wq, 읽을 이벤트 수 > 0)
     → 깨어나면 log_lock 획득 후 다시 확인 (다른 reader 가 먼저 가져갔을 수 있음)
     → 비어 있으면 다시 대기

W: log_lock 안에서 이벤트 추가 → log_lock 해제 → wake_up_interruptible(read_wq)
```
- 조건(이벤트 수)을 **먼저 갱신한 뒤** 깨운다 (순서가 바뀌면 깨어난 reader 가 빈 로그를 봄 → D-03)
- O_NONBLOCK 이면 대기하지 않고 `-EAGAIN`

## 5. 정리 순서 (remove, NFR-04)

```
1. misc_deregister, sysfs 제거   → 새 요청 차단
2. 샘플링 정지: hrtimer_cancel   → 실행 중인 콜백이 끝날 때까지 대기
3. cancel_work_sync              → 예약·실행 중인 work 완료 대기
4. 버퍼 해제 (kfree)             → 더 이상 접근하는 주체 없음
```
- 순서가 바뀌면 해제된 메모리를 콜백·work 가 접근 (use-after-free → D-05)
- 장치가 열려 있으면 `.owner = THIS_MODULE` 로 rmmod 가 거부되므로 R 과의 경합은 없음

## 6. 보호 방식 선택 요약
| 방식 | 사용 자원 | 선택 이유 |
|---|---|---|
| spinlock + irqsave | 링버퍼, 충격 주입 | 인터럽트 컨텍스트와 공유 |
| mutex | 이벤트 로그, 설정 | 프로세스 컨텍스트 전용, 잠들 수 있음 |
| atomic | 통계 | 단순 카운터 |
| atomic 비트 | 수동 트리거 플래그 | 단순 플래그 |
| READ_ONCE/WRITE_ONCE | 설정값 | 단일 값의 일관된 읽기 |
| 락 없음 | 충격 판단 상태 | 단일 주체 접근 |

## 7. 변경 이력
| 버전 | 날짜 | 변경 내용 | 사유 |
|---|---|---|---|
| 0.1 | 2026-11-29 | 초안 작성 | - |
