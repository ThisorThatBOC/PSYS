#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define ROZMIAR_BUFORA 256

void proces_1_czytnik(int fd_zapis_p1) {
    char bufor[ROZMIAR_BUFORA];

    printf("=== Lancuch 3 procesow uruchomiony ===\n");
    printf("Wpisz tekst (lub 'koniec' aby zakonczyc):\n\n");

    while (1) {
        printf("[Proces 1 - Glowny, PID: %d] Wpisz > ", (int)getpid());
        fflush(stdout);

        if (fgets(bufor, ROZMIAR_BUFORA, stdin) == NULL) {
            break;
        }

        if (strncmp(bufor, "koniec\n", 7) == 0 || strncmp(bufor, "koniec\r\n", 8) == 0) {
            break;
        }

        if (write(fd_zapis_p1, bufor, strlen(bufor)) == -1) {
            perror("Blad write w Procesie 1");
            exit(EXIT_FAILURE);
        }

        usleep(100000);
    }
}


void proces_2_modyfikator(int fd_odczyt_p1, int fd_zapis_p2) {
    char bufor[ROZMIAR_BUFORA];
    ssize_t odczytano;

    while ((odczytano = read(fd_odczyt_p1, bufor, ROZMIAR_BUFORA - 1)) > 0) {
        bufor[odczytano] = '\0';

        if (odczytano > 0 && bufor[0] != '\n' && bufor[0] != '\r') {
            bufor[0] = 'x';
        }

        if (write(fd_zapis_p2, bufor, odczytano) == -1) {
            perror("Blad write w Procesie 2");
            exit(EXIT_FAILURE);
        }
    }

    if (odczytano == -1) {
        perror("Blad read w Procesie 2");
        exit(EXIT_FAILURE);
    }
}

void proces_3_wyswietlacz(int fd_odczyt_p2) {
    char bufor[ROZMIAR_BUFORA];
    ssize_t odczytano;

    while ((odczytano = read(fd_odczyt_p2, bufor, ROZMIAR_BUFORA - 1)) > 0) {
        bufor[odczytano] = '\0';
        printf("[Proces 3 - Potomek, PID: %d] Wynik > %s", (int)getpid(), bufor);
        fflush(stdout);
    }

    if (odczytano == -1) {
        perror("Blad read w Procesie 3");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    int pipe1[2];
    int pipe2[2];
    pid_t pid2, pid3;

    if (pipe(pipe1) == -1) {
        perror("Blad tworzenia pipe1");
        exit(EXIT_FAILURE);
    }

    if (pipe(pipe2) == -1) {
        perror("Blad tworzenia pipe2");
        exit(EXIT_FAILURE);
    }

    pid2 = fork();
    if (pid2 == -1) {
        perror("Blad fork dla Procesu 2");
        exit(EXIT_FAILURE);
    }

    if (pid2 == 0) {
        close(pipe1[1]);
        close(pipe2[0]);

        proces_2_modyfikator(pipe1[0], pipe2[1]);
        close(pipe1[0]);
        close(pipe2[1]);
        exit(EXIT_SUCCESS);
    }

    pid3 = fork();
    if (pid3 == -1) {
        perror("Blad fork dla Procesu 3");
        exit(EXIT_FAILURE);
    }

    if (pid3 == 0) {
        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[1]);

        proces_3_wyswietlacz(pipe2[0]);

        close(pipe2[0]);
        exit(EXIT_SUCCESS);
    }

    close(pipe1[0]);
    close(pipe2[0]);
    close(pipe2[1]);

    proces_1_czytnik(pipe1[1]);

    close(pipe1[1]);

    wait(NULL);
    wait(NULL);

    printf("[Proces 1 - Glowny] Wszystkie procesy potomne zakonczone. Koniec programu.\n");
    return 0;
}
