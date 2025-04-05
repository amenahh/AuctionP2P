#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "../utils/struct_mess.h"

int main()
{
    message m = processus_consensus_mess1(123, "Hello", "Signature");
    char buffer[sizeof(message)];
    struct2buf(m, buffer);
    message m2 = buf2struct(buffer);
    print_message(m2);
    printf("------------------\n");
    message m3 = rejoindre_enchere_mess1();
    char buffer2[sizeof(message)];
    struct2buf(m3, buffer2);
    message m4 = buf2struct(buffer2);
    print_message(m4);
    printf("------------------\n");
    message m5 = rejoindre_enchere_mess3(123, (uint16_t[8]){0, 1, 2, 3, 4, 5, 6, 7}, 8080);
    char buffer3[sizeof(message)];
    struct2buf(m5, buffer3);
    message m6 = buf2struct(buffer3);
    print_message(m6);
    printf("------------------\n");
    return 0;
}