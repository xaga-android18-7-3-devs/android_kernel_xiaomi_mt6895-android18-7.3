// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek GKI compatibility shim.
 *
 * A handful of vendor drivers still call helpers that the vendor 5.10 tree
 * exported from the core but a stock GKI kernel does not export:
 *
 *   compat_alloc_user_space()   cameraisp / jpeg / ccu / vcu / vow compat ioctls
 *   dcache_clean_poc()          mediatek-drm panic scanout flush
 *   get_task_exe_file()         MobiCore executable-path hashing
 *   kernfs_get_parent()         mi_thermal_interface class lookup
 *
 * Provide them from a module instead of adding EXPORT_SYMBOL()s to the core,
 * so the kernel image keeps exactly the GKI export set and the vendor modules
 * can be loaded on an unmodified GKI kernel.  Everything used here is either
 * inline or exported by GKI itself (kernfs_get, get_file_rcu).
 */

#include <linux/module.h>
#include <linux/compat.h>
#include <linux/fs.h>
#include <linux/kernfs.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/uaccess.h>
#include <asm/barrier.h>
#include <asm/cacheflush.h>
#include <asm/ptrace.h>
#include <asm/sysreg.h>

void __user *compat_alloc_user_space(unsigned long len)
{
	void __user *ptr;

	/* If len would occupy more than half of the entire compat space... */
	if (unlikely(len > (((compat_uptr_t)~0) >> 1)))
		return NULL;

	ptr = (void __user *)user_stack_pointer(task_pt_regs(current)) - len;

	if (unlikely(!access_ok(ptr, len)))
		return NULL;

	return ptr;
}
EXPORT_SYMBOL_GPL(compat_alloc_user_space);

void dcache_clean_poc(unsigned long start, unsigned long end)
{
	u64 ctr = read_sysreg(ctr_el0);
	unsigned long line = 4UL << ((ctr >> 16) & 0xf);
	unsigned long addr;

	if (end <= start)
		return;

	for (addr = start & ~(line - 1); addr < end; addr += line)
		asm volatile("dc cvac, %0" : : "r" (addr) : "memory");

	dsb(sy);
	isb();
}
EXPORT_SYMBOL_GPL(dcache_clean_poc);

struct file *get_task_exe_file(struct task_struct *task)
{
	struct file *exe_file = NULL;
	struct mm_struct *mm;

	task_lock(task);
	mm = task->mm;
	if (mm && !(task->flags & PF_KTHREAD)) {
		rcu_read_lock();
		exe_file = get_file_rcu(&mm->exe_file);
		rcu_read_unlock();
	}
	task_unlock(task);

	return exe_file;
}
EXPORT_SYMBOL_GPL(get_task_exe_file);

struct kernfs_node *kernfs_get_parent(struct kernfs_node *kn)
{
	struct kernfs_node *parent;

	if (!kn)
		return NULL;

	parent = rcu_dereference(kn->__parent);
	if (parent)
		kernfs_get(parent);

	return parent;
}
EXPORT_SYMBOL_GPL(kernfs_get_parent);

MODULE_DESCRIPTION("MediaTek GKI compatibility shim");
MODULE_LICENSE("GPL");
