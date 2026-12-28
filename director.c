#include "ipc.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>

// Flagi atomowe modyfikowane wylacznie w handlerze sygnalow
static volatile sig_atomic_t flag_pause = 0;
static volatile sig_atomic_t flag_resume = 0;
static volatile sig_atomic_t flag_evacuate = 0;
static volatile sig_atomic_t flag_stop = 0;

// handler ustawia tylko flage odpowiedniego sygnalu
static void handle_signal(int sig) {
    if (sig == SIGUSR1) {
        flag_pause = 1;
    } else if (sig == SIGUSR2) {
        flag_resume = 1;
    } else if (sig == SIGTERM) {
        flag_evacuate = 1;
    } else if (sig == SIGINT) {
        flag_stop = 1;
    }
}

// Rejestracja sygnalow sterujacych oraz SIGINT przez sigaction
static void setup_signals(void) {
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Blad sigaction (SIGUSR1)");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("Blad sigaction (SIGUSR2)");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("Blad sigaction (SIGTERM)");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Blad sigaction (SIGINT)");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    setup_signals();

    int shm_id = -1;
    int sem_id = -1;
    MuseumState *state = ipc_attach(&shm_id, &sem_id);

    log_event(sem_id, SEM_LOG, "Dyrektor", "Start procesu (PID=%d)", getpid());

    // Pasywne oczekiwanie na sygnaly
    while (!flag_evacuate && !flag_stop) {
        pause();

        if (flag_pause) {
            flag_pause = 0;
            log_event(sem_id, SEM_LOG, "Dyrektor", "Odebrano SIGUSR1: wstrzymanie wpuszczania");
        }

        if (flag_resume) {
            flag_resume = 0;
            log_event(sem_id, SEM_LOG, "Dyrektor", "Odebrano SIGUSR2: wznowienie wpuszczania");
        }
    }

    if (flag_evacuate) {
        log_event(sem_id, SEM_LOG, "Dyrektor", "Odebrano SIGTERM: ewakuacja i zamykanie muzeum");
    } else {
        log_event(sem_id, SEM_LOG, "Dyrektor", "Odebrano SIGINT: awaryjne zatrzymanie");
    }

    ipc_detach(state);
    return EXIT_SUCCESS;
}