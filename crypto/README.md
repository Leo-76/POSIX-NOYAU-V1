# crypto

SHA-256, SHA-512, HMAC, PBKDF2 et ChaCha20-Poly1305, ecrits pour ce systeme d'apres les documents
publics (FIPS 180-4, RFC 2104, 8018 et 8439).

**Code pedagogique, non audite** : ne pas s'en servir pour proteger des donnees reelles. Aucune
precaution particuliere contre les canaux auxiliaires au-dela de la comparaison des etiquettes.

Les vecteurs de test publics sont verifies par `essai_crypto`.
