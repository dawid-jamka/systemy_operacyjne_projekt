#include "ipc.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

static int parse_visitor_id(const char *arg) {
    char *endptr = NULL;
    errno = 0;
    long val = strtol(arg, &endptr, 10);

    if (errno != 0 || endptr == arg || *endptr != '\0' || val <= 0) {
        return (int)getpid();
    }
    return (int)val;
}

int main(int argc, char *argv[]) {
    int id = (argc >= 2) ? parse_visitor_id(argv[1]) : (int)getpid();

    int shm_id = -1;
    int sem_id = -1;
    MuseumState *state = ipc_attach(&shm_id, &sem_id);

    log_event(sem_id, SEM_LOG, "Zwiedzajacy", "Start procesu #%d (PID=%d)", id, getpid());

    sem_lock(sem_id, SEM_CAPACITY);

    sem_lock(sem_id, SEM_SHM);
    state->visitors_inside++;
    int inside = state->visitors_inside;
    sem_unlock(sem_id, SEM_SHM);

    log_event(sem_id, SEM_LOG, "Zwiedzajacy", "#%d wszedl do muzeum (%d w srodku)", id, inside);

    sleep(1);

    sem_lock(sem_id, SEM_SHM);
    state->visitors_inside--;
    inside = state->visitors_inside;
    sem_unlock(sem_id, SEM_SHM);

    sem_unlock(sem_id, SEM_CAPACITY);

    log_event(sem_id, SEM_LOG, "Zwiedzajacy", "#%d wyszedl z muzeum (%d w srodku)", id, inside);

    ipc_detach(state);
    return EXIT_SUCCESS;
}