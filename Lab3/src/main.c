#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "wspolne.h"

int main(void) {
    int fd[2];
    pid_t pid;

    if (pipe(fd) == -1) {
        perror("Blad funkcji pipe");
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid == -1) {
        perror("Blad funkcji fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        close(fd[1]);
        
        uruchom_serwer(fd[0]);
        
        close(fd[0]);
        exit(EXIT_SUCCESS);
    } else {
        close(fd[0]);
        
        uruchom_klienta(fd[1]);
        
        close(fd[1]);
        wait(NULL);
    }

    return 0;
}
