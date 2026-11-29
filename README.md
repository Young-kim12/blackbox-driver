# blackbox-driver

차량 블랙박스(이벤트 레코더)용 리눅스 디바이스 드라이버 포트폴리오 프로젝트.
QEMU 환경에서 가상 센서 이벤트를 인터럽트로 수신하고, 커널 링버퍼에 저장하여
userspace에 제공한다. 기획부터 안정화까지 개발 프로세스 전 과정을 문서로 남긴다.

> 진행 중 (현재 단계: 3. 개발)

## 개발 프로세스

| 단계 | 문서 | 상태 |
|---|---|---|
| 1. 기획 | [docs/01-planning](docs/01-planning) | ⬜ |
| 2. 디자인 | [docs/02-design](docs/02-design) | ⬜ |
| 3. 개발 | [docs/03-development](docs/03-development) | ⬜ |
| 4. 테스트 | [docs/04-test](docs/04-test) | ⬜ |
| 5. 디버깅 | [docs/05-debugging](docs/05-debugging) | ⬜ |
| 6. 배포 | [docs/06-deploy](docs/06-deploy) | ⬜ |
| 7. 안정화 | [docs/07-stabilization](docs/07-stabilization) | ⬜ |
| 8. 회고 | [docs/08-retrospective](docs/08-retrospective) | ⬜ |

## 저장소 구조

```
docs/      단계별 문서 (번호 = 진행 순서)
driver/    커널 모듈 소스
app/       userspace 테스트 앱
scripts/   QEMU 실행·테스트 스크립트
configs/   타깃 커널 설정 조각, Buildroot defconfig
```

## 작업 규칙

### 커밋 메시지
| 접두어 | 용도 |
|---|---|
| `docs:` | 문서 추가·수정 |
| `feat:` | 기능 구현 |
| `fix:` | 버그 수정 |
| `test:` | 테스트 추가 |
| `debug:` | 디버깅 분석 기록 |
| `refactor:` | 동작 변화 없는 정리 |
| `chore:` | 설정·구조 작업 |

### 브랜치
- `main` : 항상 빌드·동작하는 상태
- `feature/<기능>` : 기능 개발
- `fix/<사례>` : 버그 수정·디버깅 사례

모든 변경은 브랜치 → Pull Request → main 병합으로 기록한다.

### 단계 태그
`v0.1-planning` → `v0.2-design` → `v0.3-dev` → `v0.4-test`
→ `v0.5-debug` → `v1.0-release` → `v1.1-stable`

## 환경
- Host: Ubuntu 24.04
- Target: QEMU aarch64 virt (Cortex-A53) → 추후 Raspberry Pi 4B
- Target Kernel: Linux 6.12.27
- Toolchain: aarch64-buildroot-linux-gnu-gcc 13.4.0
- Build System: Buildroot 2025.02.x (qemu_aarch64_virt_defconfig)

## 빠른 시작
```
./scripts/run-qemu.sh 2     # ARM 타깃 부팅 (CPU 2개)
./scripts/serve.sh          # driver/ 공유 (QEMU에서 wget http://10.0.2.2:8000/)
```
