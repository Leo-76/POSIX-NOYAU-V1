/* ---------- affichage ---------- */
int def_prog_mode(void) { return tcgetattr(E->e, &E->du_prog) ? ERR : OK; }
