/**
 * syscalls.c - Funzioni di sistema minimali per STM32
 */
#include <sys/stat.h>
#include <sys/times.h>
#include <errno.h>
#undef errno
extern int errno;

/* Variabili di ambiente (non usate ma richieste) */
char *__env[1] = { 0 };
char **environ = __env;

/* Funzione per chiudere un file (Dummy) */
int _close(int file) {
    return -1;
}

/* Funzione per spostarsi in un file (Dummy) */
int _lseek(int file, int ptr, int dir) {
    return 0;
}

/* Funzione per leggere da un file (Dummy) */
int _read(int file, char *ptr, int len) {
    return 0;
}

/* Funzione per ottenere lo stato di un file (Dummy) */
int _fstat(int file, struct stat *st) {
    st->st_mode = S_IFCHR;
    return 0;
}

/* Funzione per verificare se è un terminale (Dummy) */
int _isatty(int file) {
    return 1;
}

/* Funzione per scrivere su un file (Dummy) */
/* Questa è importante: serve a evitare errori durante l'uso di printf */
int _write(int file, char *ptr, int len) {
    return len;
}

/* Funzione per uscire dal programma (Dummy) */
void _exit(int status) {
    _write(1, "exit", 4);
    while (1) {
        ;
    }
}

/* Funzione per ottenere il Process ID (Dummy) */
int _getpid(void) {
    return 1;
}

/* Funzione per uccidere un processo (Dummy) */
int _kill(int pid, int sig) {
    errno = EINVAL;
    return -1;
}
