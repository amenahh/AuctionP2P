#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "../headers/messages.h"
#include <string.h>

int main(void)
{
    char bigbuff[1500 * 2];
    int r;
    // int total;
    message *msgs = processus_consensus_mess4(1, "Message", "signature");
    for (int i = 0; i < 2; i++)
    {
        printf("**** Message %d *****\n", i);
        printf("------ Avant buffer : ------\n");
        print_message(&msgs[i]);
        printf("----- Apres buffer :----- \n");
        char buffer[1500];
        struct2buf(msgs[i], buffer);
        message m = buf2struct(buffer, &r);
        print_message(&m);
        printf("taille message %d : %d \n", i, r);
        printf("---------------------\n");
    }
    int total = structs2buf(msgs, 2, bigbuff);
    printf("Taille du buffer avec toute les structures : %d \n", total);
    printf("------------------------------------------------------------------\n");
    int count;
    message *msgs2 = buf2structs(bigbuff, &count, total);
    printf("Nombre de messages : %d\n ", count);

    for (int i = 0; i < 2; i++)
    {
        printf("**** Message %d *****\n", i);
        printf("------ Avant buffer : ------\n");
        print_message(&msgs2[i]);
        printf("----- Apres buffer :----- \n");
        char buffer[1500];
        struct2buf(msgs2[i], buffer);
        int len = 0;
        message *m = buf2struct(buffer, &len);
        print_message(&m);
        printf("---------------------\n");
    }

    return 0;
}
