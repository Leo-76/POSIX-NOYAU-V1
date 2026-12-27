int getresgid(gid_t *r, gid_t *e, gid_t *s) { return (int)S3(getresgid, r, e, s); }
