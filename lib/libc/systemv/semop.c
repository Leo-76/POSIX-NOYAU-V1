int semop(int i, struct sembuf *op, size_t n) { return (int)S3(semop, i, op, n); }
