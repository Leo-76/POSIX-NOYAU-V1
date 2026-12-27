int getresuid(uid_t *r, uid_t *e, uid_t *s) { return (int)S3(getresuid, r, e, s); }
