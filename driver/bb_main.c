// SPDX-License-Identifier: GPL-2.0
/*
 * bb_main.c - platform_driver 등록, probe/remove 에서 각 계층 초기화·정리
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/build_bug.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#include "blackbox.h"
#include "blackbox_uapi.h"

#define BB_DRV_NAME "blackbox"

static struct platform_device *bb_pdev;

static int bb_probe(struct platform_device *pdev)
{
	struct bb_dev *bb;
	int ret;

	bb = devm_kzalloc(&pdev->dev, sizeof(*bb), GFP_KERNEL);
	if (!bb)
		return -ENOMEM;

	bb->pdev = pdev;
	platform_set_drvdata(pdev, bb);

	ret = bb_iface_init(bb);
	if (ret)
		return ret;

	dev_info(&pdev->dev, "probed\n");
	return 0;
}

static void bb_remove(struct platform_device *pdev)
{
	struct bb_dev *bb = platform_get_drvdata(pdev);

	/* concurrency.md §5 정리 순서 */
	/* 1. misc_deregister, sysfs 제거 → 새 요청 차단 */
	bb_iface_exit(bb);
	/* 2. 샘플링 정지: hrtimer_cancel (vaccel 구현 시) */
	/* 3. cancel_work_sync (core 구현 시) */
	/* 4. 버퍼 해제 (core 구현 시), bb_dev 는 devm 이 해제 */

	dev_info(&pdev->dev, "removed\n");
}

static struct platform_driver bb_driver = {
	.probe	= bb_probe,
	.remove	= bb_remove,
	.driver	= {
		.name = BB_DRV_NAME,
		/* sysfs unbind 로 remove 가 불리면 열린 파일의 release 가 해제된 bb_dev 에 접근 */
		.suppress_bind_attrs = true,
	},
};

static int __init bb_init(void)
{
	int ret;

	/* uapi 구조체 크기 고정 (interface-spec.md §2) */
	BUILD_BUG_ON(sizeof(struct bb_sample) != 6);
	BUILD_BUG_ON(sizeof(struct bb_event) != 408);
	BUILD_BUG_ON(sizeof(struct bb_status) != 40);

	ret = platform_driver_register(&bb_driver);
	if (ret)
		return ret;

	bb_pdev = platform_device_register_simple(BB_DRV_NAME,
						  PLATFORM_DEVID_NONE, NULL, 0);
	if (IS_ERR(bb_pdev)) {
		ret = PTR_ERR(bb_pdev);
		pr_err("platform device register failed: %d\n", ret);
		platform_driver_unregister(&bb_driver);
		return ret;
	}

	return 0;
}

static void __exit bb_exit(void)
{
	platform_device_unregister(bb_pdev);
	platform_driver_unregister(&bb_driver);
}

module_init(bb_init);
module_exit(bb_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Blackbox impact recorder driver (virtual accelerometer)");
MODULE_AUTHOR("Youngmin Kim");
