unsigned short *seed48(unsigned short s[3]) { static unsigned short avant[3]; memcpy(avant, x48, sizeof x48); memcpy(x48, s, sizeof x48); reglage48(); return avant; }
