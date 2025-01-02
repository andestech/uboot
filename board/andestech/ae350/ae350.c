// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2017 Andes Technology Corporation
 * Rick Chen, Andes Technology Corporation <rick@andestech.com>
 */

#include <config.h>
#include <common.h>
#include <cpu.h>
#include <cpu_func.h>
#include <flash.h>
#include <image.h>
#include <init.h>
#include <net.h>
#if defined(CONFIG_FTMAC100) && !defined(CONFIG_DM_ETH)
#include <netdev.h>
#endif
#include <asm/csr.h>
#include <asm/global_data.h>
#include <asm/sbi.h>
#include <linux/io.h>
#include <faraday/ftsmc020.h>
#include <fdtdec.h>
#include <dm.h>
#include <dm/uclass-internal.h>
#include <spl.h>

#ifdef ANDES_SWDTB_MERGER
#include "../common/swdtb_merger/swdtb_merger.h"
#endif

#include <asm/arch-andes/csr.h>

DECLARE_GLOBAL_DATA_PTR;

#define IRQ_TARGET_NUM_REG(base)	((base) + 0x1100)

/*
 * Miscellaneous platform dependent initializations
 */
#if IS_ENABLED(CONFIG_MISC_INIT_R)
int misc_init_r(void)
{
    long csr_marchid = 0;
    const long mask_64 = 0x8000;
    const long mask_cpu = 0xff;
    char cpu_name[10] = {};

#if CONFIG_IS_ENABLED(RISCV_SMODE)
    sbi_get_marchid(&csr_marchid);
#elif CONFIG_IS_ENABLED(RISCV_MMODE)
    csr_marchid = csr_read(CSR_MARCHID);
#endif
    if (mask_64 & csr_marchid)
        snprintf(cpu_name, sizeof(cpu_name), "ax%lx", (mask_cpu & csr_marchid));
    else
        snprintf(cpu_name, sizeof(cpu_name), "a%lx", (mask_cpu & csr_marchid));

    return env_set("cpu", cpu_name);
}
#endif

int board_init(void)
{
	gd->bd->bi_boot_params = PHYS_SDRAM_0 + 0x400;

	return 0;
}

int dram_init(void)
{
	return fdtdec_setup_mem_size_base();
}

int dram_init_banksize(void)
{
	return fdtdec_setup_memory_banksize();
}

#if defined(CONFIG_FTMAC100) && !defined(CONFIG_DM_ETH)
int board_eth_init(struct bd_info *bd)
{
	return ftmac100_initialize(bd);
}
#endif

ulong board_flash_get_legacy(ulong base, int banknum, flash_info_t *info)
{
	return 0;
}

#define ANDES_HW_DTB_ADDRESS	0xF2000000
void *ae350_find_fdt_blob(void)
{
	if (IS_ENABLED(CONFIG_OF_SEPARATE) || IS_ENABLED(CONFIG_OF_BOARD)) {
		if (fdt_magic((uintptr_t)gd->arch.firmware_fdt_addr) == FDT_MAGIC)
			return (void *)(ulong)gd->arch.firmware_fdt_addr;
	}

	if (fdt_magic(CONFIG_SYS_FDT_BASE) == FDT_MAGIC)
		return (void *)CONFIG_SYS_FDT_BASE;

	if (fdt_magic(ANDES_HW_DTB_ADDRESS) == FDT_MAGIC)
		return (void *)ANDES_HW_DTB_ADDRESS;

	return NULL;
}

#ifdef ANDES_SWDTB_MERGER
int is_builtin_dtb(void **fdt_blob)
{
	return (*fdt_blob == (void *)ANDES_HW_DTB_ADDRESS);
}
#endif

void *board_fdt_blob_setup(int *err)
{
	void *fdt_blob = ae350_find_fdt_blob();

	if (!fdt_blob) {
		*err = -EINVAL;
	} else {
		*err = 0;
#ifdef ANDES_SWDTB_MERGER
		swdtb_merger_hook_fdtblob(&fdt_blob, is_builtin_dtb(&fdt_blob));
#endif
	}

	return fdt_blob;
}

int hvm_check(void)
{
	int node = -1;
	const char *compat = "andestech,hvm";
	void *blob = (void *)gd->fdt_blob;
	fdt_addr_t addr;
	fdt_size_t size;
	const fdt32_t *prop;
	int len;
	unsigned long mhvmb, mhvm_cfg, hvm_size, hvm_bank, hvm_subp;

	if (!IS_ENABLED(CONFIG_ANDES_HVM_CHECK))
		return 0;

	mhvmb = csr_read(CSR_MHVMB);
	mhvm_cfg = csr_read(CSR_MHVM_CFG);

	node = fdt_node_offset_by_compatible(blob, -1, compat);
	if (node < 0) {
		printf("%s: DTS no andes_hvm device node\n", __func__);
		return -FDT_ERR_NOTFOUND;
	}

	addr = fdtdec_get_addr_size_auto_noparent(blob, node,
						  "reg", 0, &size, false);
	if (addr == FDT_ADDR_T_NONE) {
		printf("%s: andes_hvm no reg addr = 0x%lx\n",
		       __func__, (unsigned long)addr);
		return -EINVAL;
	}

	if (addr != mhvmb) {
		printf("%s: reg addr 0x%lx and 0x%lx do not match.\n",
		       __func__, (unsigned long)addr, mhvmb);
		return -EINVAL;
	}

	hvm_size = andes_hvm_cfg_get_size(mhvm_cfg);
	if (hvm_size != size) {
		printf("%s: reg size 0x%lx and 0x%lx do not match.\n",
		       __func__, (unsigned long)size, hvm_size);
		return -EINVAL;
	}

	prop = fdt_getprop(blob, node, "no-map", 0);
	if (prop < 0)
		return -EINVAL;

	hvm_bank = andes_hvm_cfg_get_bank(mhvm_cfg);
	prop = fdt_getprop(blob, node, "andes,hvm_bank", &len);
	if (fdt32_to_cpu(*prop) != hvm_bank) {
		printf("%s: bank 0x%x and 0x%lx do not match.\n",
		       __func__, fdt32_to_cpu(*prop), hvm_bank);
		return -EINVAL;
	}

	hvm_subp = andes_hvm_cfg_get_subp(mhvm_cfg);
	prop = fdt_getprop(blob, node, "andes,hvm_subp", &len);
	if (fdt32_to_cpu(*prop) != hvm_subp) {
		printf("%s: subp 0x%x and 0x%lx do not match.\n",
		       __func__, fdt32_to_cpu(*prop), hvm_subp);
		return -EINVAL;
	}
	return 0;
}

static int hart_count_mismatch(void)
{
	u32 board_hart_count = 0, dts_hart_count = 0;
	u32 num_irq_target = -1;
	struct udevice *dev = 0;
	int ret = 0;

#ifdef CONFIG_ANDES_PLICSW
	// 31---------------16-15--------------------- 0
	// |   target count   | interrupt source count |
	//  -------------------------------------------
	num_irq_target = readl(IRQ_TARGET_NUM_REG(gd->arch.plicsw));
	board_hart_count = num_irq_target >> 16;
#endif
	if (num_irq_target == -1)
		return -ENODEV;

	ret = uclass_find_first_device(UCLASS_CPU, &dev);
	if (ret)
		return ret;
	if (!dev)
		return -ENODEV;

	ret = cpu_get_count(dev);
	if (ret < 0)
		return ret;

	dts_hart_count = ret;

	if (dts_hart_count > board_hart_count) {
		printf("DTS hart count: %d > board hart count: %d\n",
		       dts_hart_count, board_hart_count);
		return -EINVAL;
	}

	return 0;
}

#ifdef CONFIG_SPL_BOARD_INIT
void spl_board_init(void)
{
	/* enable andes-l2 cache */
	if (!CONFIG_IS_ENABLED(SYS_DCACHE_OFF))
		enable_caches();
}
#endif


int spl_board_init_f(void)
{
	int ret = 0;

#ifdef ANDES_SWDTB_MERGER
	ret = swdtb_merger_show_console_record();
	if (ret < 0)
		return ret;
#endif

	if (IS_ENABLED(CONFIG_ANDES_PLICSW)) {
		ret = hart_count_mismatch();
		if (ret)
			return ret;
	}

	if (IS_ENABLED(CONFIG_ANDES_HVM_CHECK)) {
		ret = hvm_check();
		if (ret)
			return ret;
	}

	return 0;
}

int smc_init(void)
{
	int node = -1;
	const char *compat = "andestech,atfsmc020";
	void *blob = (void *)gd->fdt_blob;
	fdt_addr_t addr;
	struct ftsmc020_bank *regs;

	node = fdt_node_offset_by_compatible(blob, -1, compat);
	if (node < 0)
		return -FDT_ERR_NOTFOUND;

	addr = fdtdec_get_addr_size_auto_noparent(blob, node,
		"reg", 0, NULL, false);

	if (addr == FDT_ADDR_T_NONE)
		return -EINVAL;

	regs = (struct ftsmc020_bank *)(uintptr_t)addr;
	regs->cr &= ~FTSMC020_BANK_WPROT;

	return 0;
}

#ifdef CONFIG_BOARD_EARLY_INIT_R
int board_early_init_r(void)
{
	smc_init();

	/* enable andes-l2 cache */
	if (!CONFIG_IS_ENABLED(SYS_DCACHE_OFF))
		enable_caches();

	return 0;
}
#endif

#ifdef CONFIG_SPL
void board_boot_order(u32 *spl_boot_list)
{
	u8 i;
	u32 boot_devices[] = {
#ifdef CONFIG_SPL_RAM_SUPPORT
		BOOT_DEVICE_RAM,
#endif
#ifdef CONFIG_SPL_MMC
		BOOT_DEVICE_MMC1,
#endif
	};

	for (i = 0; i < ARRAY_SIZE(boot_devices); i++)
		spl_boot_list[i] = boot_devices[i];
}
#endif

#ifdef CONFIG_SPL_LOAD_FIT
int board_fit_config_name_match(const char *name)
{
	/* boot using first FIT config */
	return 0;
}
#endif
