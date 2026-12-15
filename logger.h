#ifndef LOGGER_H
#define LOGGER_H

#define LOG_FILE "museum_raport.txt"

// Inicjalizacja pliku logow, czysci stary raport na starcie symulacji
void logger_init(void);

//Zapisuje zdarzenie jednoczesnie na ekran oraz do pliku tekstowego 
//Dodanie parametru dynamicznych w celu przekazania dwolonych zmiennych do tekstu format
//Parametr sem_id moze wynosic -1 jesli logujemy przed utworzeniem semaforu
void log_event(int sem_id, int log_sem_num, const char *role, const char* format, ...);

#endif 