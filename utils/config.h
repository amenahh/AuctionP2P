// config.h
// on definit les deuux psk il nya pas de sous reseau
#define LIAISON_IP {0xff02, 0, 0, 0, 0, 0, 0, 0x1}  // Multicast link-local (fixe)
#define LIAISON_PORT 12345

#define ENCHERE_IP {0xff0e, 0, 0, 0, 0, 0, 0, 0x1}  // Multicast global (fixe)
#define ENCHERE_PORT 12346