/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * blackbox_uapi.h - 사용자 공간과 공유하는 블랙박스 인터페이스
 *
 * 기준: docs/02-design/interface-spec.md
 */
#ifndef _BLACKBOX_UAPI_H
#define _BLACKBOX_UAPI_H

#include <linux/types.h>
#include <linux/ioctl.h>

#define BB_PRE_SAMPLES		32
#define BB_POST_SAMPLES		32
#define BB_EVENT_SAMPLES	(BB_PRE_SAMPLES + BB_POST_SAMPLES)

/* trigger_src 값 */
#define BB_TRIG_AUTO		0	/* 자동 감지 */
#define BB_TRIG_MANUAL		1	/* 수동 (ioctl TRIGGER) */

/* 샘플 1개 (6 bytes) */
struct bb_sample {
	__s16 x;	/* mg */
	__s16 y;
	__s16 z;
};

/* 이벤트 1건 (408 bytes) */
struct bb_event {
	__u32 id;		/* 이벤트 번호 (1부터 증가) */
	__u32 trigger_src;	/* BB_TRIG_AUTO / BB_TRIG_MANUAL */
	__u64 timestamp_ns;	/* 충격 판단 시각 (부팅 후 ns) */
	__u32 peak_mag_sq;	/* 구간 내 최대 x²+y²+z² 의 상위값 (참고용) */
	__u32 nr_samples;	/* 유효 샘플 수 (보통 64) */
	struct bb_sample samples[BB_EVENT_SAMPLES];
	/* samples[0..31] = 충격 직전, samples[32..63] = 충격 직후 */
};

/* ioctl GET_STATUS 결과 (40 bytes) */
struct bb_status {
	__u32 enabled;		/* 샘플링 동작 여부 */
	__u32 events_pending;	/* 아직 읽지 않은 이벤트 수 */
	__u64 samples_total;
	__u32 events_total;
	__u32 events_dropped;
	__u32 threshold_mg;
	__u32 consec_count;
	__u32 sample_period_ms;
	__u32 reserved;		/* 명시적 패딩, 항상 0 */
};

#define BB_IOC_MAGIC		'B'
#define BB_IOC_GET_STATUS	_IOR(BB_IOC_MAGIC, 1, struct bb_status)
#define BB_IOC_CLEAR		_IO(BB_IOC_MAGIC, 2)
#define BB_IOC_TRIGGER		_IO(BB_IOC_MAGIC, 3)

#endif /* _BLACKBOX_UAPI_H */
