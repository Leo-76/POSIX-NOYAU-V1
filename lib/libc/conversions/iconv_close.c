int iconv_close(iconv_t c) { free(c); return 0; }
