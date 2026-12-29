/* la charge moyenne sur 1, 5 et 15 minutes ; rend le nombre de valeurs */
int getloadavg(double v[], int n)
{
    struct host_load_info h;
    mach_msg_type_number_t c = HOST_LOAD_INFO_COUNT;
    if (n < 0 || host_statistics(mach_host_self(), HOST_LOAD_INFO, (host_info_t)&h, &c) != KERN_SUCCESS) return -1;
    if (n > 3) n = 3;
    for (int i = 0; i < n; i++) v[i] = (double)h.avenrun[i] / LOAD_SCALE;
    return n;
}
