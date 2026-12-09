#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#define ROZMIAR_BUFORA 256
#define FIFO_PATH "/tmp/kolejka_fifo"

#define TYP_WEJSCIE 1
#define TYP_WYJSCIE 2
#define TYP_KONIEC  3

#ifndef F_GETPIPE_SZ
#define F_GETPIPE_SZ 1032
#endif

typedef struct {
    int typ;
    char tekst[ROZMIAR_BUFORA];
} Wiadomosc;
void losowe_opoznienie(const char *tryb) {
    double sekundy = ((double)rand() / (double)RAND_MAX) * 2.0;
    unsigned int mikrosekundy = (unsigned int)(sekundy * 1000000.0);

    printf("[%s] Losowe opoznienie: %.3f s...\n", tryb, sekundy);
    fflush(stdout);
    usleep(mikrosekundy);
}
void monitoruj_kolejke(const char *tryb, int fd) {
    int bajty = 0;
    int pojemnosc = fcntl(fd, F_GETPIPE_SZ);
    int rozmiar_pakietu = (int)sizeof(Wiadomosc);

    if (pojemnosc <= 0) {
        pojemnosc = 65536;
    }

    if (ioctl(fd, FIONREAD, &bajty) == 0) {
        printf("[%s] [FIFO: %d / %d pakietow | %d / %d B]\n",
               tryb,
               bajty / rozmiar_pakietu,
               pojemnosc / rozmiar_pakietu,
               bajty,
               pojemnosc);
        fflush(stdout);
    }
}

int czy_komenda_wyjscia(const char *linia) {
    return (strcmp(linia, "exit") == 0   || strcmp(linia, "exit\n") == 0   || strcmp(linia, "exit\r\n") == 0 ||
            strcmp(linia, "quit") == 0   || strcmp(linia, "quit\n") == 0   || strcmp(linia, "quit\r\n") == 0 ||
            strcmp(linia, "koniec") == 0 || strcmp(linia, "koniec\n") == 0 || strcmp(linia, "koniec\r\n") == 0);
}
void reader(int tryb_wolny) {
    int fd;
    int interaktywny;
    int licznik = 0;
    char bufor[ROZMIAR_BUFORA];
    Wiadomosc msg;

    interaktywny = isatty(STDIN_FILENO);

    printf("[READER, PID: %d] Oczekiwanie na odbiorcow (%s), slow=%d...\n",
           (int)getpid(), FIFO_PATH, tryb_wolny);
    fd = open(FIFO_PATH, O_WRONLY);
    if (fd == -1) {
        perror("Blad open w trybie reader");
        exit(EXIT_FAILURE);
    }

    if (interaktywny) {
        printf("=== Polaczono! Wpisz tekst (lub 'exit' / 'quit' aby zakonczyc) ===\n\n");
    }

    while (1) {
        if (interaktywny) {
            printf("[READER, PID: %d] Wpisz > ", (int)getpid());
            fflush(stdout);
        }

        if (fgets(bufor, ROZMIAR_BUFORA, stdin) == NULL) {
            break;
        }

        if (czy_komenda_wyjscia(bufor)) {
            printf("[READER] Wykryto komende zakonczenia.\n");
            break;
        }

        if (tryb_wolny) {
            losowe_opoznienie("READER");
        }

        memset(&msg, 0, sizeof(Wiadomosc));
        msg.typ = TYP_WEJSCIE;
        strncpy(msg.tekst, bufor, ROZMIAR_BUFORA - 1);
        msg.tekst[ROZMIAR_BUFORA - 1] = '\0';

        licznik++;
        if (!interaktywny && (licznik == 1 || licznik % 50 == 0)) {
            printf("[READER] Wysylam pakiet #%d... ", licznik);
            monitoruj_kolejke("READER", fd);
        }

        if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
            perror("Blad write w trybie reader");
            close(fd);
            exit(EXIT_FAILURE);
        }

        if (interaktywny) {
            monitoruj_kolejke("READER", fd);
        }
    }

    memset(&msg, 0, sizeof(Wiadomosc));
    msg.typ = TYP_KONIEC;
    if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
        perror("Blad write (TYP_KONIEC) w trybie reader");
    }

    close(fd);
    printf("[READER] Zakonczono prace (wyslano lacznie %d linii).\n", licznik);
}
void editor(int tryb_wolny) {
    int fd;
    int przetworzono = 0;
    Wiadomosc msg;
    ssize_t odczytano;

    fd = open(FIFO_PATH, O_RDWR);
    if (fd == -1) {
        perror("Blad open w trybie editor");
        exit(EXIT_FAILURE);
    }

    printf("[EDITOR, PID: %d] Gotowy na %s (slow=%d, rozmiar ramki=%lu B)\n",
           (int)getpid(), FIFO_PATH, tryb_wolny, (unsigned long)sizeof(Wiadomosc));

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

        if (msg.typ == TYP_WEJSCIE) {
            if (tryb_wolny) {
                losowe_opoznienie("EDITOR");
            }

            if (msg.tekst[0] != '\n' && msg.tekst[0] != '\r' && msg.tekst[0] != '\0') {
                msg.tekst[0] = 'x';
            }
            msg.typ = TYP_WYJSCIE;

            przetworzono++;
            if (przetworzono == 1 || przetworzono % 50 == 0 || tryb_wolny) {
                monitoruj_kolejke("EDITOR", fd);
            }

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
    }

    if (odczytano == -1) {
        perror("Blad read w trybie editor");
        close(fd);
        exit(EXIT_FAILURE);
    }

    close(fd);
    printf("[EDITOR] Zakonczono prace (przetworzono %d pakietow).\n", przetworzono);
}
void writer(int tryb_wolny) {
    int fd;
    int odebrano = 0;
    Wiadomosc msg;
    ssize_t odczytano;

    fd = open(FIFO_PATH, O_RDWR);
    if (fd == -1) {
        perror("Blad open w trybie writer");
        exit(EXIT_FAILURE);
    }

    printf("[WRITER, PID: %d] Oczekiwanie na dane z %s (slow=%d)...\n\n",
           (int)getpid(), FIFO_PATH, tryb_wolny);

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
            if (tryb_wolny) {
                losowe_opoznienie("WRITER");
            }

            odebrano++;
            printf("[WRITER #%d] Wynik > %s", odebrano, msg.tekst);
            if (odebrano % 50 == 0 || tryb_wolny) {
                monitoruj_kolejke("WRITER", fd);
            }
            fflush(stdout);
        } else {
            if (write(fd, &msg, sizeof(Wiadomosc)) == -1) {
                perror("Blad zwrotu pakietu w trybie writer");
                close(fd);
                exit(EXIT_FAILURE);
            }
            usleep(10000);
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

    printf("[WRITER] Zakonczono prace (odebrano %d pakietow) i usunieto %s.\n",
           odebrano, FIFO_PATH);
}

int main(int argc, char *argv[]) {
    int tryb_wolny = 0;

    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Uzycie: %s <mode> [slow]\n", argv[0]);
        fprintf(stderr, "  <mode>: reader | editor | writer\n");
        fprintf(stderr, "  [slow]: opcjonalnie wlacza losowe opoznienie 0.0-2.0 s\n");
        return EXIT_FAILURE;
    }

    if (argc == 3) {
        if (strcmp(argv[2], "slow") == 0) {
            tryb_wolny = 1;
        } else {
            fprintf(stderr, "Nieznany drugi parametr: '%s'. Uzyj 'slow'.\n", argv[2]);
            return EXIT_FAILURE;
        }
    }

    srand((unsigned int)(time(NULL) ^ getpid()));

    if (mkfifo(FIFO_PATH, 0666) == -1 && errno != EEXIST) {
        perror("Blad mkfifo");
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "reader") == 0) {
        reader(tryb_wolny);
    } else if (strcmp(argv[1], "editor") == 0) {
        editor(tryb_wolny);
    } else if (strcmp(argv[1], "writer") == 0) {
        writer(tryb_wolny);
    } else {
        fprintf(stderr, "Nieznany tryb: '%s'. Podaj: reader, editor lub writer.\n", argv[1]);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
