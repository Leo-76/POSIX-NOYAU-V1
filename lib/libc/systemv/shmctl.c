int shmctl(int i, int cmd, struct shmid_ds *d) { return (int)S3(shmctl, i, cmd, d); }
