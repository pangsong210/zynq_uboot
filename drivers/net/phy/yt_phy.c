// SPDX-License-Identifier: GPL-2.0+
/*
* Driver for Motorcomm YT85XX PHYs for FMSH PSOC platform.
* Copyright (C) 2015 - 2022 FMSH, Inc.
*
* Meng Fanqiang<mengfanqiang@fmsh.com.cn>
*
* Add device tree analysis part to support forcing phy connect mode and tx clk delay setting in device tree file.
* to force phy connect mode and set tx clock delay, you must add the node blew in your device tree.
* for YT8521:
* xxxgmac0 {
*	  status = "okay";
*	  snps,reset-gpio = <&portc 0 GPIO_ACTIVE_LOW>;
*	  snps,reset-active-low;
*	  snps,reset-delays-us = <0 10000 100000>;
*	  
*	  phy-handle = <&phy0>;
*	  mdio@0 {
*		  compatible= "snps,dwmac-mdio";
*		  #address-cells = <1>;
*		  #size-cells = <0>;
*		  phy0: eth-phy@7 {
*			  reg = <7>;
*			  yt,phy-delay = <0xfc>;
*			  phy-connection-type = "rgmii-id"; 
*		  };
*	  };
*  };
* OR for YT8511 device tree:
* xxxgmac0 {
*	  status = "okay";
*	  snps,reset-gpio = <&portc 0 GPIO_ACTIVE_LOW>;
*	  snps,reset-active-low;
*	  snps,reset-delays-us = <0 10000 100000>;
*	  
*	  phy-handle = <&phy0>;
*	  mdio@0 {
*		  compatible= "snps,dwmac-mdio";
*		  #address-cells = <1>;
*		  #size-cells = <0>;
*		  phy0: eth-phy@7 {
*			  reg = <7>;
*			  yt,phy-delay = <0x8073>;
*		  };
*	  };
*  };
* 
* Based on Zhao Jianbo<zhaojianbo@fmsh.com.cn> origin version.
*/


#include <config.h>
#include <common.h>
#include <phy.h>
#include <dm.h>
#include <dm/of_access.h>
#include <linux/libfdt.h>
#include <linux/ioport.h>
#include <linux/ctype.h>
#include <linux/err.h>

DECLARE_GLOBAL_DATA_PTR;

#undef YT_DEBUG
//#define YT_DEBUG 1
#ifdef YT_DEBUG
#define yt_debug(fmt, args...)	printf(fmt, ##args)
#else
#define yt_debug(fmt, args...)
#endif



#define YT_PHY_8511_ID 0x0000010a
#define YT_PHY_8521_ID 0x0000011a
#define YT_PHY_8531_ID 0x4f51e91a


#define YT8511_DEBUG_ADDR_REG_OFFSET 0x1e
#define YT8511_DEBUG_DATA_REG_OFFSET 0x1f
#define YT8511_EXT_DELAY_REG_OFFSET 0xc

#define YT_PHY_ID_MASK		0xfffffff0

int yt_pht8511_delay_cfg(struct phy_device *phydev)
{
	int addr, delay;
	int retVal = 0;
	const char *str;
	const void *blob = gd->fdt_blob;
	int node = dev_of_offset(phydev->dev);
	
	addr = fdtdec_get_int(blob, node,"phy-handle", 0); 
	if(addr > 0)
	{
		addr = fdt_node_offset_by_phandle(blob, addr);
		yt_debug("phy node offset is 0x%x\n",addr);
		str = fdt_stringlist_get(blob, addr, "phy-connection-type", 0,NULL); 
		if((str == NULL) || (strcmp(str, "rgmii-id") != 0))
		{
			retVal = -1; 
			yt_debug("warning:Invalid phy-connection-type!\n");
		}
		else
		{
	
		}
		delay = fdtdec_get_int(blob, addr,"yt,phy-delay", -1);
		if(delay != -1)
		{
			phy_write(phydev, MDIO_DEVAD_NONE, YT8511_DEBUG_ADDR_REG_OFFSET,YT8511_EXT_DELAY_REG_OFFSET);
			phy_write(phydev, MDIO_DEVAD_NONE, YT8511_DEBUG_DATA_REG_OFFSET,delay);
			yt_debug("phy delay is 0x%x\n",delay);
		}
		else
		{
			yt_debug("warning:phy delay is invalid,delayVal[0x%x]!\n",delay);	
			retVal = -1;
		}	
	}
	else
	{
		yt_debug("warning:Invalid phyNode!\n");
		retVal = -1; 
	}
	return retVal;
}
int yt_pht8521_delay_cfg(struct phy_device *phydev)
{
	int addr, delay;
	int retVal = 0;
	int regVal = 0;
	const char *str;
	const void *blob = gd->fdt_blob;
	int node = dev_of_offset(phydev->dev);
	
	addr = fdtdec_get_int(blob, node,"phy-handle", 0); 
	if(addr > 0)
	{
		addr = fdt_node_offset_by_phandle(blob, addr);
		yt_debug("phy node offset is 0x%x\n",addr);
		
		str = fdt_stringlist_get(blob, addr, "phy-connection-type", 0,NULL); 
		if((str == NULL) || (strcmp(str, "rgmii-id") != 0))
		{
			retVal = -1; 
			yt_debug("warning:Invalid phy-connection-type!\n");
		}
		else
		{
			phy_write(phydev, MDIO_DEVAD_NONE, 0x1e,0xa001);
			regVal = phy_read(phydev, MDIO_DEVAD_NONE, 0x1f);
			regVal &= (~0x7);
			phy_write(phydev, MDIO_DEVAD_NONE, 0x1e,0xa001);
			phy_write(phydev, MDIO_DEVAD_NONE, 0x1f,regVal);
			yt_debug("phy-connection-type is force to rgmii-id\n");
		}
		
	   delay = fdtdec_get_int(blob, addr,"yt,phy-delay", -1);
		if(delay != -1)
		{
			phy_write(phydev, MDIO_DEVAD_NONE, 0X1E,0XA003);
			phy_write(phydev, MDIO_DEVAD_NONE, 0X1F,delay);
			yt_debug("phy delay is 0x%x\n",delay);
		}
		else
		{
			yt_debug("warning:phy delay is invalid,delayVal[0x%x]!\n",delay);	
			retVal = -1;
		}

	}
	else
	{
		yt_debug("warning:Invalid phyNode!\n");
		retVal = -1; 
	}
	return retVal;
}

static int ytphy8511_config(struct phy_device *phydev)
{
	genphy_config(phydev);
	yt_debug("yt_pht8511_delay_cfg\n");
	if(yt_pht8511_delay_cfg(phydev) == 0)
	{
		yt_debug("yt_pht8511_delay_cfg OK\n");
	}
	return 0;
}
static int ytphy8521_config(struct phy_device *phydev)
{

	mdelay(100);
	yt_debug("yt_pht8521_delay_cfg\n");
	if(yt_pht8521_delay_cfg(phydev) == 0)
	{
		yt_debug("yt_pht8521_delay_cfg OK\n");
	}
	mdelay(100);
	genphy_config(phydev);
	return 0;
}



static int ytphy8531_config(struct phy_device *phydev)
{

	mdelay(100);
	yt_debug("yt_pht8531_delay_cfg\n");
	if(yt_pht8521_delay_cfg(phydev) == 0)
	{
		yt_debug("yt_pht8531_delay_cfg OK\n");
	}
	mdelay(100);
	genphy_config(phydev);
	return 0;
}


static struct phy_driver ytphy8511_driver = {
	.uid = YT_PHY_8511_ID,
	.mask = YT_PHY_ID_MASK,
	.name = "YT8511 PHY",
	.features = PHY_GBIT_FEATURES,
	.config = &ytphy8511_config,
	.startup = &genphy_startup,
	.shutdown = &genphy_shutdown,
};

static struct phy_driver ytphy8521_driver = {
	.uid = YT_PHY_8521_ID,
	.mask = YT_PHY_ID_MASK,
	.name = "YT8521 PHY",
	.features = PHY_GBIT_FEATURES,
	.config = &ytphy8521_config,
	.startup = &genphy_startup,
	.shutdown = &genphy_shutdown,
};

static struct phy_driver ytphy8531_driver = {
	.uid = YT_PHY_8531_ID,
	.mask = YT_PHY_ID_MASK,
	.name = "YT8531 PHY",
	.features = PHY_GBIT_FEATURES,
	.config = &ytphy8521_config,
	.startup = &genphy_startup,
	.shutdown = &genphy_shutdown,
};


/*
	
static struct phy_driver ytphyXX_driver = {
	..
	..
	..
};

..
*/
int phy_yt_init(void)
{
	yt_debug("%s\n", __func__);
	phy_register(&ytphy8511_driver);
	phy_register(&ytphy8521_driver);
	phy_register(&ytphy8531_driver);

	return 0;
}


