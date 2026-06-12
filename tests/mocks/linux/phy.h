#ifndef _MOCK_LINUX_PHY_H
#define _MOCK_LINUX_PHY_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "bitops.h"

/*
 * Minimal mock of the Linux kernel PHY subsystem, sufficient to compile
 * and unit-test the static helpers in realtek.c.
 */

/* ---------- basic types -------------------------------------------------- */

typedef uint16_t u16;
typedef uint32_t u32;

/* ---------- MII / MDIO constants ----------------------------------------- */

#define MII_CTRL1000		0x09
#define MII_MMD_DATA		0x0d
#define CTL1000_ENABLE_MASTER	BIT(12)
#define CTL1000_AS_MASTER	BIT(11)

#define MDIO_MMD_PCS		3
#define MDIO_MMD_AN		7
#define MDIO_PCS_EEE_ABLE	0x14
#define MDIO_PCS_EEE_ABLE2	0x15
#define MDIO_AN_EEE_ADV		0x3c
#define MDIO_AN_EEE_ADV2	0x3e
#define MDIO_AN_EEE_LPABLE	0x3d
#define MDIO_AN_EEE_LPABLE2	0x3f

/* ---------- ethtool link-mode bits (indices) ----------------------------- */

#define ETHTOOL_LINK_MODE_2500baseT_Full_BIT	0
#define ETHTOOL_LINK_MODE_5000baseT_Full_BIT	1
#define ETHTOOL_LINK_MODE_10000baseT_Full_BIT	2
#define ETHTOOL_LINK_MODE_100baseT1_Full_BIT	3
#define ETHTOOL_LINK_MODE_1000baseT1_Full_BIT	4

#define LINKMODE_BITMAP_WORDS	1

/*
 * In the real kernel, linkmode is declared as
 *   DECLARE_BITMAP(supported, __ETHTOOL_LINK_MODE_MASK_NBITS)
 * which expands to an array of unsigned long.  The driver source passes
 * these fields directly (not &phydev->supported) to linkmode helpers,
 * so we must define them as arrays so the implicit array-to-pointer
 * decay gives us the pointer the helpers expect.
 */
typedef unsigned long linkmode_t[LINKMODE_BITMAP_WORDS];

/* ---------- speed / duplex / autoneg ------------------------------------- */

#define SPEED_10	10
#define SPEED_100	100
#define SPEED_1000	1000
#define SPEED_2500	2500
#define SPEED_5000	5000
#define SPEED_10000	10000

#define DUPLEX_FULL	1

#define AUTONEG_DISABLE	0
#define AUTONEG_ENABLE	1

/* ---------- PHY interrupt ------------------------------------------------ */

#define PHY_INTERRUPT_ENABLED	1
#define PHY_INTERRUPT_DISABLED	0

/* ---------- PHY interface modes ------------------------------------------ */

enum phy_interface_t {
	PHY_INTERFACE_MODE_RGMII,
	PHY_INTERFACE_MODE_RGMII_ID,
	PHY_INTERFACE_MODE_RGMII_RXID,
	PHY_INTERFACE_MODE_RGMII_TXID,
	PHY_INTERFACE_MODE_MII,
};

/* ---------- error codes -------------------------------------------------- */

#ifndef EOPNOTSUPP
#define EOPNOTSUPP 95
#endif

/* ---------- mock device / mdio_device / phy_device ----------------------- */

struct device {
	int dummy;
};

struct mdio_device {
	struct device dev;
};

struct phy_device {
	struct mdio_device mdio;
	uint32_t phy_id;
	int speed;
	int duplex;
	int autoneg;
	int interrupts;
	int link;
	enum phy_interface_t interface;
	linkmode_t supported;		/* decays to unsigned long * */
	linkmode_t advertising;
	linkmode_t lp_advertising;
};

/* ---------- mock register backing store ---------------------------------- */

/*
 * We keep a flat array of "registers" indexed by (page << 8 | reg).
 * The mock phy_read / phy_write helpers use this to provide deterministic
 * behaviour for the code-under-test.
 */
#define MOCK_REG_SPACE 0x100000
static int mock_regs[MOCK_REG_SPACE];
static int mock_current_page;
static int mock_last_err;        /* inject errors into reads */
static int mock_paged_changed;   /* return value for phy_modify_paged_changed */

static inline void mock_reset(void)
{
	memset(mock_regs, 0, sizeof(mock_regs));
	mock_current_page = 0;
	mock_last_err = 0;
	mock_paged_changed = 0;
}

static inline int mock_reg_idx(int page, int reg)
{
	return ((page & 0xFFF) << 8) | (reg & 0xFF);
}

static inline void mock_set_reg(int page, int reg, int val)
{
	mock_regs[mock_reg_idx(page, reg)] = val;
}

static inline int mock_get_reg(int page, int reg)
{
	return mock_regs[mock_reg_idx(page, reg)];
}

/* ---------- kernel PHY API stubs ----------------------------------------- */

static inline int __phy_read(struct phy_device *phydev, int reg)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	return mock_get_reg(mock_current_page, reg);
}

static inline int __phy_write(struct phy_device *phydev, int reg, int val)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	mock_set_reg(mock_current_page, reg, val);
	/* Mirror real HW: writing the page-select register changes the page */
	if (reg == 0x1f)
		mock_current_page = val;
	return 0;
}

static inline int __phy_modify(struct phy_device *phydev, int reg,
			       u16 mask, u16 set)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	int idx = mock_reg_idx(mock_current_page, reg);
	mock_regs[idx] = (mock_regs[idx] & ~mask) | (set & mask);
	return 0;
}

static inline int phy_read(struct phy_device *phydev, int reg)
{
	return __phy_read(phydev, reg);
}

static inline int phy_write(struct phy_device *phydev, int reg, int val)
{
	int ret = __phy_write(phydev, reg, val);
	/* Mirror real HW: writing the page-select register changes the page */
	if (ret == 0 && reg == 0x1f)
		mock_current_page = val;
	return ret;
}

static inline int phy_read_paged(struct phy_device *phydev, int page, int reg)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	return mock_get_reg(page, reg);
}

static inline int phy_write_paged(struct phy_device *phydev, int page,
				  int reg, int val)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	mock_set_reg(page, reg, val);
	return 0;
}

static inline int phy_modify_paged_changed(struct phy_device *phydev,
					   int page, int reg,
					   u16 mask, u16 set)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	int idx = mock_reg_idx(page, reg);
	int old = mock_regs[idx];
	mock_regs[idx] = (old & ~mask) | (set & mask);
	if (mock_paged_changed)
		return mock_paged_changed;
	return (mock_regs[idx] != old) ? 1 : 0;
}

static inline int phy_set_bits(struct phy_device *phydev, int reg, u16 val)
{
	(void)phydev;
	if (mock_last_err)
		return mock_last_err;
	int idx = mock_reg_idx(mock_current_page, reg);
	mock_regs[idx] |= val;
	return 0;
}

static inline int phy_select_page(struct phy_device *phydev, int page)
{
	(void)phydev;
	int old = mock_current_page;
	mock_current_page = page;
	if (mock_last_err)
		return mock_last_err;
	return old;
}

static inline int phy_restore_page(struct phy_device *phydev, int oldpage,
				   int ret)
{
	(void)phydev;
	mock_current_page = oldpage;
	return ret;
}

/* ---------- genphy stubs ------------------------------------------------- */

static int mock_genphy_config_aneg_ret;

static inline int genphy_config_aneg(struct phy_device *phydev)
{
	(void)phydev;
	return mock_genphy_config_aneg_ret;
}

static int mock_genphy_read_status_ret;

static inline int genphy_read_status(struct phy_device *phydev)
{
	(void)phydev;
	return mock_genphy_read_status_ret;
}

static inline int genphy_suspend(struct phy_device *phydev)
{
	(void)phydev;
	return 0;
}

static int mock_genphy_resume_ret;

static inline int genphy_resume(struct phy_device *phydev)
{
	(void)phydev;
	return mock_genphy_resume_ret;
}

static inline int genphy_read_abilities(struct phy_device *phydev)
{
	(void)phydev;
	return 0;
}

static int mock_genphy_config_aneg_changed;

static inline int __genphy_config_aneg(struct phy_device *phydev, int changed)
{
	(void)phydev;
	mock_genphy_config_aneg_changed = changed;
	return 0;
}

static inline int genphy_read_mmd_unsupported(struct phy_device *phydev,
					      int devnum, u16 regnum)
{
	(void)phydev; (void)devnum; (void)regnum;
	return -EOPNOTSUPP;
}

static inline int genphy_write_mmd_unsupported(struct phy_device *phydev,
					       int devnum, u16 regnum,
					       u16 val)
{
	(void)phydev; (void)devnum; (void)regnum; (void)val;
	return -EOPNOTSUPP;
}

static inline int genphy_no_ack_interrupt(struct phy_device *phydev)
{
	(void)phydev;
	return 0;
}

static inline int genphy_no_config_intr(struct phy_device *phydev)
{
	(void)phydev;
	return 0;
}

/* ---------- linkmode helpers --------------------------------------------- */

static inline void linkmode_mod_bit(int nr, unsigned long *addr, int set)
{
	if (set)
		addr[0] |= (1UL << nr);
	else
		addr[0] &= ~(1UL << nr);
}

static inline void linkmode_set_bit(int nr, unsigned long *addr)
{
	addr[0] |= (1UL << nr);
}

static inline int linkmode_test_bit(int nr, const unsigned long *addr)
{
	return !!(addr[0] & (1UL << nr));
}

/* ---------- logging stubs ------------------------------------------------ */

#define dev_err(dev, fmt, ...)  do { (void)(dev); } while (0)
#define dev_dbg(dev, fmt, ...)  do { (void)(dev); } while (0)

/* ---------- driver registration stubs ------------------------------------ */

struct phy_driver {
	const char *name;
	uint32_t phy_id;
	uint32_t phy_id_mask;
	int (*config_init)(struct phy_device *);
	int (*config_aneg)(struct phy_device *);
	int (*read_status)(struct phy_device *);
	int (*ack_interrupt)(struct phy_device *);
	int (*config_intr)(struct phy_device *);
	int (*suspend)(struct phy_device *);
	int (*resume)(struct phy_device *);
	int (*read_page)(struct phy_device *);
	int (*write_page)(struct phy_device *, int);
	int (*read_mmd)(struct phy_device *, int, u16);
	int (*write_mmd)(struct phy_device *, int, u16, u16);
	int (*get_features)(struct phy_device *);
	int (*match_phy_device)(struct phy_device *);
};

struct mdio_device_id {
	uint32_t phy_id;
	uint32_t phy_id_mask;
};

#define PHY_ID_MATCH_EXACT(id) .phy_id = (id), .phy_id_mask = 0xFFFFFFFF
#define PHY_ID_MATCH_MODEL(id) .phy_id = (id), .phy_id_mask = 0xFFFFFFF0
#define PHY_ID_MATCH_VENDOR(id) .phy_id = (id), .phy_id_mask = 0xFFFFFC00

#define module_phy_driver(drv)

#endif /* _MOCK_LINUX_PHY_H */
