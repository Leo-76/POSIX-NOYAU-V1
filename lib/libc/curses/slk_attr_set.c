int slk_attr_set(attr_t a, short p, void *o) { return slk_attrset((a & ~A_COLOR) | COLOR_PAIR(p)); }
