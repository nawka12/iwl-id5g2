// SPDX-License-Identifier: GPL-2.0
/*
 * Intel's firmware limits 5 GHz to 20 MHz in Indonesia unless the BIOS answers
 * "enabled" to DSM function 2 (ENABLE_INDONESIA_5G2). Some BIOSes (Huawei
 * MDF-XX) do not answer at all. Fill in that one missing answer; a BIOS that
 * does answer is left alone, and so is the stock iwlwifi driver.
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kprobes.h>
#include <linux/module.h>

#define DSM_FUNC_ENABLE_INDONESIA_5G2	2
#define DSM_VALUE_INDONESIA_ENABLE	1

/* exported by iwlwifi; referencing it makes modprobe load iwlwifi first */
struct iwl_fw_runtime;
int iwl_bios_get_dsm(struct iwl_fw_runtime *fwrt, int func, u32 *value);

static int dsm_entry(struct kretprobe_instance *ri, struct pt_regs *regs)
{
	if ((u32)regs_get_kernel_argument(regs, 1) != DSM_FUNC_ENABLE_INDONESIA_5G2)
		return 1; /* not our question, skip the return handler */

	*(u32 **)ri->data = (u32 *)regs_get_kernel_argument(regs, 2);
	return 0;
}

static int dsm_return(struct kretprobe_instance *ri, struct pt_regs *regs)
{
	int ret = regs_return_value(regs);

	if (ret) {
		**(u32 **)ri->data = DSM_VALUE_INDONESIA_ENABLE;
		regs_set_return_value(regs, 0);
		pr_info("BIOS has no Indonesia 5.2 GHz setting (%d), enabling it\n", ret);
	}
	return 0;
}

static struct kretprobe dsm_probe = {
	.entry_handler	= dsm_entry,
	.handler	= dsm_return,
	.data_size	= sizeof(u32 *),
};

static int __init iwl_id5g2_init(void)
{
	dsm_probe.kp.addr = (kprobe_opcode_t *)iwl_bios_get_dsm;
	return register_kretprobe(&dsm_probe);
}

static void __exit iwl_id5g2_exit(void)
{
	unregister_kretprobe(&dsm_probe);
}

module_init(iwl_id5g2_init);
module_exit(iwl_id5g2_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("KayfaHaarukku");
MODULE_DESCRIPTION("Enable Intel Wi-Fi 5.2 GHz / 80 MHz in Indonesia when the BIOS lacks the setting");
MODULE_IMPORT_NS("IWLWIFI");
