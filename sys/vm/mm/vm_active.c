void vm_active(u64 *pml4) { __asm__ volatile("mov %0,%%cr3" :: "r"(pml4) : "memory"); }
