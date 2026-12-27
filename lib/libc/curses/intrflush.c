int intrflush(WINDOW *w, bool v) { if (v) qiflush(); else noqiflush(); return OK; }
