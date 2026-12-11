#include <string.h>

#include "operations.h"

/* Пишет в файл первые count символов строки text. Возвращает 1 при ошибке. */
static int writeChars(FILE* out, const char* text, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        int result = fputc(text[i], out);
        if (result == EOF)
        {
            return 1;
        }
    }
    return 0;
}

int containsText(const char* line, const char* text)
{
    const char* found = strstr(line, text);

    if (found == NULL)
    {
        return 0;
    }
    return 1;
}

int replaceAll(const char* line, const char* oldText, const char* newText,
               FILE* out)
{
    size_t oldLength = strlen(oldText);
    const char* current = line;     // с какого места строки ищем дальше
    const char* found = strstr(current, oldText);

    while (found != NULL)
    {
        // 1. Текст до найденного места остаётся как есть
        int status = writeChars(out, current, (size_t)(found - current));
        if (status != 0)
        {
            return 1;
        }

        // 2. Вместо найденного текста пишем новый
        int result = fputs(newText, out);
        if (result == EOF)
        {
            return 1;
        }

        // 3. Ищем дальше сразу ПОСЛЕ найденного (перекрытий не бывает).
        //    Поиск идёт только в исходной строке, а не в уже заменённой.
        current = found + oldLength;
        found = strstr(current, oldText);
    }

    // Дописываем остаток строки
    int result = fputs(current, out);
    if (result == EOF)
    {
        return 1;
    }
    return 0;
}
