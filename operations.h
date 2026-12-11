#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdio.h>

/*
 * Проверяет, есть ли в строке line текст text (с учётом регистра).
 * Возвращает: 1 - есть, 0 - нет.
 */
int containsText(const char* line, const char* text);

/*
 * Заменяет ВСЕ неперекрывающиеся вхождения oldText на newText (слева
 * направо) и пишет результат в файл out. oldText не должен быть пустым.
 * Символ конца строки сюда не попадает - его пишет main.c.
 * Возвращает: 0 - успех, 1 - ошибка записи.
 */
int replaceAll(const char* line, const char* oldText, const char* newText,
               FILE* out);

#endif
