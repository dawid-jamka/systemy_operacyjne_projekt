#ifndef IPC_H
#define IPC_H

#include <sys/types.h>

// Plik bazowy i identyfikator projektu dla ftok()
#define FTOK_PATH "Makefile"
#define FTOK_ID   'M'

// Indeksy semaforow w jednym wspolnym zbiorze Systemu V
enum {
    SEM_LOG = 0,       // Semafor binarny - chroni zapis do logow i stdout
    SEM_SHM,           // Semafor binarny - chroni dostep do MuseumState
    SEM_CAPACITY,      // Semafor licznikowy - wolne miejsca w muzeum
    SEM_GATE_1,        // Semafor licznikowy - bramka kontroli 1
    SEM_GATE_2,        // Semafor licznikowy - bramka kontroli 2
    SEM_COUNT          // Laczna liczba semaforow w zbiorze 
};

// Wspolna struktura stanu muzeum w pamieci dzielonej
typedef struct {
    int capacity_n;          // Maksymalna pojemnosc muzeum
    int visitors_inside;     // Aktualna liczba osob w srodku
    int total_visitors;      // Laczna liczba osob, ktore odwiedzily muzeum
    int total_revenue;       // Calkowity utarg ze sprzedazy biletow
    int is_open;             // 1 = muzeum otwarte, 0 = zamkniete
    int evacuation;          // 1 = trwa ewakuacja, 0 = norma

    pid_t director_pid;      // PID procesu Dyrektora
} MuseumState;

// Tworzy i inicjalizuje pamiec dzielona oraz semafory
MuseumState *ipc_init(int capacity, int *shm_id, int *sem_id);

// Podlacza sie do istniejacych zasobow IPC
MuseumState *ipc_attach(int *shm_id, int *sem_id);

// Odpina pamiec dzielona od procesu
void ipc_detach(MuseumState *state);

// Usuwa pamiec dzielona i zbior semaforow z systemu
void ipc_cleanup(int shm_id, int sem_id);

// Operacja P
int sem_lock(int sem_id, int sem_num);

// Operacja V
void sem_unlock(int sem_id, int sem_num);

#endif