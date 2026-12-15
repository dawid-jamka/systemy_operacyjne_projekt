#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

// Pomocnicza operacja P (opuszczenie semafora) lokalnie dla loggera
static int lock_log(int sem_id, int sem_num) {
    if (sem_id < 0) return 0;
    //SEM_UNDO ochrona przed deadlockiem, gdyby proces zakonczyl sie z opuszczonym semaforem
    struct sembuf op = {(unsigned short)sem_num, -1, SEM_UNDO};
    while (semop(sem_id, &op, 1) == -1) {
        //Obsluga sygnalu od innego procesu
        if (errno == EINTR) continue;
        if (errno == EIDRM || errno == EINVAL) return -1;
        fprintf(stderr, "[errno=%d] ", errno);
        perror("Blad semop (lock_log)");
        return -1;
    }
    return 0;
}

// Pomocnicza operacja V (podniesienie semafora) lokalnie dla loggera
static void unlock_log(int sem_id, int sem_num) {
    if (sem_id < 0) return;
    struct sembuf op = {(unsigned short)sem_num, 1, SEM_UNDO};
    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) continue;
        if (errno == EIDRM || errno == EINVAL) return;
        fprintf(stderr, "[errno=%d] ", errno);
        perror("Blad semop (unlock_log)");
        return;
    }
}
void logger_init(void) {
    FILE *file = fopen(LOG_FILE, "w");
    if (file == NULL) {
        fprintf(stderr, "[errno=%d] ", errno);
        perror("Blad otwarcia pliku logow (logger_init)");
        exit(EXIT_FAILURE);
    }
    fprintf(file, "=== RAPORT Z PRZEBIEGU SYMULACJI MUZEUM ===\n");
    fclose(file);
}

void log_event(int sem_id, int log_sem_num, const char *role, const char *format, ...) {
    if (lock_log(sem_id, log_sem_num) == -1) {
        return; 
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char time_buf[16];
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", t);

    FILE *file = fopen(LOG_FILE, "a");
    if (file == NULL) {
        fprintf(stderr, "[errno=%d] ", errno);
        perror("Blad zapisu do pliku logow (log_event)");
        unlock_log(sem_id, log_sem_num);
        return;
    }

    printf("[%s] [PID:%d] [%s] ", time_buf, getpid(), role);
    fprintf(file, "[%s] [PID:%d] [%s] ", time_buf, getpid(), role);

    va_list args1, args2;
    va_start(args1, format);
    //Kopiujemy liste arguemntow, zeby nie wypisac 'smieci' do pliku tekstowego
    va_copy(args2, args1);

    //Wypisanie dodatkowych parametrow 
    vprintf(format, args1);
    vfprintf(file, format, args2);

    va_end(args1);
    va_end(args2);

    printf("\n");
    fprintf(file, "\n");
    //Wypisujemy natychmiastowo log na ekran bez buforowania
    fflush(stdout);
    fclose(file);

    unlock_log(sem_id, log_sem_num);
}