#include "ipc.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>

#define MAX_CAPACITY 100
#define MAX_VISITORS 500

//flaga modyfikowana w handlerze
static volatile sig_atomic_t stop_requested = 0;

static void handle_sigint(int sig) {
    (void)sig;
    stop_requested = 1;
}

static void setup_signals(void) {
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; 

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Blad sigaction (SIGINT)");
        exit(EXIT_FAILURE);
    }
}

static int parse_positive_int(const char *str, const char *name, int max_val) {
    char *endptr = NULL;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    if (errno != 0 || endptr == str || *endptr != '\0' || val <= 0 || val > max_val) {
        fprintf(stderr, "Nieprawidlowa wartosc argumentu '%s': %s\n", name, str);
        exit(EXIT_FAILURE);
    }
    return (int)val;
}

static int spawn_visitors(int count) {
    int spawned = 0;

    for (int i = 0; i < count && !stop_requested; i++) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("Blad fork");
            break;
        }

        if (pid == 0) {
            char id_buf[16];
            snprintf(id_buf, sizeof(id_buf), "%d", i + 1);

            execl("./visitor", "visitor", id_buf, (char *)NULL);
            perror("Blad execl (./visitor)");
            _exit(EXIT_FAILURE);
        }

        spawned++;
    }

    return spawned;
}

static void wait_for_children(int spawned) {
    for (int i = 0; i < spawned; i++) {
        int status;
        while (wait(&status) == -1 && errno == EINTR) {
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uzycie: %s <pojemnosc_N> <liczba_zwiedzajacych>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int capacity = parse_positive_int(argv[1], "pojemnosc_N", MAX_CAPACITY);
    int visitors_count = parse_positive_int(argv[2], "liczba_zwiedzajacych", MAX_VISITORS);

    //Rejestracja obslugi SIGINT
    setup_signals();

    //Inicializacji ipcs
    int shm_id = -1;
    int sem_id = -1;
    logger_init();
    MuseumState *state = ipc_init(capacity, &shm_id, &sem_id);

    log_event(sem_id, SEM_LOG, "Muzeum",
              "Start symulacji (pojemnosc=%d, zwiedzajacy=%d, shm=%d, sem=%d)",
              capacity, visitors_count, shm_id, sem_id);

   
    int spawned = spawn_visitors(visitors_count);
    log_event(sem_id, SEM_LOG, "Muzeum",
              "Uruchomiono %d/%d procesow zwiedzajacych", spawned, visitors_count);

    wait_for_children(spawned);
    

    if (stop_requested) {
        log_event(sem_id, SEM_LOG, "Muzeum",
                  "Odebrano SIGINT - zakonczono bezpiecznie i sprzatanie IPC...");
    } else {
        log_event(sem_id, SEM_LOG, "Muzeum",
                  "Wszyscy zwiedzajacy zakonczyli - sprzatanie IPC...");
    }

    //usuwanie zasobow 
    ipc_detach(state);
    ipc_cleanup(shm_id, sem_id);

    return EXIT_SUCCESS;
}