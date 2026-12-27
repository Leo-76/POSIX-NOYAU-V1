void call_once(once_flag *o, void (*f)(void)) { pthread_once(o, f); }
