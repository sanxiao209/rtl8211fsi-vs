// SPDX-License-Identifier: GPL-2.0+
/*
 * Unit tests for drivers/net/phy/realtek.c
 *
 * The production source is compiled in directly (all functions are static)
 * against lightweight mocks of the kernel PHY API so the tests can run in
 * user-space without a kernel build tree.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Pull in the driver source — it sees the mock headers via -I flags. */
#include "../realtek.c"

/* ------------------------------------------------------------------ */
/*  Helpers                                                            */
/* ------------------------------------------------------------------ */

static struct phy_device *new_phydev(void)
{
	static struct phy_device dev;
	memset(&dev, 0, sizeof(dev));
	return &dev;
}

#define RUN_TEST(fn)                          \
	do {                                  \
		mock_reset();                 \
		mock_genphy_config_aneg_ret = 0; \
		mock_genphy_read_status_ret = 0; \
		mock_genphy_resume_ret = 0;   \
		printf("  %-50s", #fn);       \
		fn();                         \
		printf("PASS\n");             \
		pass++;                       \
	} while (0)

static int pass;

/* ================================================================== */
/*  1. Page read / write                                               */
/* ================================================================== */

static void test_read_page(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0, RTL821x_PAGE_SELECT, 0x07);
	assert(rtl821x_read_page(p) == 0x07);
}

static void test_write_page(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl821x_write_page(p, 0xa43) == 0);
	assert(mock_get_reg(0, RTL821x_PAGE_SELECT) == 0xa43);
}

/* ================================================================== */
/*  2. Interrupt acknowledge                                           */
/* ================================================================== */

static void test_rtl8201_ack_interrupt_ok(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0, RTL8201F_ISR, 0x1234);
	assert(rtl8201_ack_interrupt(p) == 0);
}

static void test_rtl8201_ack_interrupt_err(void)
{
	struct phy_device *p = new_phydev();
	mock_last_err = -5;
	assert(rtl8201_ack_interrupt(p) == -5);
}

static void test_rtl821x_ack_interrupt_ok(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0, RTL821x_INSR, 0xAB);
	assert(rtl821x_ack_interrupt(p) == 0);
}

static void test_rtl821x_ack_interrupt_err(void)
{
	struct phy_device *p = new_phydev();
	mock_last_err = -3;
	assert(rtl821x_ack_interrupt(p) == -3);
}

static void test_rtl8211f_ack_interrupt_ok(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa43, RTL8211F_INSR, 0xFF);
	assert(rtl8211f_ack_interrupt(p) == 0);
}

static void test_rtl8211f_ack_interrupt_err(void)
{
	struct phy_device *p = new_phydev();
	mock_last_err = -1;
	assert(rtl8211f_ack_interrupt(p) == -1);
}

/* ================================================================== */
/*  3. Interrupt config                                                */
/* ================================================================== */

static void test_rtl8201_config_intr_enable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_ENABLED;
	assert(rtl8201_config_intr(p) == 0);
	int val = mock_get_reg(0x7, RTL8201F_IER);
	assert(val == (BIT(13) | BIT(12) | BIT(11)));
}

static void test_rtl8201_config_intr_disable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_DISABLED;
	assert(rtl8201_config_intr(p) == 0);
	assert(mock_get_reg(0x7, RTL8201F_IER) == 0);
}

static void test_rtl8211b_config_intr_enable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_ENABLED;
	assert(rtl8211b_config_intr(p) == 0);
	assert(mock_get_reg(0, RTL821x_INER) == RTL8211B_INER_INIT);
}

static void test_rtl8211b_config_intr_disable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_DISABLED;
	assert(rtl8211b_config_intr(p) == 0);
	assert(mock_get_reg(0, RTL821x_INER) == 0);
}

static void test_rtl8211e_config_intr_enable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_ENABLED;
	assert(rtl8211e_config_intr(p) == 0);
	assert(mock_get_reg(0, RTL821x_INER) == RTL8211E_INER_LINK_STATUS);
}

static void test_rtl8211e_config_intr_disable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_DISABLED;
	assert(rtl8211e_config_intr(p) == 0);
	assert(mock_get_reg(0, RTL821x_INER) == 0);
}

static void test_rtl8211f_config_intr_enable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_ENABLED;
	assert(rtl8211f_config_intr(p) == 0);
	assert(mock_get_reg(0xa42, RTL821x_INER) == RTL8211F_INER_LINK_STATUS);
}

static void test_rtl8211f_config_intr_disable(void)
{
	struct phy_device *p = new_phydev();
	p->interrupts = PHY_INTERRUPT_DISABLED;
	assert(rtl8211f_config_intr(p) == 0);
	assert(mock_get_reg(0xa42, RTL821x_INER) == 0);
}

/* ================================================================== */
/*  4. Config init                                                     */
/* ================================================================== */

static void test_rtl8211c_config_init(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl8211c_config_init(p) == 0);
	int val = mock_get_reg(0, MII_CTRL1000);
	assert(val & CTL1000_ENABLE_MASTER);
	assert(val & CTL1000_AS_MASTER);
}

static void test_rtl8211f_config_init_rgmii(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII;
	assert(rtl8211f_config_init(p) == 0);
	/* TX delay should be cleared */
	int tx = mock_get_reg(0xd08, 0x11);
	assert((tx & RTL8211F_TX_DELAY) == 0);
	/* RX delay should be cleared */
	int rx = mock_get_reg(0xd08, 0x15);
	assert((rx & RTL8211F_RX_DELAY) == 0);
}

static void test_rtl8211f_config_init_rgmii_id(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_ID;
	assert(rtl8211f_config_init(p) == 0);
	int tx = mock_get_reg(0xd08, 0x11);
	assert(tx & RTL8211F_TX_DELAY);
	int rx = mock_get_reg(0xd08, 0x15);
	assert(rx & RTL8211F_RX_DELAY);
}

static void test_rtl8211f_config_init_rgmii_rxid(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_RXID;
	assert(rtl8211f_config_init(p) == 0);
	int tx = mock_get_reg(0xd08, 0x11);
	assert((tx & RTL8211F_TX_DELAY) == 0);
	int rx = mock_get_reg(0xd08, 0x15);
	assert(rx & RTL8211F_RX_DELAY);
}

static void test_rtl8211f_config_init_rgmii_txid(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_TXID;
	assert(rtl8211f_config_init(p) == 0);
	int tx = mock_get_reg(0xd08, 0x11);
	assert(tx & RTL8211F_TX_DELAY);
	int rx = mock_get_reg(0xd08, 0x15);
	assert((rx & RTL8211F_RX_DELAY) == 0);
}

static void test_rtl8211f_config_init_non_rgmii(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_MII;
	assert(rtl8211f_config_init(p) == 0);
}

static void test_rtl8211f_config_init_tx_err(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_ID;
	/* Inject an error for phy_modify_paged_changed */
	mock_paged_changed = -22;  /* -EINVAL */
	assert(rtl8211f_config_init(p) == -22);
}

static void test_rtl8211e_config_init_rgmii(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII;
	assert(rtl8211e_config_init(p) == 0);
}

static void test_rtl8211e_config_init_rgmii_id(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_ID;
	assert(rtl8211e_config_init(p) == 0);
}

static void test_rtl8211e_config_init_rgmii_rxid(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_RXID;
	assert(rtl8211e_config_init(p) == 0);
}

static void test_rtl8211e_config_init_rgmii_txid(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_RGMII_TXID;
	assert(rtl8211e_config_init(p) == 0);
}

static void test_rtl8211e_config_init_non_rgmii(void)
{
	struct phy_device *p = new_phydev();
	p->interface = PHY_INTERFACE_MODE_MII;
	assert(rtl8211e_config_init(p) == 0);
}

static void test_rtl8366rb_config_init(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl8366rb_config_init(p) == 0);
	int val = mock_get_reg(0, RTL8366RB_POWER_SAVE);
	assert(val & RTL8366RB_POWER_SAVE_ON);
}

static void test_rtl8366rb_config_init_err(void)
{
	struct phy_device *p = new_phydev();
	mock_last_err = -5;
	assert(rtl8366rb_config_init(p) == -5);
}

static void test_rtl9010a_config_init(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl9010a_config_init(p) == 0);
	assert(p->autoneg == AUTONEG_DISABLE);
	assert(p->speed == SPEED_1000);
	assert(p->duplex == DUPLEX_FULL);
}

/* ================================================================== */
/*  5. Autoneg config                                                  */
/* ================================================================== */

static void test_rtl8211_config_aneg_100_no_autoneg(void)
{
	struct phy_device *p = new_phydev();
	p->speed = SPEED_100;
	p->autoneg = AUTONEG_DISABLE;
	assert(rtl8211_config_aneg(p) == 0);
	assert(mock_get_reg(0, 0x17) == 0x2138);
	assert(mock_get_reg(0, 0x0e) == 0x0260);
}

static void test_rtl8211_config_aneg_other(void)
{
	struct phy_device *p = new_phydev();
	p->speed = SPEED_1000;
	p->autoneg = AUTONEG_ENABLE;
	assert(rtl8211_config_aneg(p) == 0);
	assert(mock_get_reg(0, 0x17) == 0x2108);
	assert(mock_get_reg(0, 0x0e) == 0x0000);
}

static void test_rtl8211_config_aneg_genphy_fail(void)
{
	struct phy_device *p = new_phydev();
	mock_genphy_config_aneg_ret = -1;
	assert(rtl8211_config_aneg(p) == -1);
}

static void test_rtl822x_config_aneg_enable(void)
{
	struct phy_device *p = new_phydev();
	p->autoneg = AUTONEG_ENABLE;
	linkmode_set_bit(ETHTOOL_LINK_MODE_2500baseT_Full_BIT, p->advertising);
	assert(rtl822x_config_aneg(p) == 0);
}

static void test_rtl822x_config_aneg_disable(void)
{
	struct phy_device *p = new_phydev();
	p->autoneg = AUTONEG_DISABLE;
	assert(rtl822x_config_aneg(p) == 0);
}

static void test_rtl9010a_config_aneg(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl9010a_config_aneg(p) == 0);
}

/* ================================================================== */
/*  6. Speed / status reading                                          */
/* ================================================================== */

static void test_rtlgen_get_speed_no_link(void)
{
	struct phy_device *p = new_phydev();
	p->link = 0;
	assert(rtlgen_get_speed(p) == 0);
}

static void test_rtlgen_get_speed_10(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0000);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_10);
}

static void test_rtlgen_get_speed_100(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0010);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_100);
}

static void test_rtlgen_get_speed_1000(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0020);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_1000);
}

static void test_rtlgen_get_speed_2500(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0210);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_2500);
}

static void test_rtlgen_get_speed_5000(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0220);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_5000);
}

static void test_rtlgen_get_speed_10000(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0200);
	assert(rtlgen_get_speed(p) == 0);
	assert(p->speed == SPEED_10000);
}

static void test_rtlgen_get_speed_read_err(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_last_err = -5;
	assert(rtlgen_get_speed(p) == -5);
}

static void test_rtlgen_read_status_ok(void)
{
	struct phy_device *p = new_phydev();
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0020);
	assert(rtlgen_read_status(p) == 0);
	assert(p->speed == SPEED_1000);
}

static void test_rtlgen_read_status_genphy_fail(void)
{
	struct phy_device *p = new_phydev();
	mock_genphy_read_status_ret = -7;
	assert(rtlgen_read_status(p) == -7);
}

static void test_rtl822x_read_status_autoneg_on(void)
{
	struct phy_device *p = new_phydev();
	p->autoneg = AUTONEG_ENABLE;
	p->link = 1;
	/* Set lpadv with 2500FULL bit set */
	mock_set_reg(0xa5d, 0x13, RTL_LPADV_2500FULL | RTL_LPADV_5000FULL);
	mock_set_reg(0xa43, 0x12, 0x0210);
	assert(rtl822x_read_status(p) == 0);
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_2500baseT_Full_BIT, p->lp_advertising));
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_5000baseT_Full_BIT, p->lp_advertising));
}

static void test_rtl822x_read_status_autoneg_off(void)
{
	struct phy_device *p = new_phydev();
	p->autoneg = AUTONEG_DISABLE;
	p->link = 1;
	mock_set_reg(0xa43, 0x12, 0x0010);
	assert(rtl822x_read_status(p) == 0);
	assert(p->speed == SPEED_100);
}

static void test_rtl822x_read_status_lpadv_err(void)
{
	struct phy_device *p = new_phydev();
	p->autoneg = AUTONEG_ENABLE;
	mock_last_err = -3;
	assert(rtl822x_read_status(p) == -3);
}

static void test_rtl9010a_read_status_1000_linked(void)
{
	struct phy_device *p = new_phydev();
	p->speed = SPEED_1000;
	/* reg 0x01: link status bit 2 set */
	mock_set_reg(0, 0x01, 0x0004);
	/* reg 0x0a: local (bit13) + remote (bit12) */
	mock_set_reg(0, 0x0a, 0x3000);
	assert(rtl9010a_read_status(p) == 0);
	assert(p->link == 1);
}

static void test_rtl9010a_read_status_1000_no_link(void)
{
	struct phy_device *p = new_phydev();
	p->speed = SPEED_1000;
	mock_set_reg(0, 0x01, 0x0000);
	mock_set_reg(0, 0x0a, 0x3000);
	assert(rtl9010a_read_status(p) == 0);
	assert(p->link == 0);
}

static void test_rtl9010a_read_status_100_linked(void)
{
	struct phy_device *p = new_phydev();
	p->speed = SPEED_100;
	mock_set_reg(0, 0x01, 0x0004);
	/* page 0xa64 reg 0x17: local bit2 + remote bit10 */
	mock_set_reg(0xa64, 0x17, 0x0404);
	assert(rtl9010a_read_status(p) == 0);
	assert(p->link == 1);
}

static void test_rtl9010a_read_status_genphy_fail(void)
{
	struct phy_device *p = new_phydev();
	mock_genphy_read_status_ret = -2;
	assert(rtl9010a_read_status(p) == -2);
}

/* ================================================================== */
/*  7. MMD read / write                                                */
/* ================================================================== */

static void test_rtlgen_read_mmd_eee_able(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa5c, 0x12, 0x42);
	int ret = rtlgen_read_mmd(p, MDIO_MMD_PCS, MDIO_PCS_EEE_ABLE);
	assert(ret == 0x42);
}

static void test_rtlgen_read_mmd_eee_adv(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa5d, 0x10, 0x55);
	int ret = rtlgen_read_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_ADV);
	assert(ret == 0x55);
}

static void test_rtlgen_read_mmd_eee_lpable(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa5d, 0x11, 0x77);
	int ret = rtlgen_read_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_LPABLE);
	assert(ret == 0x77);
}

static void test_rtlgen_read_mmd_unsupported(void)
{
	struct phy_device *p = new_phydev();
	int ret = rtlgen_read_mmd(p, 0, 0);
	assert(ret == -EOPNOTSUPP);
}

static void test_rtlgen_write_mmd_eee_adv(void)
{
	struct phy_device *p = new_phydev();
	int ret = rtlgen_write_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_ADV, 0x99);
	assert(ret == 0);
	assert(mock_get_reg(0xa5d, 0x10) == 0x99);
}

static void test_rtlgen_write_mmd_unsupported(void)
{
	struct phy_device *p = new_phydev();
	int ret = rtlgen_write_mmd(p, 0, 0, 0);
	assert(ret == -EOPNOTSUPP);
}

static void test_rtl822x_read_mmd_eee_able2(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa6e, 0x16, 0xAB);
	int ret = rtl822x_read_mmd(p, MDIO_MMD_PCS, MDIO_PCS_EEE_ABLE2);
	assert(ret == 0xAB);
}

static void test_rtl822x_read_mmd_eee_adv2(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa6d, 0x12, 0xCD);
	int ret = rtl822x_read_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_ADV2);
	assert(ret == 0xCD);
}

static void test_rtl822x_read_mmd_eee_lpable2(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa6d, 0x10, 0xEF);
	int ret = rtl822x_read_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_LPABLE2);
	assert(ret == 0xEF);
}

static void test_rtl822x_read_mmd_falls_through(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa5c, 0x12, 0x11);
	int ret = rtl822x_read_mmd(p, MDIO_MMD_PCS, MDIO_PCS_EEE_ABLE);
	assert(ret == 0x11);
}

static void test_rtl822x_write_mmd_eee_adv2(void)
{
	struct phy_device *p = new_phydev();
	int ret = rtl822x_write_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_ADV2, 0xBB);
	assert(ret == 0);
	assert(mock_get_reg(0xa6d, 0x12) == 0xBB);
}

static void test_rtl822x_write_mmd_falls_through(void)
{
	struct phy_device *p = new_phydev();
	int ret = rtl822x_write_mmd(p, MDIO_MMD_AN, MDIO_AN_EEE_ADV, 0x22);
	assert(ret == 0);
	assert(mock_get_reg(0xa5d, 0x10) == 0x22);
}

/* ================================================================== */
/*  8. Features                                                        */
/* ================================================================== */

static void test_rtl822x_get_features_all(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa61, 0x13,
		     RTL_SUPPORTS_2500FULL | RTL_SUPPORTS_5000FULL | RTL_SUPPORTS_10000FULL);
	assert(rtl822x_get_features(p) == 0);
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_2500baseT_Full_BIT, p->supported));
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_5000baseT_Full_BIT, p->supported));
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_10000baseT_Full_BIT, p->supported));
}

static void test_rtl822x_get_features_none(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa61, 0x13, 0);
	assert(rtl822x_get_features(p) == 0);
	assert(!linkmode_test_bit(ETHTOOL_LINK_MODE_2500baseT_Full_BIT, p->supported));
}

static void test_rtl822x_get_features_read_err(void)
{
	struct phy_device *p = new_phydev();
	mock_last_err = -9;
	assert(rtl822x_get_features(p) == -9);
}

static void test_rtl9010a_get_features(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl9010a_get_features(p) == 0);
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_100baseT1_Full_BIT, p->supported));
	assert(linkmode_test_bit(ETHTOOL_LINK_MODE_1000baseT1_Full_BIT, p->supported));
}

/* ================================================================== */
/*  9. Match / 2.5Gbps support                                        */
/* ================================================================== */

static void test_rtlgen_supports_2_5gbps_yes(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa61, 0x13, RTL_SUPPORTS_2500FULL);
	assert(rtlgen_supports_2_5gbps(p) == 1);
}

static void test_rtlgen_supports_2_5gbps_no(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0xa61, 0x13, 0);
	assert(rtlgen_supports_2_5gbps(p) == 0);
}

static void test_rtlgen_match_phy_device_yes(void)
{
	struct phy_device *p = new_phydev();
	p->phy_id = RTL_GENERIC_PHYID;
	mock_set_reg(0xa61, 0x13, 0);  /* no 2.5G */
	assert(rtlgen_match_phy_device(p) == 1);
}

static void test_rtlgen_match_phy_device_no_wrong_id(void)
{
	struct phy_device *p = new_phydev();
	p->phy_id = 0xDEADBEEF;
	mock_set_reg(0xa61, 0x13, 0);
	assert(rtlgen_match_phy_device(p) == 0);
}

static void test_rtlgen_match_phy_device_no_2_5g(void)
{
	struct phy_device *p = new_phydev();
	p->phy_id = RTL_GENERIC_PHYID;
	mock_set_reg(0xa61, 0x13, RTL_SUPPORTS_2500FULL);
	assert(rtlgen_match_phy_device(p) == 0);
}

static void test_rtl8226_match_phy_device_yes(void)
{
	struct phy_device *p = new_phydev();
	p->phy_id = RTL_GENERIC_PHYID;
	mock_set_reg(0xa61, 0x13, RTL_SUPPORTS_2500FULL);
	assert(rtl8226_match_phy_device(p) == 1);
}

static void test_rtl8226_match_phy_device_no(void)
{
	struct phy_device *p = new_phydev();
	p->phy_id = RTL_GENERIC_PHYID;
	mock_set_reg(0xa61, 0x13, 0);
	assert(rtl8226_match_phy_device(p) == 0);
}

/* ================================================================== */
/*  10. Suspend / resume                                               */
/* ================================================================== */

static void test_rtl8211b_suspend(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl8211b_suspend(p) == 0);
	assert(mock_get_reg(0, MII_MMD_DATA) & BIT(9));
}

static void test_rtl8211b_resume(void)
{
	struct phy_device *p = new_phydev();
	mock_set_reg(0, MII_MMD_DATA, BIT(9));
	assert(rtl8211b_resume(p) == 0);
	assert(mock_get_reg(0, MII_MMD_DATA) == 0);
}

static void test_rtl821x_resume_ok(void)
{
	struct phy_device *p = new_phydev();
	assert(rtl821x_resume(p) == 0);
}

static void test_rtl821x_resume_fail(void)
{
	struct phy_device *p = new_phydev();
	mock_genphy_resume_ret = -11;
	assert(rtl821x_resume(p) == -11);
}

static void test_rtlgen_resume_ok(void)
{
	struct phy_device *p = new_phydev();
	assert(rtlgen_resume(p) == 0);
}

static void test_rtlgen_resume_fail(void)
{
	struct phy_device *p = new_phydev();
	mock_genphy_resume_ret = -4;
	int ret = rtlgen_resume(p);
	assert(ret == -4);
}

/* ================================================================== */
/*  11. Driver table sanity                                            */
/* ================================================================== */

static void test_driver_table_count(void)
{
	int count = sizeof(realtek_drvs) / sizeof(realtek_drvs[0]);
	assert(count == 14);
}

static void test_driver_table_names(void)
{
	assert(strcmp(realtek_drvs[0].name, "RTL8201CP Ethernet") == 0);
	assert(strcmp(realtek_drvs[5].name, "RTL8211C Gigabit Ethernet") == 0);
	assert(strcmp(realtek_drvs[8].name, "RTL8211F Gigabit Ethernet") == 0);
}

/* ================================================================== */
/*  main                                                               */
/* ================================================================== */

int main(void)
{
	pass = 0;
	printf("Running realtek.c unit tests...\n\n");

	printf("[Page read/write]\n");
	RUN_TEST(test_read_page);
	RUN_TEST(test_write_page);

	printf("\n[Interrupt acknowledge]\n");
	RUN_TEST(test_rtl8201_ack_interrupt_ok);
	RUN_TEST(test_rtl8201_ack_interrupt_err);
	RUN_TEST(test_rtl821x_ack_interrupt_ok);
	RUN_TEST(test_rtl821x_ack_interrupt_err);
	RUN_TEST(test_rtl8211f_ack_interrupt_ok);
	RUN_TEST(test_rtl8211f_ack_interrupt_err);

	printf("\n[Interrupt config]\n");
	RUN_TEST(test_rtl8201_config_intr_enable);
	RUN_TEST(test_rtl8201_config_intr_disable);
	RUN_TEST(test_rtl8211b_config_intr_enable);
	RUN_TEST(test_rtl8211b_config_intr_disable);
	RUN_TEST(test_rtl8211e_config_intr_enable);
	RUN_TEST(test_rtl8211e_config_intr_disable);
	RUN_TEST(test_rtl8211f_config_intr_enable);
	RUN_TEST(test_rtl8211f_config_intr_disable);

	printf("\n[Config init]\n");
	RUN_TEST(test_rtl8211c_config_init);
	RUN_TEST(test_rtl8211f_config_init_rgmii);
	RUN_TEST(test_rtl8211f_config_init_rgmii_id);
	RUN_TEST(test_rtl8211f_config_init_rgmii_rxid);
	RUN_TEST(test_rtl8211f_config_init_rgmii_txid);
	RUN_TEST(test_rtl8211f_config_init_non_rgmii);
	RUN_TEST(test_rtl8211f_config_init_tx_err);
	RUN_TEST(test_rtl8211e_config_init_rgmii);
	RUN_TEST(test_rtl8211e_config_init_rgmii_id);
	RUN_TEST(test_rtl8211e_config_init_rgmii_rxid);
	RUN_TEST(test_rtl8211e_config_init_rgmii_txid);
	RUN_TEST(test_rtl8211e_config_init_non_rgmii);
	RUN_TEST(test_rtl8366rb_config_init);
	RUN_TEST(test_rtl8366rb_config_init_err);
	RUN_TEST(test_rtl9010a_config_init);

	printf("\n[Autoneg config]\n");
	RUN_TEST(test_rtl8211_config_aneg_100_no_autoneg);
	RUN_TEST(test_rtl8211_config_aneg_other);
	RUN_TEST(test_rtl8211_config_aneg_genphy_fail);
	RUN_TEST(test_rtl822x_config_aneg_enable);
	RUN_TEST(test_rtl822x_config_aneg_disable);
	RUN_TEST(test_rtl9010a_config_aneg);

	printf("\n[Speed / status]\n");
	RUN_TEST(test_rtlgen_get_speed_no_link);
	RUN_TEST(test_rtlgen_get_speed_10);
	RUN_TEST(test_rtlgen_get_speed_100);
	RUN_TEST(test_rtlgen_get_speed_1000);
	RUN_TEST(test_rtlgen_get_speed_2500);
	RUN_TEST(test_rtlgen_get_speed_5000);
	RUN_TEST(test_rtlgen_get_speed_10000);
	RUN_TEST(test_rtlgen_get_speed_read_err);
	RUN_TEST(test_rtlgen_read_status_ok);
	RUN_TEST(test_rtlgen_read_status_genphy_fail);
	RUN_TEST(test_rtl822x_read_status_autoneg_on);
	RUN_TEST(test_rtl822x_read_status_autoneg_off);
	RUN_TEST(test_rtl822x_read_status_lpadv_err);
	RUN_TEST(test_rtl9010a_read_status_1000_linked);
	RUN_TEST(test_rtl9010a_read_status_1000_no_link);
	RUN_TEST(test_rtl9010a_read_status_100_linked);
	RUN_TEST(test_rtl9010a_read_status_genphy_fail);

	printf("\n[MMD read/write]\n");
	RUN_TEST(test_rtlgen_read_mmd_eee_able);
	RUN_TEST(test_rtlgen_read_mmd_eee_adv);
	RUN_TEST(test_rtlgen_read_mmd_eee_lpable);
	RUN_TEST(test_rtlgen_read_mmd_unsupported);
	RUN_TEST(test_rtlgen_write_mmd_eee_adv);
	RUN_TEST(test_rtlgen_write_mmd_unsupported);
	RUN_TEST(test_rtl822x_read_mmd_eee_able2);
	RUN_TEST(test_rtl822x_read_mmd_eee_adv2);
	RUN_TEST(test_rtl822x_read_mmd_eee_lpable2);
	RUN_TEST(test_rtl822x_read_mmd_falls_through);
	RUN_TEST(test_rtl822x_write_mmd_eee_adv2);
	RUN_TEST(test_rtl822x_write_mmd_falls_through);

	printf("\n[Features]\n");
	RUN_TEST(test_rtl822x_get_features_all);
	RUN_TEST(test_rtl822x_get_features_none);
	RUN_TEST(test_rtl822x_get_features_read_err);
	RUN_TEST(test_rtl9010a_get_features);

	printf("\n[Match / 2.5Gbps support]\n");
	RUN_TEST(test_rtlgen_supports_2_5gbps_yes);
	RUN_TEST(test_rtlgen_supports_2_5gbps_no);
	RUN_TEST(test_rtlgen_match_phy_device_yes);
	RUN_TEST(test_rtlgen_match_phy_device_no_wrong_id);
	RUN_TEST(test_rtlgen_match_phy_device_no_2_5g);
	RUN_TEST(test_rtl8226_match_phy_device_yes);
	RUN_TEST(test_rtl8226_match_phy_device_no);

	printf("\n[Suspend / resume]\n");
	RUN_TEST(test_rtl8211b_suspend);
	RUN_TEST(test_rtl8211b_resume);
	RUN_TEST(test_rtl821x_resume_ok);
	RUN_TEST(test_rtl821x_resume_fail);
	RUN_TEST(test_rtlgen_resume_ok);
	RUN_TEST(test_rtlgen_resume_fail);

	printf("\n[Driver table]\n");
	RUN_TEST(test_driver_table_count);
	RUN_TEST(test_driver_table_names);

	printf("\n===================================\n");
	printf("All %d tests passed.\n", pass);
	return 0;
}
