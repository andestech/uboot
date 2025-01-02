// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2024
 */

#include <asm/csr.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <asm/syscon.h>
#include <cpu.h>
#include <dm.h>
#include <dm/device-internal.h>
#include <dm/lists.h>
#include <dm/uclass-internal.h>
#include <linux/err.h>
#include <regmap.h>
#include <syscon.h>

#define IMSIC_INTR_FILE(base, hart)	((ulong)(base) + (0x1000 * (hart)))

#define IMSIC_IPI_ID			1

#define IMSIC_EIDELIVERY		0x70
#define IMSIC_EITHRESHOLD		0x72

#define IMSIC_EIP0			0x80
#define IMSIC_EIPx_BITS			32

#define IMSIC_EIE0			0xc0

#define IMSIC_DISABLE_EIDELIVERY	0
#define IMSIC_ENABLE_EIDELIVERY		1
#define IMSIC_DISABLE_EITHRESHOLD	1
#define IMSIC_ENABLE_EITHRESHOLD	0

#define TOPEI_ID_SHIFT			16

static inline void imsic_csr_write(unsigned long reg, unsigned long val)
{
	csr_write(CSR_MISELECT, reg);
	csr_write(CSR_MIREG, val);
}

static inline unsigned long imsic_csr_read(unsigned long reg)
{
	csr_write(CSR_MISELECT, reg);
	return csr_read(CSR_MIREG);
}

static inline void imsic_csr_set(unsigned long reg, unsigned long val)
{
	csr_write(CSR_MISELECT, reg);
	csr_set(CSR_MIREG, val);
}

static inline void imsic_csr_clear(unsigned long reg, unsigned long val)
{
	csr_write(CSR_MISELECT, reg);
	csr_clear(CSR_MIREG, val);
}

static void imsic_local_eix_update(unsigned long id, bool pend, bool val)
{
	unsigned long isel, ireg;

	isel = id / BITS_PER_LONG;
	isel *= BITS_PER_LONG / IMSIC_EIPx_BITS;
	isel += pend ? IMSIC_EIP0 : IMSIC_EIE0;

	ireg = BIT(id % BITS_PER_LONG);

	if (val)
		imsic_csr_set(isel, ireg);
	else
		imsic_csr_clear(isel, ireg);
}

static void imsic_local_delivery_update(bool enable)
{
	if (enable) {
		imsic_csr_write(IMSIC_EITHRESHOLD, IMSIC_ENABLE_EITHRESHOLD);
		imsic_csr_write(IMSIC_EIDELIVERY, IMSIC_ENABLE_EIDELIVERY);
	} else {
		imsic_csr_write(IMSIC_EIDELIVERY, IMSIC_DISABLE_EIDELIVERY);
		imsic_csr_write(IMSIC_EITHRESHOLD, IMSIC_DISABLE_EITHRESHOLD);
	}
}

int riscv_init_ipi(void)
{
	imsic_local_eix_update(IMSIC_IPI_ID, false, true);
	imsic_local_delivery_update(true);

	return 0;
}

int riscv_send_ipi(int hart)
{
	static long *base = 0;

	if (!base) {
		/*
		 * Get the base address of the first imsic node,
		 * DTS provider should place the m-mode imsic node
		 * before every other imsic nodes.
		 */
		base = syscon_get_first_range(RISCV_SYSCON_IMSIC);
		if (IS_ERR(base))
			return PTR_ERR(base);
	}

	writel(IMSIC_IPI_ID,
	       (void __iomem *)IMSIC_INTR_FILE(base, hart));

	return 0;
}

int riscv_clear_ipi(int hart)
{
	unsigned long local_id;

	while ((local_id = csr_swap(CSR_MTOPEI, 0))) {
		local_id >>= TOPEI_ID_SHIFT;
	}

	return 0;
}

int riscv_get_ipi(int hart, int *pending)
{
	/*
	 * The IMSIC does not support reading the IPI status of other harts.
	 * We always return 0 to indicate that no IPI is pending.
	 */
	*pending = 0;

	return 0;
}

static const struct udevice_id riscv_imsic_ipi_ids[] = {
	{ .compatible = "riscv,imsics", .data = RISCV_SYSCON_IMSIC },
	{ }
};

U_BOOT_DRIVER(imsic_ipi) = {
	.name		= "riscv_imsic_ipi",
	.id		= UCLASS_SYSCON,
	.of_match	= riscv_imsic_ipi_ids,
	.flags		= DM_FLAG_PRE_RELOC,
};
