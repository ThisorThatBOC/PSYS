#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "wspolne.h"

void uruchom_serwer(int fd_odczyt) {
    char bufor[ROZMIAR_BUFORA];
    ssize_t odczytano;

    while ((odczytano = read(fd_odczyt, bufor, ROZMIAR_BUFORA - 1)) > 0) {
        bufor[odczytano] = '\0';
        printf("[Serwer PID: %d] Odpowiada > %s", (int)getpid(), bufor);
        fflush(stdout);
    }

    if (odczytano == -1) {
        perror("Blad odczytu z pipe");
        exit(EXIT_FAILURE);
    }
}
