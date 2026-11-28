// SPDX-License-Identifier: GPL-2.0
/*
 * Bring-up helper: raise a *real* kernel exception a fixed number of
 * milliseconds after boot, so that the boot chain produces an expdb dump.
 *
 * Why a real exception and not panic()/sysrq:
 *   - sysrq 'c' and a plain panic() call are "software" resets.  The rest of
 *     the chain (BI2_ext/LK) may treat them as an ordinary reboot and never run
 *     the AEE dump path, so expdb stays empty.
 *   - A synchronous CPU exception (bad branch to address 0) goes through
 *     die()/oops_end() with a full backtrace, and with panic_on_oops=1 it
 *     escalates to panic().  Combined with panic_timeout > 0 that ends in
 *     emergency_restart() -> machine_restart() -> mtk_wdt_restart(), which
 *     issues a TOPRGU/WDT software reset.  The SoC comes back with a WDT reset
 *     reason and the boot chain dumps the previous kernel log to expdb.
 *
 * This is built-in (CONFIG_XAGA_PANIC=y) so it works before/without the
 * initramfs helpers, and it is armed as soon as the kernel reaches
 * late_initcalls.
 *
 * Tunables (kernel cmdline; built-in params use their bare names):
 *   xaga_panic_ms=15000       0 disables
 *   xaga_panic_reboot_s=3     panic_timeout used for the dying kernel
 */
#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/panic.h>
#include <linux/timer.h>

static unsigned int xaga_panic_ms = CONFIG_XAGA_PANIC_AFTER_MS;
module_param(xaga_panic_ms, uint, 0644);
MODULE_PARM_DESC(xaga_panic_ms, "ms after initcall to raise the exception (0 disables)");

/* panic() reboots by itself after this many seconds (0 = hang forever). */
static unsigned int xaga_panic_reboot_s = 3;
module_param(xaga_panic_reboot_s, uint, 0644);
MODULE_PARM_DESC(xaga_panic_reboot_s, "seconds panic() waits before emergency_restart()");

/*
 * A genuine branch to a NULL function pointer: prefetch abort at address 0,
 * "Unable to handle kernel NULL pointer dereference", with this function and
 * the timer callback in the backtrace.  -fno-delete-null-pointer-checks keeps
 * the call alive.
 */
static noinline void xaga_panic_crash(void)
{
	void (*bad_call)(void) = NULL;

	barrier();
	bad_call();
	/* not reached */
	unreachable();
}

static void xaga_panic_timer_fn(struct timer_list *t)
{
	pr_emerg("XAGA-PANIC: %u ms elapsed, raising a real exception for expdb\n",
		 xaga_panic_ms);

	/* make sure the oops escalates and that it reboots instead of hanging */
	panic_on_oops = 1;
	panic_timeout = xaga_panic_reboot_s;

	xaga_panic_crash();
}

static struct timer_list xaga_panic_timer;

static int __init xaga_panic_init(void)
{
	if (!xaga_panic_ms)
		return 0;

	pr_err("XAGA-PANIC: armed, exception in %u ms (panic reboot after %u s)\n",
	       xaga_panic_ms, xaga_panic_reboot_s);

	timer_setup(&xaga_panic_timer, xaga_panic_timer_fn, 0);
	mod_timer(&xaga_panic_timer, jiffies + msecs_to_jiffies(xaga_panic_ms));
	return 0;
}
/* late_initcall so the rest of the kernel has settled before we die */
late_initcall(xaga_panic_init);

MODULE_DESCRIPTION("deliberate kernel exception for bring-up expdb dumps");
MODULE_LICENSE("GPL");
