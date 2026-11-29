// SPDX-License-Identifier: GPL-2.0
/*
 * bb_iface.c - 계층 3: misc device /dev/blackbox
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/sched.h>

#include "blackbox.h"

static int bb_open(struct inode *inode, struct file *file)
{
	/* misc 코어가 private_data 에 miscdevice* 를 넣어 준다 */
	struct miscdevice *misc = file->private_data;
	struct bb_dev *bb = container_of(misc, struct bb_dev, misc);

	file->private_data = bb;
	dev_info(&bb->pdev->dev, "open (pid %d)\n", task_pid_nr(current));
	return 0;	/* 다중 open 허용 */
}

static int bb_release(struct inode *inode, struct file *file)
{
	struct bb_dev *bb = file->private_data;

	dev_info(&bb->pdev->dev, "release (pid %d)\n", task_pid_nr(current));
	return 0;
}

static const struct file_operations bb_fops = {
	.owner		= THIS_MODULE,
	.open		= bb_open,
	.release	= bb_release,
	.llseek		= noop_llseek,
};

int bb_iface_init(struct bb_dev *bb)
{
	int ret;

	bb->misc.minor = MISC_DYNAMIC_MINOR;
	bb->misc.name = "blackbox";
	bb->misc.fops = &bb_fops;
	bb->misc.parent = &bb->pdev->dev;

	ret = misc_register(&bb->misc);
	if (ret)
		dev_err(&bb->pdev->dev, "misc_register failed: %d\n", ret);
	return ret;
}

void bb_iface_exit(struct bb_dev *bb)
{
	misc_deregister(&bb->misc);
}
