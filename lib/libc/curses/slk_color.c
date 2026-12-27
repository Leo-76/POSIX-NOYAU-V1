int slk_color(short p) { return slk_attrset((slk_a & ~A_COLOR) | COLOR_PAIR(p)); }
