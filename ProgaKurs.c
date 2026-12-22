#include <stdio.h>
#include <string.h>

#define MAX_EVENTS 100      // размер оперативного буфера 
#define LINE_SIZE 128       // максимальная длина строки 
#define PERIOD_MINUTES 30   // регламент архивации 

//Одно событие сервера приложений 
typedef struct {
    int h;      // час
    int m;      // минута
    int node;   // номер узла
    int cpu;    // загрузка процессора
    int ram;    // загрузка памяти
} Event;
