struct passwd *getpwuid(uid_t u) { return cherche_pw(NULL, u); }
