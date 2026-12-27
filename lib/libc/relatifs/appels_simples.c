#define SIMPLE(n) int n##_l(int c, locale_t l) { return n(c); }
SIMPLE(isalnum) SIMPLE(isalpha) SIMPLE(isblank) SIMPLE(iscntrl) SIMPLE(isdigit) SIMPLE(isgraph)
SIMPLE(islower) SIMPLE(isprint) SIMPLE(ispunct) SIMPLE(isspace) SIMPLE(isupper) SIMPLE(isxdigit) SIMPLE(tolower) SIMPLE(toupper)
#define LARGE(n) int n##_l(wint_t c, locale_t l) { return n(c); }
LARGE(iswalnum) LARGE(iswalpha) LARGE(iswblank) LARGE(iswcntrl) LARGE(iswdigit) LARGE(iswgraph)
LARGE(iswlower) LARGE(iswprint) LARGE(iswpunct) LARGE(iswspace) LARGE(iswupper) LARGE(iswxdigit)
wint_t towlower_l(wint_t c, locale_t l) { return towlower(c); }
