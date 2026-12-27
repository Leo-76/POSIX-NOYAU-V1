struct entree { u32 ino; char nom[NAME_MAX + 1]; };     /* 64 octets ; ino 0 = case libre */

time_t maintenant(void) { return heure_boot + (tics + heure_frac) / HZ; }
