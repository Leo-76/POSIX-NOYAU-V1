/* ---------- char16_t, char32_t et formes a etat interne ---------- */
size_t mbrtoc32(char32_t *d, const char *s, size_t n, mbstate_t *e) { wchar_t w; size_t r = mbrtowc(&w, s ? s : "", s ? n : 1, e); if (s && d && r != (size_t)-2 && r != (size_t)-1) *d = w; return r; }
