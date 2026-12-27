int setlogmask(int m) { int ancien = masque; if (m) masque = m; return ancien; }
