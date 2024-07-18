// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2018, Bin Meng <bmeng.cn@gmail.com>
 */

#include <irq_func.h>
#include <asm/cache.h>
#include <asm/smp.h>
#include <log.h>
#include <hang.h>

/*
 * cleanup_before_linux() is called just before we call linux
 * it prepares the processor for linux
 *
 * we disable interrupt and caches.
 */
int cleanup_before_linux(void)
{
	disable_interrupts();

	cache_flush();

	return 0;
}

void harts_early_init(void)
{
	/* Enable IPI in per-hart IMSIC */
	if (CONFIG_IS_ENABLED(RISCV_IMSIC)) {
		int ret = riscv_init_ipi();
		if (ret) {
			printf("Enable IMSIC IPI fail (error %d)\n", ret);
			hang();
		}
	}
}
