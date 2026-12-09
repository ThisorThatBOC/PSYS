#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>

#define ROZMIAR_BUFORA 256
#define FIFO_PATH "/tmp/kolejka_fifo"

#define TYP_WEJSCIE 1
#define TYP_WYJSCIE 2
#define TYP_KONIEC  3

#ifndef SYMULACJA_EVENT_STORM
#define SYMULACJA_EVENT_STORM 0
#endif

typedef struct {
    int typ;
    char tekst[ROZMIAR_BUFORA];
} Wiadomosc;

void reader(void) {
    int fd;
    char bufor[ROZMIAR_BUFORA];
    Wiadomosc msg;

    printf("[READER, PID: %d] Oczekiwanie na procesy odbierajace (%s)...\n", (int)getpid(), FIFO_PATH);
    fd = open(FIFO_PATH, O_WRONLY);
    if (fd == -1) {
        perror("Blad open w trybie reader");
        exit(EXIT_FAILURE);
    }

    printf("=== Polaczono! Wpisz tekst (lub 'exit' / 'quit' / 'koniec' aby zakonczyc) ===\n\n");

    while (1) {
        printf("[READER, PID: %d] Wpisz > ", (int)getpid());
        fflush(stdout);

        if (fgets(bufor, ROZMIAR_BUFORA, stdin) == NULL) {
            break;
        }

        if (strncmp(bufor, "koniec\n", 7) == 0 || strncmp(bufor, "koniec\r\n", 8) == 0 ||
            strncmp(bufor, "exit\n", 5) == 0   || strncmp(bufor, "exit\r\n", 6) == 0 ||
            strncmp(bufor, "quit\n", 5) == 0   || strncmp(bufor, "quit\r\n", 6) == 0) {
            break;
        }

        memset(&msg, 0, sizeof(Wiadomosc));
        msg.typ = TYP_WEJSCIE;
        strncpy(msg.tekst, bufor, ROZMIAR_BUFORA - 1);
        msg.tekst[ROZMIAR_BUFORA - 1] = '\0';

        if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
            perror("Blad write w trybie reader");
            close(fd);
            exit(EXIT_FAILURE);
        }
    }

    memset(&msg, 0, sizeof(Wiadomosc));
    msg.typ = TYP_KONIEC;
    if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
        perror("Blad write (TYP_KONIEC) w trybie reader");
    }

    close(fd);
    printf("[READER] Zakonczono prace.\n");
}
void editor(void) {
    int fd;
    Wiadomosc msg;
    ssize_t odczytano;

    fd = open(FIFO_PATH, O_RDWR);
    if (fd == -1) {
        perror("Blad open w trybie editor");
        exit(EXIT_FAILURE);
    }

    printf("[EDITOR, PID: %d] Gotowy do pracy na kolejce %s (EVENT_STORM=%d)\n",
           (int)getpid(), FIFO_PATH, SYMULACJA_EVENT_STORM);

    while ((odczytano = read(fd, &msg, sizeof(Wiadomosc))) > 0) {
        if (odczytano != (ssize_t)sizeof(Wiadomosc)) {
            continue;
        }

        if (msg.typ == TYP_KONIEC) {
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad write (TYP_KONIEC) w trybie editor");
            }
            break;
        }

#if SYMULACJA_EVENT_STORM
        printf("[EDITOR - STORM] Przechwycono pakiet typ=%d: %s", msg.typ, msg.tekst);
        fflush(stdout);
        if (msg.tekst[0] != '\n' && msg.tekst[0] != '\r' && msg.tekst[0] != '\0') {
            msg.tekst[0] = 'x';
        }
        msg.typ = TYP_WYJSCIE;
        if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
            perror("Blad write w trybie editor");
            break;
        }
#else
        if (msg.typ == TYP_WEJSCIE) {
            if (msg.tekst[0] != '\n' && msg.tekst[0] != '\r' && msg.tekst[0] != '\0') {
                msg.tekst[0] = 'x';
            }
            msg.typ = TYP_WYJSCIE;
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad write w trybie editor");
                close(fd);
                exit(EXIT_FAILURE);
            }
        } else {
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad zwrotu pakietu w trybie editor");
                close(fd);
                exit(EXIT_FAILURE);
            }
            usleep(10000);
        }
#endif
    }

    if (odczytano == -1) {
        perror("Blad read w trybie editor");
        close(fd);
        exit(EXIT_FAILURE);
    }

    close(fd);
    printf("[EDITOR] Zakonczono prace.\n");
}
void writer(void) {
    int fd;
    Wiadomosc msg;
    ssize_t odczytano;

    fd = open(FIFO_PATH, O_RDWR);
    if (fd == -1) {
        perror("Blad open w trybie writer");
        exit(EXIT_FAILURE);
    }

    printf("[WRITER, PID: %d] Oczekiwanie na dane wyjsciowe z %s...\n\n", (int)getpid(), FIFO_PATH);

    while ((odczytano = read(fd, &msg, sizeof(Wiadomosc))) > 0) {
        if (odczytano != (ssize_t)sizeof(Wiadomosc)) {
            continue;
        }

        if (msg.typ == TYP_KONIEC) {
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad write (TYP_KONIEC) w trybie writer");
            }
            break;
        }

        if (msg.typ == TYP_WYJSCIE) {
            printf("[WRITER, PID: %d] Wynik > %s", (int)getpid(), msg.tekst);
            fflush(stdout);
        } else {
#if SYMULACJA_EVENT_STORM
            printf("[WRITER - STORM] Odsylam pakiet TYP_WEJSCIE bez opoznienia!\n");
            fflush(stdout);
#endif
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad zwrotu pakietu w trybie writer");
                close(fd);
                exit(EXIT_FAILURE);
            }
#if !SYMULACJA_EVENT_STORM
            usleep(10000);
#endif
        }
    }

    if (odczytano == -1) {
        perror("Blad read w trybie writer");
        close(fd);
        exit(EXIT_FAILURE);
    }
    usleep(100000);
    close(fd);

    if (unlink(FIFO_PATH) == -1 && errno != ENOENT) {
        perror("Blad unlink FIFO_PATH");
    }

    printf("[WRITER] Zakonczono prace i usunieto plik %s.\n", FIFO_PATH);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uzycie: %s <mode>\n", argv[0]);
        fprintf(stderr, "Dostepne tryby: reader | editor | writer\n");
        return EXIT_FAILURE;
    }

    if (mkfifo(FIFO_PATH, 0666) == -1 && errno != EEXIST) {
        perror("Blad mkfifo");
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
