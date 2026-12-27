int feholdexcept(fenv_t *e)
{
    fegetenv(e);
    feclearexcept(FE_ALL_EXCEPT);
    pose_mxcsr(mxcsr() | 0x1f80);                       /* pas de piege */
    return 0;
}
