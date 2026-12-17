#include "logger.h"
#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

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
    if (sem_id >= 0 && sem_lock(sem_id, log_sem_num) == -1) {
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
        if (sem_id >= 0) {
            sem_unlock(sem_id, log_sem_num);
        }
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

    if (sem_id >= 0) {
        sem_unlock(sem_id, log_sem_num);
    }
}