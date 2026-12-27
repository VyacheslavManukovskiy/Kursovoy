#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <locale.h>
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
// Проверка допустимости значений всех полей 
int isValidEvent(const Event* e)
{
    return e->h >= 0 && e->h <= 23 &&
        e->m >= 0 && e->m <= 59 &&
        e->node >= 0 && e->node <= 99 &&
        e->cpu >= 0 && e->cpu <= 100 &&
        e->ram >= 0 && e->ram <= 100;
}
// Разбор строки "час:минута узел CPU RAM". Возвращает 1 при успехе 
int parseEvent(const char* line, Event* event)
{
    Event e;
    char tail;  

    if (sscanf(line, "%d:%d %d %d %d %c", &e.h, &e.m,
        &e.node, &e.cpu, &e.ram, &tail) != 5)
        return 0;
    if (!isValidEvent(&e))
        return 0;

    *event = e;
    return 1;
}
// Чтение строки : 1 прочитана, 0 конец ввода, 1 слишком длинная
int readLine(FILE* in, char* line, int size)
{
    if (fgets(line, size, in) == NULL)
        return 0;
    if (strchr(line, '\n') == NULL) {
        int c = fgetc(in);
        if (c != EOF) {             // строка не поместилась целиком 
            while (c != '\n' && c != EOF)
                c = fgetc(in);
            return -1;
        }
    }
    return 1;
}
// возвращает 1, если в строке только пробельные символы
int isBlank(const char* line)
{
    return line[strspn(line, " \t\r\n")] == '\0';
}
// добавление записи в буфер. Возвращает 0, если места нет
int addEvent(Event buffer[], int* count, int capacity, Event event)
{
    if (*count >= capacity)
        return 0;
    buffer[(*count)++] = event;
    return 1;
}
// Сколько минут прошло от first до last (с переходом через сутки)
int minutesBetween(Event first, Event last)
{
    int diff = (last.h * 60 + last.m) - (first.h * 60 + first.m);

    if (diff < 0)
        diff += 24 * 60;
    return diff;
}
// Пора ли архивировать.
int shouldArchive(const Event buffer[], int count, int capacity)
{
    if (count == 0)
        return 0;
    if (count >= capacity) 
        return 1;
    return minutesBetween(buffer[0], buffer[count - 1]) >= PERIOD_MINUTES; // Прошло 30 минут или буфер заполнен полностью
}
// Дубликаты: совпадают все поля, кроме времени
int isDuplicate(Event a, Event b)
{
    return a.node == b.node && a.cpu == b.cpu && a.ram == b.ram;
}
// Копирует в result записи без дубликатов (остаётся первая из них).
int filterDuplicates(const Event buffer[], int count, Event result[])
{
    int resultCount = 0;

    for (int i = 0; i < count; i++) {
        int found = 0;

        for (int j = 0; j < resultCount && !found; j++)
            found = isDuplicate(buffer[i], result[j]);
        if (!found)
            result[resultCount++] = buffer[i];
    }
    return resultCount;
}
   // Запись в архив. 
   int writeArchive(FILE* out, const Event events[], int count) // Возвращает число записей или -1 при ошибке
   {
       for (int i = 0; i < count; i++) {
           const Event* e = &events[i];

           if (fprintf(out, "%02d:%02d %02d %d %d\n",
               e->h, e->m, e->node, e->cpu, e->ram) < 0)
               return -1;  
       }
       return fflush(out) == 0 ? count : -1;
   }
   // Фильтраця и запись в архив
   int processBuffer(FILE* out, const Event buffer[], int count)
   {
       Event archive[MAX_EVENTS];
       int archiveCount = filterDuplicates(buffer, count, archive);

       return writeArchive(out, archive, archiveCount);
   }
       int main(int argc, char* argv[])
       {
           setlocale(LC_ALL, "Russian");
           const char* outName = argc > 2 ? argv[2] : "archive.txt"; // имя файла архива
           FILE* in = stdin;           // откуда читать
           FILE* out;                  // файл архива
           char line[LINE_SIZE];       // текущая строка сообщения
           Event buffer[MAX_EVENTS];   // оперативный буфер событий

           int count = 0, periods = 0, status;            // записи в буфере, номер периода, результат чтения строки
           int received = 0, duplicates = 0, written = 0, invalid = 0; // счётчики 

           if (argc > 1) {            // если указан входной файл, читаем из него 
               in = fopen(argv[1], "r");       // открыть для чтения
               if (in == NULL) {               // файл не открылся 
                   perror(argv[1]);            // причина
                   return 1;                 
               }
           }

           out = fopen(outName, "a");          // открыть для дозаписи
           if (out == NULL) {                  // архив не открылся 
               perror(outName);
               if (in != stdin)
                   fclose(in);                 
               return 1;
           }
           if (in == stdin) {      
               printf("Введите сообщения в формате: час:минута узел CPU RAM\n");
               printf("Например: 14:02 05 46 72\n");
               printf("Час 0-23, минута 0-59, узел 0-99, CPU и RAM 0-100\n");
               printf("Чтобы закончить ввод с клавиатуры, нажмите Ctrl+Z, затем Enter");
           }
           do {            // цикл выполняется, пока есть что читать 
               status = readLine(in, line, sizeof line);   // чтение строки
               if (status != 0) {                          // ввод не завершён
                   Event event;                            

                   if (status > 0 && isBlank(line))
                       continue;                           

                   /* строка слишком длинная или в неверном формате */
                   if (status < 0 || !parseEvent(line, &event)) {
                       invalid++;                          // считывание ошибки
                       fprintf(stderr, "Ошибка формата: строка пропущена\n");
                       continue;                           
                   }

                   if (!addEvent(buffer, &count, MAX_EVENTS, event)) {    // установка события в буфер
                       fprintf(stderr, "Буфер переполнен\n");
                       return 1;
                   }
                   received++;                             // принятое сообщение
                   if (!shouldArchive(buffer, count, MAX_EVENTS))
                       continue;
               }

               // выполнен регламент или закончился ввод 
               if (count > 0) {                            // буфер не пуст 
                   int saved = processBuffer(out, buffer, count); // убрать дубликаты и записать в архив 
                   if (saved < 0) { 
                       perror(outName); // ошибка записи 
                       return 1;
                   }
                   // текущий период
                   printf("Период %d: в буфере %d, дубликатов %d, в архив %d\n",
                       ++periods, count, count - saved, saved);
                   duplicates += count - saved;            // общее число дубликатов 
                   written += saved;                       // всего записано 
                   count = 0;                             
               }
           } while (status != 0);      // конец ввода при 0

           // итого
           printf("\nПолучено сообщений:   %d\n", received);
           printf("Отброшено дубликатов:   %d\n", duplicates);
           printf("Записано в архив:       %d\n", written);
           printf("Ошибочных строк:        %d\n", invalid);

           if (in != stdin)
               fclose(in);                 
           if (fclose(out) != 0) {             
               perror(outName);
               return 1;
           }
           return 0;                
       }