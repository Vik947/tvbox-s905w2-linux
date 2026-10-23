// SPDX-License-Identifier: GPL-2.0
/*
 * Amlogic S4 (S905W2/S905Y4/S805X2) CPU clocks as an out-of-tree module.
 *
 * Port of the LibreELEC patch "clk: meson: s4-pll: add the CPU clocks"
 * (amlogic-0196, Christian Hewitt) to a standalone provider, so the stock
 * devmfc 6.18 kernel can scale the CPU without being rebuilt. The built-in
 * meson_sm has no command IDs for the S4 clock services, so the SMCs are
 * issued directly.
 *
 * On S4 the sys_pll and CPU clock registers can only be written from the
 * secure world. BL31 exposes:
 *   0x82000098  program sys_pll (sub-function in arg0)
 *   0x82000099  read/program the CPU clock tree (sub-function in arg0)
 *   0x82000088  CPU DVFS table index (silicon bin)
 * sys_pll CTRL0 stays readable, so its rate and lock bit are read directly.
 *
 * Device tree:
 *   cpu-clock-controller {
 *       compatible = "tvbox,s4-cpu-clkc";
 *       reg = <0x0 0xfe008000 0x0 0x4>;          // ANACTRL_SYSPLL_CTRL0
 *       clocks = <&xtal>, <&clkc_pll CLKID_FCLK_DIV2>, <&clkc_pll CLKID_FCLK_DIV3>;
 *       clock-names = "xtal", "fclk_div2", "fclk_div3";
 *       #clock-cells = <0>;                       // the clock is cpu_clk
 *   };
 */

#include <linux/arm-smccc.h>
#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>

#define SM_PLL_CLK			0x82000098
#define SM_CPU_CLK			0x82000099
#define SM_GET_DVFS_TABLE_INDEX		0x82000088

#define S4_SECID_SYS_DCO_PLL		0
#define S4_SECID_SYS_DCO_PLL_DIS	1
#define S4_SECID_SYS_PLL_OD		2
#define S4_SECID_CPU_CLK_SEL		6
#define S4_SECID_CPU_CLK_RD		7
#define S4_SECID_CPU_CLK_DYN		8

/* ANACTRL_SYSPLL_CTRL0 */
#define SYSPLL_M			GENMASK(7, 0)
#define SYSPLL_N			GENMASK(14, 10)
#define SYSPLL_OD_SHIFT			16
#define SYSPLL_OD			GENMASK(18, 16)
#define SYSPLL_EN			BIT(28)
#define SYSPLL_LOCK			BIT(31)

/* Layout of the CPU clock control register returned by S4_SECID_CPU_CLK_RD */
#define S4_CPU_CLK_FINAL_SEL		BIT(11)
#define S4_CPU_CLK_DYN_SEL		BIT(10)
#define S4_CPU_CLK_DYN1_SHIFT		16
#define S4_CPU_CLK_DYN_PREMUX		GENMASK(1, 0)
#define S4_CPU_CLK_DYN_POSTMUX		BIT(2)
#define S4_CPU_CLK_DYN_DIV		GENMASK(9, 4)

/* sys_pll output divider: the OPPs only need /1, /2 and /4 */
#define SYSPLL_OD_MAX			2

static void __iomem *syspll_ctrl0;

static unsigned long s4_smc(unsigned long fid, unsigned long a0,
			    unsigned long a1, unsigned long a2,
			    unsigned long a3)
{
	struct arm_smccc_res res;

	arm_smccc_smc(fid, a0, a1, a2, a3, 0, 0, 0, &res);

	return res.a0;
}

static u32 syspll_read(void)
{
	return readl(syspll_ctrl0);
}

/* sys_pll_dco ------------------------------------------------------------ */

static const struct {
	u8 m, n;
} s4_sys_pll_params[] = {
	{ 168, 1 },	/* DCO = 4032M */
	{ 184, 1 },	/* DCO = 4416M */
	{ 200, 1 },	/* DCO = 4800M */
	{ 216, 1 },	/* DCO = 5184M */
	{ 233, 1 },	/* DCO = 5592M */
	{ 234, 1 },	/* DCO = 5616M */
	{ 249, 1 },	/* DCO = 5976M */
	{ 125, 1 },	/* DCO = 3000M */
	{ 126, 1 },	/* DCO = 3024M */
	{ 134, 1 },	/* DCO = 3216M */
	{ 142, 1 },	/* DCO = 3408M */
	{ 150, 1 },	/* DCO = 3600M */
	{ 158, 1 },	/* DCO = 3792M */
	{ 159, 1 },	/* DCO = 3816M */
	{ 160, 1 },	/* DCO = 3840M */
	{ 163, 1 },	/* DCO = 3912M */
	{ 167, 1 },	/* DCO = 4008M */
};

static unsigned long dco_param_rate(int i, unsigned long parent_rate)
{
	return DIV_ROUND_UP_ULL((u64)parent_rate * s4_sys_pll_params[i].m,
				s4_sys_pll_params[i].n);
}

static int s4_sys_pll_dco_is_enabled(struct clk_hw *hw)
{
	u32 val = syspll_read();

	return (val & SYSPLL_EN) && (val & SYSPLL_LOCK);
}

static int s4_sys_pll_dco_wait_lock(void)
{
	u32 val;

	return readl_poll_timeout_atomic(syspll_ctrl0, val, val & SYSPLL_LOCK,
					 20, 100000);
}

static int s4_sys_pll_dco_enable(struct clk_hw *hw)
{
	u32 val = syspll_read();

	if (s4_sys_pll_dco_is_enabled(hw))
		return 0;

	s4_smc(SM_PLL_CLK, S4_SECID_SYS_DCO_PLL, FIELD_GET(SYSPLL_M, val),
	       FIELD_GET(SYSPLL_N, val), 0);

	return s4_sys_pll_dco_wait_lock();
}

static void s4_sys_pll_dco_disable(struct clk_hw *hw)
{
	s4_smc(SM_PLL_CLK, S4_SECID_SYS_DCO_PLL_DIS, 0, 0, 0);
}

static unsigned long s4_sys_pll_dco_recalc_rate(struct clk_hw *hw,
						unsigned long parent_rate)
{
	u32 val = syspll_read();
	unsigned int n = FIELD_GET(SYSPLL_N, val);

	if (!n)
		return 0;

	return DIV_ROUND_UP_ULL((u64)parent_rate * FIELD_GET(SYSPLL_M, val), n);
}

/* Highest table rate not above the request, else the lowest one */
static int s4_sys_pll_dco_determine_rate(struct clk_hw *hw,
					 struct clk_rate_request *req)
{
	unsigned long best = 0, lowest = ULONG_MAX, rate;
	int i;

	for (i = 0; i < ARRAY_SIZE(s4_sys_pll_params); i++) {
		rate = dco_param_rate(i, req->best_parent_rate);
		if (rate <= req->rate && rate > best)
			best = rate;
		if (rate < lowest)
			lowest = rate;
	}

	req->rate = best ?: lowest;

	return 0;
}

static int s4_sys_pll_dco_set_rate(struct clk_hw *hw, unsigned long rate,
				   unsigned long parent_rate)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(s4_sys_pll_params); i++)
		if (dco_param_rate(i, parent_rate) == rate)
			break;

	if (i == ARRAY_SIZE(s4_sys_pll_params))
		return -EINVAL;

	if (s4_sys_pll_dco_is_enabled(hw))
		s4_sys_pll_dco_disable(hw);

	s4_smc(SM_PLL_CLK, S4_SECID_SYS_DCO_PLL, s4_sys_pll_params[i].m,
	       s4_sys_pll_params[i].n, 0);

	return s4_sys_pll_dco_wait_lock();
}

static const struct clk_ops s4_sys_pll_dco_ops = {
	.recalc_rate	= s4_sys_pll_dco_recalc_rate,
	.determine_rate	= s4_sys_pll_dco_determine_rate,
	.set_rate	= s4_sys_pll_dco_set_rate,
	.is_enabled	= s4_sys_pll_dco_is_enabled,
	.enable		= s4_sys_pll_dco_enable,
	.disable	= s4_sys_pll_dco_disable,
};

static struct clk_hw s4_sys_pll_dco = {
	.init = &(struct clk_init_data){
		.name = "sys_pll_dco",
		.ops = &s4_sys_pll_dco_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "xtal",
		},
		.num_parents = 1,
		/* This clock feeds the CPU, avoid disabling it */
		.flags = CLK_IS_CRITICAL,
	},
};

/* sys_pll (power-of-two output divider) ---------------------------------- */

static unsigned long s4_sys_pll_recalc_rate(struct clk_hw *hw,
					    unsigned long parent_rate)
{
	return parent_rate >> FIELD_GET(SYSPLL_OD, syspll_read());
}

/* Exact or closest-below DCO rate and divider pair for the request */
static int s4_sys_pll_determine_rate(struct clk_hw *hw,
				     struct clk_rate_request *req)
{
	struct clk_hw *parent = clk_hw_get_parent(hw);
	unsigned long xtal = clk_hw_get_rate(clk_hw_get_parent(parent));
	unsigned long best = 0, best_dco = 0, rate, dco;
	int i, od;

	for (od = 0; od <= SYSPLL_OD_MAX; od++) {
		for (i = 0; i < ARRAY_SIZE(s4_sys_pll_params); i++) {
			dco = dco_param_rate(i, xtal);
			rate = dco >> od;
			if (rate <= req->rate && rate > best) {
				best = rate;
				best_dco = dco;
			}
		}
	}

	if (!best)
		return -EINVAL;

	req->rate = best;
	req->best_parent_hw = parent;
	req->best_parent_rate = best_dco;

	return 0;
}

static int s4_sys_pll_set_rate(struct clk_hw *hw, unsigned long rate,
			       unsigned long parent_rate)
{
	int od;

	for (od = 0; od <= SYSPLL_OD_MAX; od++)
		if ((parent_rate >> od) == rate)
			break;

	if (od > SYSPLL_OD_MAX)
		return -EINVAL;

	s4_smc(SM_PLL_CLK, S4_SECID_SYS_PLL_OD, SYSPLL_OD,
	       od << SYSPLL_OD_SHIFT, 0);

	return 0;
}

static const struct clk_ops s4_sys_pll_ops = {
	.recalc_rate	= s4_sys_pll_recalc_rate,
	.determine_rate	= s4_sys_pll_determine_rate,
	.set_rate	= s4_sys_pll_set_rate,
};

static struct clk_hw s4_sys_pll = {
	.init = &(struct clk_init_data){
		.name = "sys_pll",
		.ops = &s4_sys_pll_ops,
		.parent_hws = (const struct clk_hw *[]) { &s4_sys_pll_dco },
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

/* cpu_dyn_clk (glitch-free mux/divider from xtal, fclk_div2, fclk_div3) -- */

struct s4_cpu_dyn_param {
	u8 premux;
	u8 postmux;
	u8 div;
};

/* Settings used by the vendor firmware for the low CPU frequencies */
static const struct s4_cpu_dyn_param s4_cpu_dyn_params[] = {
	{ .premux = 0, .postmux = 0, .div = 0 },	/* 24M */
	{ .premux = 1, .postmux = 1, .div = 9 },	/* 100M */
	{ .premux = 1, .postmux = 1, .div = 3 },	/* 250M */
	{ .premux = 2, .postmux = 1, .div = 1 },	/* 333M */
	{ .premux = 1, .postmux = 1, .div = 1 },	/* 500M */
	{ .premux = 2, .postmux = 0, .div = 0 },	/* 666M */
	{ .premux = 1, .postmux = 0, .div = 0 },	/* 1G */
};

static u32 s4_cpu_clk_read(void)
{
	return s4_smc(SM_CPU_CLK, S4_SECID_CPU_CLK_RD, 0, 0, 0);
}

/* Settings of the dynamic clock half currently feeding the CPU */
static u32 s4_cpu_dyn_active(void)
{
	u32 val = s4_cpu_clk_read();

	if (val & S4_CPU_CLK_DYN_SEL)
		val >>= S4_CPU_CLK_DYN1_SHIFT;

	return val;
}

static unsigned long s4_cpu_dyn_param_rate(const struct s4_cpu_dyn_param *p,
					   unsigned long parent_rate)
{
	if (!p->postmux)
		return parent_rate;

	return DIV_ROUND_UP_ULL((u64)parent_rate, p->div + 1);
}

static const struct s4_cpu_dyn_param *
s4_cpu_dyn_find(struct clk_hw *hw, unsigned long rate, u8 index)
{
	struct clk_hw *parent = clk_hw_get_parent_by_index(hw, index);
	unsigned long parent_rate = clk_hw_get_rate(parent);
	int i;

	for (i = 0; i < ARRAY_SIZE(s4_cpu_dyn_params); i++) {
		const struct s4_cpu_dyn_param *p = &s4_cpu_dyn_params[i];

		if (p->premux == index &&
		    s4_cpu_dyn_param_rate(p, parent_rate) == rate)
			return p;
	}

	return NULL;
}

static unsigned long s4_cpu_dyn_recalc_rate(struct clk_hw *hw,
					    unsigned long parent_rate)
{
	u32 val = s4_cpu_dyn_active();
	struct s4_cpu_dyn_param p = {
		.postmux = FIELD_GET(S4_CPU_CLK_DYN_POSTMUX, val),
		.div = FIELD_GET(S4_CPU_CLK_DYN_DIV, val),
	};

	return s4_cpu_dyn_param_rate(&p, parent_rate);
}

static u8 s4_cpu_dyn_get_parent(struct clk_hw *hw)
{
	return FIELD_GET(S4_CPU_CLK_DYN_PREMUX, s4_cpu_dyn_active());
}

static int s4_cpu_dyn_determine_rate(struct clk_hw *hw,
				     struct clk_rate_request *req)
{
	const struct s4_cpu_dyn_param *best = NULL;
	unsigned long best_rate = 0;
	int i;

	for (i = 0; i < ARRAY_SIZE(s4_cpu_dyn_params); i++) {
		const struct s4_cpu_dyn_param *p = &s4_cpu_dyn_params[i];
		struct clk_hw *parent = clk_hw_get_parent_by_index(hw, p->premux);
		unsigned long rate;

		if (!parent)
			continue;

		rate = s4_cpu_dyn_param_rate(p, clk_hw_get_rate(parent));
		if (!best ||
		    abs_diff(rate, req->rate) < abs_diff(best_rate, req->rate)) {
			best = p;
			best_rate = rate;
		}
	}

	if (!best)
		return -EINVAL;

	req->best_parent_hw = clk_hw_get_parent_by_index(hw, best->premux);
	req->best_parent_rate = clk_hw_get_rate(req->best_parent_hw);
	req->rate = best_rate;

	return 0;
}

static int s4_cpu_dyn_set_rate_and_parent(struct clk_hw *hw,
					  unsigned long rate,
					  unsigned long parent_rate, u8 index)
{
	const struct s4_cpu_dyn_param *p = s4_cpu_dyn_find(hw, rate, index);

	if (!p)
		return -EINVAL;

	s4_smc(SM_CPU_CLK, S4_SECID_CPU_CLK_DYN, p->premux, p->postmux, p->div);

	return 0;
}

static int s4_cpu_dyn_set_rate(struct clk_hw *hw, unsigned long rate,
			       unsigned long parent_rate)
{
	return s4_cpu_dyn_set_rate_and_parent(hw, rate, parent_rate,
					      s4_cpu_dyn_get_parent(hw));
}

static int s4_cpu_dyn_set_parent(struct clk_hw *hw, u8 index)
{
	u32 val = s4_cpu_dyn_active();

	s4_smc(SM_CPU_CLK, S4_SECID_CPU_CLK_DYN, index,
	       FIELD_GET(S4_CPU_CLK_DYN_POSTMUX, val),
	       FIELD_GET(S4_CPU_CLK_DYN_DIV, val));

	return 0;
}

static const struct clk_ops s4_cpu_dyn_ops = {
	.recalc_rate		= s4_cpu_dyn_recalc_rate,
	.determine_rate		= s4_cpu_dyn_determine_rate,
	.set_rate		= s4_cpu_dyn_set_rate,
	.get_parent		= s4_cpu_dyn_get_parent,
	.set_parent		= s4_cpu_dyn_set_parent,
	.set_rate_and_parent	= s4_cpu_dyn_set_rate_and_parent,
};

static struct clk_hw s4_cpu_dyn_clk = {
	.init = &(struct clk_init_data){
		.name = "cpu_dyn_clk",
		.ops = &s4_cpu_dyn_ops,
		.parent_data = (const struct clk_parent_data []) {
			{ .fw_name = "xtal", },
			{ .fw_name = "fclk_div2", },
			{ .fw_name = "fclk_div3", },
		},
		.num_parents = 3,
	},
};

/* cpu_clk (final mux between cpu_dyn_clk and sys_pll) -------------------- */

static u8 s4_cpu_clk_get_parent(struct clk_hw *hw)
{
	return !!(s4_cpu_clk_read() & S4_CPU_CLK_FINAL_SEL);
}

static int s4_cpu_clk_set_parent(struct clk_hw *hw, u8 index)
{
	s4_smc(SM_CPU_CLK, S4_SECID_CPU_CLK_SEL, S4_CPU_CLK_FINAL_SEL,
	       index ? S4_CPU_CLK_FINAL_SEL : 0, 0);

	return 0;
}

static int s4_cpu_clk_determine_rate(struct clk_hw *hw,
				     struct clk_rate_request *req)
{
	return clk_mux_determine_rate_flags(hw, req, CLK_MUX_ROUND_CLOSEST);
}

static const struct clk_ops s4_cpu_clk_ops = {
	.get_parent	= s4_cpu_clk_get_parent,
	.set_parent	= s4_cpu_clk_set_parent,
	.determine_rate	= s4_cpu_clk_determine_rate,
};

static struct clk_hw s4_cpu_clk = {
	.init = &(struct clk_init_data){
		.name = "cpu_clk",
		.ops = &s4_cpu_clk_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s4_cpu_dyn_clk,
			&s4_sys_pll,
		},
		.num_parents = 2,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static int s4_sys_pll_notifier_cb(struct notifier_block *nb,
				  unsigned long event, void *data)
{
	switch (event) {
	case PRE_RATE_CHANGE:
		/* Run the CPU from the dynamic clock while sys_pll relocks */
		clk_hw_set_parent(&s4_cpu_clk, &s4_cpu_dyn_clk);
		udelay(100);
		return NOTIFY_OK;

	case POST_RATE_CHANGE:
		clk_hw_set_parent(&s4_cpu_clk, &s4_sys_pll);
		udelay(100);
		return NOTIFY_OK;

	default:
		return NOTIFY_DONE;
	}
}

static struct notifier_block s4_sys_pll_nb = {
	.notifier_call = s4_sys_pll_notifier_cb,
};

static int s4_cpuclk_probe(struct platform_device *pdev)
{
	struct clk_hw *hws[] = {
		&s4_sys_pll_dco, &s4_sys_pll, &s4_cpu_dyn_clk, &s4_cpu_clk,
	};
	struct device *dev = &pdev->dev;
	struct resource res;
	struct clk *clk;
	int i, ret;

	/* clkc_pll already owns this range, so map it without claiming it */
	ret = of_address_to_resource(dev->of_node, 0, &res);
	if (ret)
		return ret;

	syspll_ctrl0 = devm_ioremap(dev, res.start, resource_size(&res));
	if (!syspll_ctrl0)
		return -ENOMEM;

	dev_info(dev, "bin %ld, sys_pll ctrl0 %#010x, cpu clk ctrl %#010x\n",
		 (long)s4_smc(SM_GET_DVFS_TABLE_INDEX, 0, 0, 0, 0),
		 syspll_read(), s4_cpu_clk_read());

	for (i = 0; i < ARRAY_SIZE(hws); i++) {
		ret = devm_clk_hw_register(dev, hws[i]);
		if (ret)
			return dev_err_probe(dev, ret, "failed to register %s\n",
					     clk_hw_get_name(hws[i]));
	}

	ret = devm_of_clk_add_hw_provider(dev, of_clk_hw_simple_get,
					  &s4_cpu_clk);
	if (ret)
		return ret;

	clk = devm_clk_hw_get_clk(dev, &s4_sys_pll, "dvfs");
	if (IS_ERR(clk))
		return PTR_ERR(clk);

	ret = devm_clk_notifier_register(dev, clk, &s4_sys_pll_nb);
	if (ret)
		return dev_err_probe(dev, ret,
				     "failed to register the sys_pll notifier\n");

	/*
	 * The bootloader leaves the dynamic clock on xtal; set it to 1GHz so
	 * the CPU is not parked at 24MHz while sys_pll relocks.
	 */
	clk = devm_clk_hw_get_clk(dev, &s4_cpu_dyn_clk, "dvfs");
	if (IS_ERR(clk))
		return PTR_ERR(clk);

	ret = clk_set_rate(clk, 1000000000);
	if (ret)
		return dev_err_probe(dev, ret,
				     "failed to set the cpu_dyn_clk rate\n");

	dev_info(dev, "cpu_clk %lu Hz from %s\n", clk_hw_get_rate(&s4_cpu_clk),
		 clk_hw_get_name(clk_hw_get_parent(&s4_cpu_clk)));

	return 0;
}

static const struct of_device_id s4_cpuclk_match[] = {
	{ .compatible = "tvbox,s4-cpu-clkc" },
	{}
};
MODULE_DEVICE_TABLE(of, s4_cpuclk_match);

static struct platform_driver s4_cpuclk_driver = {
	.probe = s4_cpuclk_probe,
	.driver = {
		.name = "s4-cpuclk",
		.of_match_table = s4_cpuclk_match,
		/* The clocks are static and the CPU depends on them */
		.suppress_bind_attrs = true,
	},
};
module_platform_driver(s4_cpuclk_driver);

MODULE_DESCRIPTION("Amlogic S4 CPU clocks through the secure monitor");
MODULE_LICENSE("GPL");
