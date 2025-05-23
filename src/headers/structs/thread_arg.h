
typedef struct {
    int udp_sock;
    PeerList *peers;
    sale *sales_list;
    int *cmpt_sale;
    int *vente;
    time_t *last_enchere;
    message *msg;
    char buffer[MTU];
    struct sockaddr_in6 sender_addr;
} ThreadArgs;