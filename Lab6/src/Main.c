#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>

#define ROZMIAR_BUFORA 256
#define FIFO_1 "/tmp/kolejka_fifo_1"
#define FIFO_2 "/tmp/kolejka_fifo_2"

void reader(void) {
    int fd_zapis;
    char bufor[ROZMIAR_BUFORA];

    printf("[READER, PID: %d] Oczekiwanie na podlaczenie procesu editor (%s)...\n", (int)getpid(), FIFO_1);
    fd_zapis = open(FIFO_1, O_WRONLY);
    if (fd_zapis == -1) {
        perror("Blad open w trybie reader");
        exit(EXIT_FAILURE);
    }

    printf("=== Polaczono! Wpisz tekst (lub 'koniec' aby zakonczyc) ===\n\n");

    while (1) {
        printf("[READER, PID: %d] Wpisz > ", (int)getpid());
        fflush(stdout);

        if (fgets(bufor, ROZMIAR_BUFORA, stdin) == NULL) {
            break;
        }

        if (strncmp(bufor, "koniec\n", 7) == 0 || strncmp(bufor, "koniec\r\n", 8) == 0) {
            break;
        }

        if (write(fd_zapis, bufor, strlen(bufor)) == -1) {
            perror("Blad write w trybie reader");
            close(fd_zapis);
            exit(EXIT_FAILURE);
        }
    }

    close(fd_zapis);
    printf("[READER] Zakonczono prace i zamknieto kolejke.\n");
}

void editor(void) {
    int fd_odczyt;
    int fd_zapis;
    char bufor[ROZMIAR_BUFORA];
    ssize_t odczytano;

    printf("[EDITOR, PID: %d] Oczekiwanie na proces reader (%s)...\n", (int)getpid(), FIFO_1);
    fd_odczyt = open(FIFO_1, O_RDONLY);
    if (fd_odczyt == -1) {
        perror("Blad open (odczyt) w trybie editor");
        exit(EXIT_FAILURE);
    }

    printf("[EDITOR, PID: %d] Oczekiwanie na proces writer (%s)...\n", (int)getpid(), FIFO_2);
    fd_zapis = open(FIFO_2, O_WRONLY);
    if (fd_zapis == -1) {
        perror("Blad open (zapis) w trybie editor");
        close(fd_odczyt);
        exit(EXIT_FAILURE);
    }

    printf("[EDITOR] Polaczono obie kolejki. Przetwarzanie danych...\n");

    while ((odczytano = read(fd_odczyt, bufor, ROZMIAR_BUFORA - 1)) > 0) {
        bufor[odczytano] = '\0';

        if (bufor[0] != '\n' && bufor[0] != '\r') {
            bufor[0] = 'x';
        }

        if (write(fd_zapis, bufor, (size_t)odczytano) == -1) {
            perror("Blad write w trybie editor");
            close(fd_odczyt);
            close(fd_zapis);
            exit(EXIT_FAILURE);
        }
    }

    if (odczytano == -1) {
        perror("Blad read w trybie editor");
        close(fd_odczyt);
        close(fd_zapis);
        exit(EXIT_FAILURE);
    }

    close(fd_odczyt);
    close(fd_zapis);
    printf("[EDITOR] Otrzymano EOF. Zakonczono prace.\n");
}

void writer(void) {
    int fd_odczyt;
    char bufor[ROZMIAR_BUFORA];
    ssize_t odczytano;

    printf("[WRITER, PID: %d] Oczekiwanie na proces editor (%s)...\n", (int)getpid(), FIFO_2);
    fd_odczyt = open(FIFO_2, O_RDONLY);
    if (fd_odczyt == -1) {
        perror("Blad open w trybie writer");
        exit(EXIT_FAILURE);
    }

    printf("[WRITER] Polaczono. Oczekiwanie na dane...\n\n");

    while ((odczytano = read(fd_odczyt, bufor, ROZMIAR_BUFORA - 1)) > 0) {
        bufor[odczytano] = '\0';
        printf("[WRITER, PID: %d] Wynik > %s", (int)getpid(), bufor);
        fflush(stdout);
    }

    if (odczytano == -1) {
        perror("Blad read w trybie writer");
        close(fd_odczyt);
        exit(EXIT_FAILURE);
    }

    close(fd_odczyt);

    if (unlink(FIFO_1) == -1 && errno != ENOENT) {
        perror("Blad unlink FIFO_1");
    }
    if (unlink(FIFO_2) == -1 && errno != ENOENT) {
        perror("Blad unlink FIFO_2");
    }

    printf("[WRITER] Zakonczono prace i usunieto pliki FIFO.\n");
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uzycie: %s <mode>\n", argv[0]);
        fprintf(stderr, "Dostepne tryby:\n");
        fprintf(stderr, "  reader - czyta tekst z klawiatury i zapisuje do %s\n", FIFO_1);
        fprintf(stderr, "  editor - czyta z %s, zmienia 1. znak na 'x' i zapisuje do %s\n", FIFO_1, FIFO_2);
        fprintf(stderr, "  writer - czyta z %s i wypisuje wynik na ekran\n", FIFO_2);
        return EXIT_FAILURE;
    }

    if (mkfifo(FIFO_1, 0666) == -1 && errno != EEXIST) {
        perror("Blad mkfifo dla FIFO_1");
        return EXIT_FAILURE;
    }

    if (mkfifo(FIFO_2, 0666) == -1 && errno != EEXIST) {
        perror("Blad mkfifo dla FIFO_2");
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "reader") == 0) {
        reader();
    } else if (strcmp(argv[1], "editor") == 0) {
        editor();
    } else if (strcmp(argv[1], "writer") == 0) {
        writer();
    } else {
        fprintf(stderr, "Nieznany tryb: '%s'. Podaj: reader, editor lub writer.\n", argv[1]);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
