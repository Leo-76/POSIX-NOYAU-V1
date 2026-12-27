void page_ref(void *v) { refs[(u64)v / PAGE]++; }
