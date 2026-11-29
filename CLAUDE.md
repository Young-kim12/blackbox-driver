# Claude Code 작업 규칙

## 프로젝트
리눅스 커널 블랙박스 드라이버. 타깃: aarch64, Linux 6.12.27 (QEMU virt).
설계 문서가 기준이다: docs/01-planning/, docs/02-design/

## 환경
- 빌드: `make -C driver` (크로스 컴파일, driver/Makefile)
- 결과 확인: `file driver/blackbox.ko` → ARM aarch64
- 타깃 실행은 사용자가 한다: `./scripts/run-qemu.sh 2`, 타깃에서 `bbget`

## 작업 흐름
1. main 에 직접 커밋하지 않는다. 기능마다 `feature/<이름>` 브랜치
2. 커밋 접두어: feat / fix / docs / test / debug / refactor / chore
3. 구현 후 반드시 빌드가 경고 없이 통과해야 한다
4. 빌드 통과 후 `./scripts/review.sh` 로 Gemini 리뷰를 받는다
5. 리뷰의 [심각][보통] 지적은 반영하거나, 반영하지 않는 이유를 리뷰 파일 아래에 적는다
6. 사용자에게 보고: 변경 요약, 핵심 설계 이유, 리뷰 결과 요약 (한국어)
7. review.sh 가 서버 오류(503·한도 초과)로 실패하면 사용자에게 알리고 개발은 계속 진행한다. PR 전에 다시 실행한다.

## 코딩 규칙
- docs/02-design/concurrency.md 의 공유 자원별 보호 방식과 규칙 1~5를 따른다
- interface-spec.md 의 반환값·에러코드를 그대로 지킨다
- 커널 6.12 API (platform_driver .remove 는 void)
- 커널 코딩 스타일, pr_fmt 사용

## 문서 규칙
- 설계와 다르게 구현해야 하면 먼저 사용자에게 묻고, 동의 시 해당 문서 수정 + 변경 이력 기록
- 막힌 문제·해결은 docs/03-development/dev-log.md 에 기록

## 금지
- docs/01-planning/debugging-plan.md 의 결함(D-01~06)은 사용자가 지시할 때만 의도적으로 넣는다
- 사용자가 요청하지 않은 기능 추가 금지
