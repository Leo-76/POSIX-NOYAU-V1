int wcwidth(wchar_t c) { return !c ? 0 : iswprint(c) ? 1 : -1; }
