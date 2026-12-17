#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

// Unia wymagana przez standard Systemu V dla funkcji semctl(..., SETVAL, ...

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

//
static key_t get_ipc_key(void) {
    key_t key = ftok(FTOK_PATH, FTOK_ID);
    if (key == -1) {
        perror("Blad ftok");
        exit(EXIT_FAILURE);
    }
    return key;
}

static void set_sem_val(int sem_id, int sem_num, int val) {
    union semun arg;
    arg.val = val;
    if (semctl(sem_id, sem_num, SETVAL, arg) == -1) {
        perror("Blad semctl (SETVAL)");
        exit(EXIT_FAILURE);
    }
}

MuseumState *ipc_init(int capacity, int *shm_id, int *sem_id) {
    key_t key = get_ipc_key();

    // Tworzenie pamieci dzielonej
    *shm_id = shmget(key, sizeof(MuseumState), IPC_CREAT | IPC_EXCL | 0600);
    if (*shm_id == -1) {
        // Jesli zasob zostal po poprzednim nieudanym uruchomieniu, pobieramy go i czyscimy
        if (errno == EEXIST) {
            *shm_id = shmget(key, sizeof(MuseumState), 0600);
            if (*shm_id == -1) {
                perror("Blad shmget (EEXIST)");
                exit(EXIT_FAILURE);
            }
        } else {
            perror("Blad shmget (ipc_init)");
            exit(EXIT_FAILURE);
        }
    }

    MuseumState *state = (MuseumState *)shmat(*shm_id, NULL, 0);
    if (state == (void *)-1) {
        perror("Blad shmat (ipc_init)");
        exit(EXIT_FAILURE);
    }

    // Wyzerowanie i ustawienie wartosci poczatkowych stanu muzeum
    memset(state, 0, sizeof(MuseumState));
    state->capacity_n = capacity;
    state->is_open = 1;
    state->evacuation = 0;

    // Tworzenie zbioru semaforow
    *sem_id = semget(key, SEM_COUNT, IPC_CREAT | 0600);
    if (*sem_id == -1) {
        perror("Blad semget (ipc_init)");
        exit(EXIT_FAILURE);
    }

    // Ustawienie wartosci poczatkowych semaforow
    set_sem_val(*sem_id, SEM_LOG,      1);        // binarny (wolny)
    set_sem_val(*sem_id, SEM_SHM,      1);        // binarny (wolny)
    set_sem_val(*sem_id, SEM_CAPACITY, capacity); // licznikowy (N miejsc)
    set_sem_val(*sem_id, SEM_GATE_1,   3);        // bramka 1 (max 3 osoby)
    set_sem_val(*sem_id, SEM_GATE_2,   3);        // bramka 2 (max 3 osoby)

    return state;
}

MuseumState *ipc_attach(int *shm_id, int *sem_id) {
    key_t key = get_ipc_key();

    *shm_id = shmget(key, sizeof(MuseumState), 0600);
    if (*shm_id == -1) {
        perror("Blad shmget (ipc_attach)");
        exit(EXIT_FAILURE);
    }

    *sem_id = semget(key, SEM_COUNT, 0600);
    if (*sem_id == -1) {
        perror("Blad semget (ipc_attach)");
        exit(EXIT_FAILURE);
    }

    MuseumState *state = (MuseumState *)shmat(*shm_id, NULL, 0);
    if (state == (void *)-1) {
        perror("Blad shmat (ipc_attach)");
        exit(EXIT_FAILURE);
    }

    return state;
}

void ipc_detach(MuseumState *state) {
    if (state != NULL && state != (void *)-1) {
        if (shmdt(state) == -1) {
            perror("Blad shmdt (ipc_detach)");
        }
    }
}

void ipc_cleanup(int shm_id, int sem_id) {
    if (shm_id >= 0) {
        if (shmctl(shm_id, IPC_RMID, NULL) == -1 && errno != EINVAL) {
            perror("Blad shmctl (IPC_RMID)");
        }
    }
    if (sem_id >= 0) {
        if (semctl(sem_id, 0, IPC_RMID) == -1 && errno != EINVAL) {
            perror("Blad semctl (IPC_RMID)");
        }
    }
}

int sem_lock(int sem_id, int sem_num) {
    if (sem_id < 0) return -1;
    struct sembuf op = {(unsigned short)sem_num, -1, SEM_UNDO};
    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) continue;
        if (errno == EIDRM || errno == EINVAL) return -1;
        perror("Blad semop (sem_lock)");
        return -1;
    }
    return 0;
}

void sem_unlock(int sem_id, int sem_num) {
    if (sem_id < 0) return;
    struct sembuf op = {(unsigned short)sem_num, 1, SEM_UNDO};
    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) continue;
        if (errno == EIDRM || errno == EINVAL) return;
        perror("Blad semop (sem_unlock)");
        return;
    }
}