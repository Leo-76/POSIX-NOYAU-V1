int feupdateenv(const fenv_t *e)
{
    int leve = fetestexcept(FE_ALL_EXCEPT);
    fesetenv(e);
    return feraiseexcept(leve);
}
