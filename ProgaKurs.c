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
// Проверка допустимости значений всех полей. 
int isValidEvent(const Event* e)
{
    return e->h >= 0 && e->h <= 23 &&
        e->m >= 0 && e->m <= 59 &&
        e->node >= 0 && e->node <= 99 &&
        e->cpu >= 0 && e->cpu <= 100 &&
        e->ram >= 0 && e->ram <= 100;
}