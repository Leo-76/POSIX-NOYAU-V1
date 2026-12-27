int fesetexceptflag(const fexcept_t *f, int x)
{
    feclearexcept(x);
    pose_mxcsr(mxcsr() | (*f & x & FE_ALL_EXCEPT));     /* sans declencher de piege */
    return 0;
}
