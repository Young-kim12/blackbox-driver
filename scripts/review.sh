#!/bin/bash
# 현재 브랜치 변경분을 Gemini 로 리뷰 → docs/ai/reviews/<브랜치>.md
# 사용법: ./scripts/review.sh [기준브랜치, 기본 main]
# 모델: 환경변수 GEMINI_MODEL (기본 gemini-3.5-flash-lite)
set -e
cd "$(dirname "$0")/.."

# gemini CLI(Node) 기본 힙(~2GB) 초과로 OOM 종료되는 문제 방지.
# 사용자가 NODE_OPTIONS 에 힙 크기를 이미 지정했으면 그대로 둔다.
case " ${NODE_OPTIONS:-} " in
*--max-old-space-size=*) ;;
*) export NODE_OPTIONS="${NODE_OPTIONS:+$NODE_OPTIONS }--max-old-space-size=4096" ;;
esac

BASE=${1:-main}
MODEL=${GEMINI_MODEL:-gemini-3.5-flash-lite}
BRANCH=$(git rev-parse --abbrev-ref HEAD)
OUT="docs/ai/reviews/${BRANCH//\//-}.md"

if ! git rev-parse --verify --quiet "$BASE^{commit}" >/dev/null; then
    echo "기준 브랜치 없음: $BASE" >&2
    exit 1
fi
if ! git merge-base "$BASE" HEAD >/dev/null; then
    echo "공통 조상 없음: $BASE 와 HEAD" >&2
    exit 1
fi

DIFF=$(git diff "$BASE"...HEAD)
if [ -z "$DIFF" ]; then
    echo "리뷰할 변경 없음 ($BASE...HEAD)"
    exit 0
fi

PROMPT="GEMINI.md 의 역할과 docs/ai/review-checklist.md 기준으로, 표준입력의 git diff 를 리뷰하라. 필요하면 docs/ 설계 문서와 driver/ 소스를 읽어라. 체크리스트의 출력 형식으로만 한국어로 답하라."

{
    echo "# 리뷰: $BRANCH (기준 $BASE)"
    echo "- 일시: $(date '+%Y-%m-%d %H:%M')"
    echo "- 커밋: $(git rev-parse --short HEAD)"
    echo "- 모델: $MODEL"
    echo
    echo "$DIFF" | gemini -m "$MODEL" -p "$PROMPT"
} > "$OUT"

echo "리뷰 저장: $OUT"
