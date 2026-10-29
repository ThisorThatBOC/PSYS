#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "wspolne.h"

void uruchom_klienta(int fd_zapis) {
    char bufor[ROZMIAR_BUFORA];

    printf("==== Czat miedzyprocesowy uruchomiony ====\n");
    printf("Wpisz wiadomosc (lub wpisz quit, aby zakonczyc):\n\n");

    while (1) {
        printf("[Klient PID: %d] Ty > ", (int)getpid());
        fflush(stdout);

        if (fgets(bufor, ROZMIAR_BUFORA, stdin) == NULL) {
            break;
        }

        if (strncmp(	bufor, "quit\n", 7) == 0 || strncmp(bufor, "koniec\r\n", 8) == 0) {
            printf("[Klient] Konczenie pracy...\n");
            break;
        }

        if (write(fd_zapis, bufor, strlen(bufor)) == -1) {
            perror("Blad zapisu do pipe");
            exit(EXIT_FAILURE);
        }

        usleep(50000);
    }
}
