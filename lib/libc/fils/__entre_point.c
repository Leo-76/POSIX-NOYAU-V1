/* autour d'un appel bloquant : l'annulation recue pendant l'attente agit aussitot */
void __entre_point(void) { MOI->dans_point++; __point_annulation(); }
