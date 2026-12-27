int msgctl(int i, int cmd, struct msqid_ds *d) { return (int)S3(msgctl, i, cmd, d); }
