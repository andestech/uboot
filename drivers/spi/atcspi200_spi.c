// SPDX-License-Identifier: GPL-2.0+
/*
 * Andes ATCSPI200 SPI controller driver
 *
 * Copyright (C) 2024 Andes Technology Corporation
 * Author: Rick Chen (rick@andestech.com)
 */

#include <linux/bug.h>
#include <common.h>
#include <clk.h>
#include <log.h>
#include <malloc.h>
#include <spi.h>
#include <spi-mem.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <dm.h>
#include <dm/device_compat.h>

DECLARE_GLOBAL_DATA_PTR;

#define MAX_TRANSFER_LEN	512
#define CHUNK_SIZE		1
#define SPI_TIMEOUT		0x100000
#define SPI0_BUS		0
#define SPI1_BUS		1
#define SPI0_BASE		0xF0B00000
#define SPI1_BASE		0xF0F00000
#define NSPI_MAX_CS_NUM		1
#define SPI_DEF_SRC_CLK		100000000
#define SPI_DEF_MAX_CLK		40000000

#define DATA_LENGTH(x)		((x - 1) << 8)
#define ADDR_LENGTH(x)		((x - 1) << 16)
#define ADDR_LEN_OFFSET		16
#define ADDR_LEN_MASK		(0x3 << ADDR_LEN_OFFSET)

#define TRAMODE_OFFSET		24
#define TRAMODE_MASK		(0x0F << TRAMODE_OFFSET)
#define TRAMODE_WR_SYNC		(0 << TRAMODE_OFFSET)
#define TRAMODE_WO		(1 << TRAMODE_OFFSET)
#define TRAMODE_RO		(2 << TRAMODE_OFFSET)
#define TRAMODE_WR		(3 << TRAMODE_OFFSET)
#define TRAMODE_RW		(4 << TRAMODE_OFFSET)
#define TRAMODE_WDR		(5 << TRAMODE_OFFSET)
#define TRAMODE_RDW		(6 << TRAMODE_OFFSET)
#define TRAMODE_NONE		(7 << TRAMODE_OFFSET)
#define TRAMODE_DW		(8 << TRAMODE_OFFSET)
#define TRAMODE_DR		(9 << TRAMODE_OFFSET)
#define WCNT_OFFSET		12
#define CNT_MASK		0x1FF
#define WCNT_MASK		(CNT_MASK << WCNT_OFFSET)
#define RCNT_OFFSET		0
#define RCNT_MASK		(CNT_MASK << RCNT_OFFSET)

#define TXFTH_OFFSET		16
#define RXFTH_OFFSET		8
#define TXDMAEN			(1 << 4)
#define RXDMAEN			(1 << 3)
#define TXFRST			(1 << 2)
#define RXFRST			(1 << 1)
#define SPIRST			(1 << 0)

#define TXFFL			(1 << 23)
#define TXEPTY			(1 << 22)
#define TXFVE_MASK		(0x1F << 16)
#define TXFVE_OFFSET		16
#define RXFEM			(1 << 14)
#define RXFVE_OFFSET		8
#define RXFVE_MASK		(0x1F << RXFVE_OFFSET)
#define SPIBSY			(1 << 0)

#define SCLK_DIV_MASK		0xFF
#define SCLK_DIV_BYPASS 	0xFF
#define SCLK_DIV_MAX    	0xFE

struct atcspi200_spi_regs {
	u32	rev;
	u32	reserve1[3];
	u32	format;		/* 0x10 */
	u32	pio;
	u32	reserve2[2];
	u32	tctrl;		/* 0x20 */
	u32	cmd;
	u32	addr;
	u32	data;
	u32	ctrl;		/* 0x30 */
	u32	status;
	u32	inten;
	u32	intsta;
	u32	timing;		/* 0x40 */
};


bool pio_enable;

struct nds_spi_subordinate {
	volatile struct atcspi200_spi_regs *regs;
	int		to;
	unsigned int	freq;
	ulong		spi_clock_source_f;
	ulong		clock_limit_f;
	unsigned int	mode;
	u8		num_cs;
	unsigned int	mtiming;
	size_t		cmd_len;
	u8		cmd_buf[16];
	size_t		data_len;
	size_t		tran_len;
	u8		*din;
	u8		*dout;
	unsigned int    max_transfer_length;
};

/* Transfer Control */
#define RDTRAN_CNT(x)		((x == 0) ? 0 : (x - 1) << 0)
#define DUMMY_CNT(x)		((x == 0) ? 0 : (x - 1) << 9)
#define WRTRAN_CNT(x)		((x == 0) ? 0 : (x - 1) << 12)
#define TOKEN_VAL(x)		((x == 0) ? 0 : (1 << 11))
#define TOKEN_EN(x)		((x == 0) ? 0 : (1 << 21))
#define DUAL_QUAD(x)		((x == 0) ? 0 : (x << 22))
#define TRANSMODE(x)		((x == 0) ? 0 : (x << 24))
#define ADDR_FMT(x)		((x == 0) ? 0 : (1 << 28))
#define ADDR_EN(x)		((x == 0) ? 0 : (1 << 29))
#define CMD_EN(x)		((x == 0) ? 0 : (1 << 30))

/* SPI Transfer Mode */
#define REGULAR_MODE		0x01
#define DUAL_MODE		0x02
#define QUAD_MODE		0x04

static int __atcspi200_spi_set_speed(struct nds_spi_subordinate *ns)
{
	ulong spi_sclk_f;
	u32 tm;
	u32 div;

	tm = ns->regs->timing & ~SCLK_DIV_MASK;

	if (ns->freq >= ns->clock_limit_f)
		spi_sclk_f = ns->clock_limit_f;
	else
		spi_sclk_f = ns->freq;

	/*
	 * The SCLK_DIV value 0xFF is special and indicates that the
	 * SCLK frequency should be the same as the spi_clock frequency.
	 */
	if (spi_sclk_f >= ns->spi_clock_source_f) {
		div = SCLK_DIV_BYPASS;
	} else {
		div = (ns->spi_clock_source_f / (spi_sclk_f * 2)) - 1;
		if (div > SCLK_DIV_MAX) {
			pr_err("Unsupported SPI clock %ld", spi_sclk_f);
			return -EINVAL;
		}
	}

	ns->regs->timing = tm | div;
	return 0;
}

static int __atcspi200_spi_claim_bus(struct nds_spi_subordinate *ns)
{
	int ret = 0;
	unsigned int format = 0;

	ns->regs->ctrl |= (TXFRST | RXFRST | SPIRST);
	while ((ns->regs->ctrl & (TXFRST | RXFRST | SPIRST)) && (ns->to--))
		if (!ns->to)
			return -EINVAL;

	ns->cmd_len = 0;
	format = ns->mode | DATA_LENGTH(8) | ADDR_LENGTH(3);
	ns->regs->format = format;
	ret = __atcspi200_spi_set_speed(ns);

	return ret;
}

static int __atcspi200_spi_release_bus(struct nds_spi_subordinate *ns)
{
	return 0;
}

static int __atcspi200_spi_start(struct nds_spi_subordinate *ns)
{
	int tc;

	tc = 0;
	if (ns->din && !ns->dout)
		tc |= TRAMODE_RO;
	else if (ns->dout && !ns->din)
		tc |= TRAMODE_WO;

	if (ns->dout)
		tc |= (ns->tran_len - 1) << WCNT_OFFSET;

	if (ns->din)
		tc |= (ns->tran_len - 1) << RCNT_OFFSET;

	ns->regs->tctrl = tc;
	ns->regs->cmd = 1;

	return 0;
}

static int __atcspi200_spi_stop(struct nds_spi_subordinate *ns)
{
	while ((ns->regs->status & SPIBSY) && (ns->to--))
		if (!ns->to)
			return -EINVAL;

	return 0;
}

static void __nspi_espi_tx(struct nds_spi_subordinate *ns, const void *dout)
{
	ns->regs->data = *(u8 *)dout;
}

static int __nspi_espi_rx(struct nds_spi_subordinate *ns, void *din, unsigned int bytes)
{
	*(u8 *)din = ns->regs->data;
	return bytes;
}


static int __atcspi200_spi_xfer(struct nds_spi_subordinate *ns, unsigned int bitlen,
		const void *data_out, void *data_in, unsigned long flags)
{
	unsigned int event, rx_bytes;
	const void *dout = NULL;
	void *din = NULL;
	int num_blks, num_chunks, max_tran_len, tran_len;
	int num_bytes;
	u8 *cmd_buf = ns->cmd_buf;
	size_t cmd_len = ns->cmd_len;
	unsigned long data_len = bitlen / 8;
	int rf_cnt;
	int ret = 0, timeout = 0;
	int tx_count = 0, rx_count = 0;

	max_tran_len = ns->max_transfer_length;
	switch (flags) {
	case SPI_XFER_BEGIN:
		cmd_len = ns->cmd_len = data_len;
		memcpy(cmd_buf, data_out, cmd_len);
		return 0;

	case 0:
	case SPI_XFER_END:
		if (bitlen == 0) {
			return 0;
		}
		ns->data_len = data_len;
		ns->din = (u8 *)data_in;
		ns->dout = (u8 *)data_out;
		break;

	case SPI_XFER_BEGIN | SPI_XFER_END:
		ns->data_len = data_len;
		ns->din = (u8 *)data_in;
		ns->dout = (u8 *)data_out;
		break;
	default:
		BUG_ON(1);
		break;
	}
	if (data_out)
		debug("spi_xfer: data_out %08X(%p) data_in %08X(%p) data_len %lu\n",
		      *(uint *)data_out, data_out, *(uint *)data_in,
		      data_in, data_len);
	num_chunks = DIV_ROUND_UP(data_len, max_tran_len);
	din = data_in;
	dout = data_out;
	while (num_chunks--) {
		tran_len = min((size_t)data_len, (size_t)max_tran_len);
		ns->tran_len = tran_len;
		num_blks = DIV_ROUND_UP(tran_len , CHUNK_SIZE);
		num_bytes = (tran_len) % CHUNK_SIZE;
		timeout = SPI_TIMEOUT;
		if(num_bytes == 0)
			num_bytes = CHUNK_SIZE;
		__atcspi200_spi_start(ns);
		if (ns->dout)
			tx_count = ((ns->regs->tctrl >> 12) & CNT_MASK) + 1;
		if (ns->din)
			rx_count = ((ns->regs->tctrl >> 0) & CNT_MASK) + 1;

		while (num_blks && (timeout--)) {
			event = in_le32(&ns->regs->status);
			if ((event & TXEPTY) && data_out && tx_count) {
				__nspi_espi_tx(ns, dout);
				dout += CHUNK_SIZE;
				tx_count--;
			}

			event = in_le32(&ns->regs->status);
			if ((event & RXFVE_MASK) && data_in && rx_count) {
				rf_cnt = ((event & RXFVE_MASK)>> RXFVE_OFFSET);
				if (rf_cnt >= CHUNK_SIZE)
					rx_bytes = CHUNK_SIZE;
				else if (num_blks == 1 && rf_cnt == num_bytes)
					rx_bytes = num_bytes;
				else
					continue;

				if (__nspi_espi_rx(ns, din, rx_bytes) == rx_bytes) {
					din = (unsigned char *)din + rx_bytes;
					rx_count--;
				}
			}

			if (!timeout) {
				debug("spi_xfer: %s() timeout\n", __func__);
				break;
			}
			num_blks = max(tx_count, rx_count);
		}

		data_len -= tran_len;
		if (data_len) {
			ns->cmd_buf[1] += (tran_len >> 16) & 0xFF;
			ns->cmd_buf[2] += (tran_len >> 8) & 0xFF;
			ns->cmd_buf[3] += (tran_len) & 0xFF;
			ns->data_len = data_len;
		}
		ret = __atcspi200_spi_stop(ns);
	}
	ret = __atcspi200_spi_stop(ns);

	return ret;
}

static void pio_transfer_data(struct nds_spi_subordinate *ns,
			      u8 *data_in, u8 *data_out, int num_blks)
{
	u8 *dout = data_out;
	u8 *din = data_in;
	unsigned int event, transfer_bytes;
	int timeout, rf_cnt, tf_cnt, i;

	timeout = SPI_TIMEOUT;
	while (num_blks && (timeout--)) {
		event = in_le32(&ns->regs->status);

		if (!(event & TXFFL) && (data_out)) {
			tf_cnt = ((TXFVE_MASK - (event & TXFVE_MASK)) >> TXFVE_OFFSET);
			transfer_bytes = min3(tf_cnt, CHUNK_SIZE, num_blks);
			for (i = 0; i < transfer_bytes; i++) {
				__nspi_espi_tx(ns, dout);
				dout += 1;
			}
			num_blks -= transfer_bytes;
		}

		if ((event & RXFVE_MASK) && (data_in)) {
			rf_cnt = ((event & RXFVE_MASK) >> RXFVE_OFFSET);
			transfer_bytes = min3(rf_cnt, CHUNK_SIZE, num_blks);
			for (i = 0; i < transfer_bytes; i++) {
				__nspi_espi_rx(ns, din, transfer_bytes);
				din = (unsigned char *)din + 1;
			}
			num_blks -= transfer_bytes;
		}

		if (!timeout) {
			debug("spi_xfer: %s() timeout\n", __func__);
			break;
		}
	}
}

static void dma_transfer_data(struct nds_spi_subordinate *ns,
			      u8 *data_in, u8 *data_out, int num_blks)
{
	/* Not implemented yet */
	pr_err("DMA transfer mode is not supported.\n");
}

static int atcspi200_spi_set_speed(struct udevice *bus, uint max_hz)
{
	struct nds_spi_subordinate *ns = dev_get_priv(bus);

	debug("%s speed %u\n", __func__, max_hz);

	ns->freq = max_hz;
	__atcspi200_spi_set_speed(ns);

	return 0;
}

static int atcspi200_spi_set_mode(struct udevice *bus, uint mode)
{
	struct nds_spi_subordinate *ns = dev_get_priv(bus);

	debug("%s mode %u\n", __func__, mode);
	ns->mode = mode;

	return 0;
}

static int atcspi200_spi_claim_bus(struct udevice *dev)
{
	struct dm_spi_slave_plat *subordinate_plat;
	struct udevice *bus = dev->parent;
	struct nds_spi_subordinate *ns = dev_get_priv(bus);

	subordinate_plat = dev_get_parent_plat(dev);
	if (subordinate_plat->cs >= ns->num_cs) {
		dev_err(dev, "Invalid SPI chipselect\n");
		return -EINVAL;
	}

	return __atcspi200_spi_claim_bus(ns);
}

static int atcspi200_spi_release_bus(struct udevice *dev)
{
	struct nds_spi_subordinate *ns = dev_get_priv(dev->parent);

	return __atcspi200_spi_release_bus(ns);
}

static int atcspi200_spi_xfer(struct udevice *dev, unsigned int bitlen,
			      const void *dout, void *din,
			      unsigned long flags)
{
	struct udevice *bus = dev->parent;
	struct nds_spi_subordinate *ns = dev_get_priv(bus);

	return __atcspi200_spi_xfer(ns, bitlen, dout, din, flags);
}

static int atcspi200_spi_get_clk(struct udevice *bus)
{
	struct nds_spi_subordinate *ns = dev_get_priv(bus);
	struct clk clk;
	int ret;

	ret = clk_get_by_index(bus, 0, &clk);
	if (ret) {
		dev_err(bus, "No available clock node found, so set to default clock of 50MHz.\n");
		ns->spi_clock_source_f = SPI_DEF_SRC_CLK;
	} else {
		ns->spi_clock_source_f = clk_get_rate(&clk);
		if (!ns->spi_clock_source_f) {
			dev_err(bus, "Invalid clock source and failure to initialize the SPI driver.\n");
			return -EINVAL;
		}
	}
	ns->clock_limit_f = dev_read_u32_default(bus, "spi-max-frequency", SPI_DEF_MAX_CLK);

	return 0;
}

static void atcspi200_set_transfer_ctl(struct nds_spi_subordinate *ns,
				       const struct spi_mem_op *op)
{
	int tc = 0;

	if (op->cmd.nbytes)
		tc |= CMD_EN(op->cmd.nbytes);
	if (op->addr.nbytes) {
		tc |= ADDR_EN(op->addr.nbytes);
		if (op->addr.buswidth > 1)
			tc |= ADDR_FMT(1);
	}
	if (op->data.nbytes) {
		switch (op->data.buswidth) {
		case REGULAR_MODE:
			tc |= DUAL_QUAD(0);
			break;
		case DUAL_MODE:
			tc |= DUAL_QUAD(1);
			break;
		case QUAD_MODE:
			tc |= DUAL_QUAD(2);
			break;
		default:
			BUG_ON(1);
			break;
		}
		if (op->data.dir == SPI_MEM_DATA_IN) {
			if (op->dummy.nbytes) {
				tc |= TRAMODE_DR;
				if (tc & DUAL_QUAD(2)) {
					tc |= DUMMY_CNT(2);
					tc |= TOKEN_EN(1);
				}
			} else {
				tc |= TRAMODE_RO;
			}
			tc |= RDTRAN_CNT(op->data.nbytes);
		} else {
			tc |= TRAMODE_WO;
			tc |= WRTRAN_CNT(op->data.nbytes);
		}
	} else {
		tc |= TRAMODE_NONE;
	}
	ns->regs->tctrl = tc;
}

static int atcspi200_spi_setting(struct nds_spi_subordinate *ns,
				 const struct spi_mem_op *op)
{
	atcspi200_set_transfer_ctl(ns, op);
	if (op->addr.nbytes)
		ns->regs->addr = op->addr.val;
	ns->regs->cmd = op->cmd.opcode;
	pio_enable = 1;

	return 0;
}

static int atcspi200_nor_adjust_op_size(struct spi_slave *subordinate,
					struct spi_mem_op *op)
{
	unsigned int max_transfer_len = MAX_TRANSFER_LEN;

	op->data.nbytes = min(op->data.nbytes, max_transfer_len);
	return 0;
}

static int atcspi200_spi_mem_exec_op(struct spi_slave *subordinate,
				     const struct spi_mem_op *op)
{
	struct udevice *bus;
	struct nds_spi_subordinate *ns;
	int ret;
	unsigned int format_val;

	bus = subordinate->dev->parent;
	ns = dev_get_priv(bus);
	format_val = ns->regs->format;
	if (op->data.nbytes) {
		if (op->data.dir == SPI_MEM_DATA_IN) {
			ns->din = op->data.buf.in;
			ns->dout = 0;
		} else {
			ns->dout = (char *)op->data.buf.out;
			ns->din = 0;
		}
	}

	if (op->addr.nbytes) {
		format_val = format_val & ~(ADDR_LEN_MASK);
		if (op->addr.nbytes == 3)
			format_val |= ADDR_LENGTH(3);
		else if (op->addr.nbytes == 4)
			format_val |= ADDR_LENGTH(4);
	}
	ns->regs->format = format_val;

	ret = atcspi200_spi_setting(ns, op);
	if (pio_enable)
		pio_transfer_data(ns, ns->din, ns->dout, op->data.nbytes);
	else
		dma_transfer_data(ns, ns->din, ns->dout, op->data.nbytes);
	ret = __atcspi200_spi_stop(ns);

	return ret;
}

static int atcspi200_spi_probe(struct udevice *bus)
{
	int ret = 0;
	struct nds_spi_subordinate *ns = dev_get_priv(bus);

	ns->to = SPI_TIMEOUT;
	ns->max_transfer_length = MAX_TRANSFER_LEN;
	ret = atcspi200_spi_get_clk(bus);

	return ret;
}

static int atcspi200_ofdata_to_platadata(struct udevice *bus)
{
	struct nds_spi_subordinate *ns = dev_get_priv(bus);
	const void *blob = gd->fdt_blob;
	int node = dev_of_offset(bus);

	ns->regs = map_physmem(dev_read_addr(bus),
			       sizeof(struct atcspi200_spi_regs),
			       MAP_NOCACHE);
	if (!ns->regs) {
		dev_err(bus, "%s: could not map device address\n", __func__);
		return -EINVAL;
	}
	ns->num_cs = fdtdec_get_int(blob, node, "num-cs", 4);

	return 0;
}

static const struct spi_controller_mem_ops atcspi200_spi_mem_ops = {
	.exec_op = atcspi200_spi_mem_exec_op,
	.adjust_op_size = atcspi200_nor_adjust_op_size,
};

static const struct dm_spi_ops atcspi200_spi_ops = {
	.claim_bus	= atcspi200_spi_claim_bus,
	.release_bus	= atcspi200_spi_release_bus,
	.xfer		= atcspi200_spi_xfer,
	.set_speed	= atcspi200_spi_set_speed,
	.set_mode	= atcspi200_spi_set_mode,
	.mem_ops	= &atcspi200_spi_mem_ops,
};

static const struct udevice_id atcspi200_spi_ids[] = {
	{ .compatible = "andestech,atcspi200" },
	{ }
};

U_BOOT_DRIVER(atcspi200_spi) = {
	.name		= "atcspi200_spi",
	.id		= UCLASS_SPI,
	.of_match	= atcspi200_spi_ids,
	.ops		= &atcspi200_spi_ops,
	.of_to_plat	= atcspi200_ofdata_to_platadata,
	.priv_auto	= sizeof(struct nds_spi_subordinate),
	.probe		= atcspi200_spi_probe,
};
