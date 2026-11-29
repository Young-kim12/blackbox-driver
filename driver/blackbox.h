/* SPDX-License-Identifier: GPL-2.0 */
/*
 * blackbox.h - 모듈 내부 공용 헤더 (장치 구조체, 계층 간 함수 원형)
 */
#ifndef _BLACKBOX_H
#define _BLACKBOX_H

#include <linux/miscdevice.h>
#include <linux/platform_device.h>

struct bb_dev {
	struct platform_device *pdev;
	struct miscdevice misc;
	/* 이후: 링버퍼, 이벤트 로그, 락, 통계 ... */
};

/* 계층 3: 인터페이스 (bb_iface.c) */
int bb_iface_init(struct bb_dev *bb);
void bb_iface_exit(struct bb_dev *bb);

#endif /* _BLACKBOX_H */
