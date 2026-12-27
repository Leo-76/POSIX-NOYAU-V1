int feclearexcept(int x)
{
    unsigned short e[14];
    x &= FE_ALL_EXCEPT;
    env_x87(e); e[2] &= ~x; pose_x87(e);       /* mot d'etat */
    pose_mxcsr(mxcsr() & ~x);
    return 0;
}
