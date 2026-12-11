#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "operations.h"

typedef enum
{
    ModeReplace,    // -r "старое" "новое"
    ModeDelete,     // -d "текст"
    ModePrefix,     // -p "текст"
    ModeSuffix      // -s "текст"
} CommandMode;

typedef struct
{
    CommandMode mode;
    const char* text;           // что искать / что добавлять
    const char* replacement;    // только для ModeReplace
} Command;

static void printUsage(void)
{
    fprintf(stderr, "Использование:\n");
    fprintf(stderr, "  sed_simplified файл -r \"старое\" \"новое\"\n");
    fprintf(stderr, "  sed_simplified файл -d \"текст\"\n");
    fprintf(stderr, "  sed_simplified файл -p \"текст в начало\"\n");
    fprintf(stderr, "  sed_simplified файл -s \"текст в конец\"\n");
}

/*
 * Разбирает аргументы командной строки: argv[2] - команда, дальше её тексты.
 * Возвращает 0 при успехе, 1 при ошибке (сообщение уже выведено).
 */
static int parseCommand(int argc, char** argv, Command* command)
{
    if (argc < 4)
    {
        printUsage();
        return 1;
    }

    const char* option = argv[2];
    int expectedArgc = 4;

    if (strcmp(option, "-r") == 0)
    {
        command->mode = ModeReplace;
        expectedArgc = 5;
    }
    else if (strcmp(option, "-d") == 0)
    {
        command->mode = ModeDelete;
    }
    else if (strcmp(option, "-p") == 0)
    {
        command->mode = ModePrefix;
    }
    else if (strcmp(option, "-s") == 0)
    {
        command->mode = ModeSuffix;
    }
    else
    {
        fprintf(stderr, "Неизвестная команда: %s\n", option);
        return 1;
    }

    if (argc != expectedArgc)
    {
        fprintf(stderr, "Неверное число аргументов для %s\n", option);
        return 1;
    }

    command->text = argv[3];
    command->replacement = NULL;
    if (command->mode == ModeReplace)
    {
        command->replacement = argv[4];
    }

    // Пустой текст поиска - ошибка (только для замены и удаления)
    if ((command->mode == ModeReplace || command->mode == ModeDelete) &&
        command->text[0] == '\0')
    {
        fprintf(stderr, "Пустой шаблон поиска не допускается\n");
        return 1;
    }
    return 0;
}

/* Убирает '\n' в конце строки. Возвращает 1, если он там был, иначе 0. */
static int removeNewline(char* line, ssize_t length)
{
    if (length > 0 && line[length - 1] == '\n')
    {
        line[length - 1] = '\0';
        return 1;
    }
    return 0;
}

/* Пишет '\n', если он был во входной строке. Возвращает 1 при ошибке. */
static int writeNewline(FILE* out, int hasNewline)
{
    if (hasNewline == 0)
    {
        return 0;
    }

    int result = fputc('\n', out);
    if (result == EOF)
    {
        return 1;
    }
    return 0;
}

/* Пишет строку целиком. Возвращает 1 при ошибке. */
static int writeText(FILE* out, const char* text)
{
    int result = fputs(text, out);
    if (result == EOF)
    {
        return 1;
    }
    return 0;
}

/* Применяет команду к одной строке (без '\n'). Возвращает 1 при ошибке. */
static int handleLine(const char* line, int hasNewline, const Command* command,
                      FILE* out)
{
    int status = 0;

    switch (command->mode)
    {
        case ModeReplace:
            status = replaceAll(line, command->text,
                                command->replacement, out);
            break;
        case ModeDelete:
            if (containsText(line, command->text) == 1)
            {
                return 0;   // строку не пишем - она удалена вместе с '\n'
            }
            status = writeText(out, line);
            break;
        case ModePrefix:
            status = writeText(out, command->text);
            if (status == 0)
            {
                status = writeText(out, line);
            }
            break;
        case ModeSuffix:
            status = writeText(out, line);
            if (status == 0)
            {
                status = writeText(out, command->text);
            }
            break;
    }

    if (status != 0)
    {
        return 1;
    }
    return writeNewline(out, hasNewline);
}

/* Читает файл in построчно, пишет результат в out. Возвращает 0 при успехе. */
static int processLines(FILE* in, FILE* out, const Command* command)
{
    char* line = NULL;      // getline сам выделит память под строку
    size_t capacity = 0;
    ssize_t length;
    int status = 0;

    while ((length = getline(&line, &capacity, in)) != -1)
    {
        int hasNewline = removeNewline(line, length);

        status = handleLine(line, hasNewline, command, out);
        if (status != 0)
        {
            break;
        }
    }

    free(line);
    return status;
}

/* Возвращает новую строку "путь.tmp". Освобождать через free. */
static char* makeTempPath(const char* path)
{
    char* tempPath = malloc(strlen(path) + 5);   // ".tmp" и '\0'
    if (tempPath == NULL)
    {
        return NULL;
    }

    strcpy(tempPath, path);
    strcat(tempPath, ".tmp");
    return tempPath;
}

/*
 * Обрабатывает файл. Результат сначала пишется во временный файл, и только
 * если всё прошло успешно, он заменяет исходный. Так при любой ошибке
 * исходный файл остаётся нетронутым. Возвращает 0 при успехе.
 */
static int processFile(const char* path, const Command* command)
{
    FILE* in = fopen(path, "r");
    if (in == NULL)
    {
        fprintf(stderr, "Не удалось открыть файл %s\n", path);
        return 1;
    }

    char* tempPath = makeTempPath(path);
    if (tempPath == NULL)
    {
        fprintf(stderr, "Не хватает памяти\n");
        fclose(in);
        return 1;
    }

    FILE* out = fopen(tempPath, "w");
    if (out == NULL)
    {
        fprintf(stderr, "Не удалось создать файл %s\n", tempPath);
        free(tempPath);
        fclose(in);
        return 1;
    }

    int status = processLines(in, out, command);
    fclose(in);

    int closeResult = fclose(out);      // здесь тоже бывает ошибка записи
    if (closeResult != 0)
    {
        fprintf(stderr, "Ошибка записи в файл %s\n", tempPath);
        status = 1;
    }

    if (status == 0)
    {
        int renameResult = rename(tempPath, path);
        if (renameResult != 0)
        {
            fprintf(stderr, "Не удалось записать файл %s\n", path);
            status = 1;
        }
    }

    if (status != 0)
    {
        remove(tempPath);
        fprintf(stderr, "Файл не изменён\n");
    }

    free(tempPath);
    return status;
}

int main(int argc, char** argv)
{
    Command command;
    int status = parseCommand(argc, argv, &command);
    if (status != 0)
    {
        return 1;
    }

    return processFile(argv[1], &command);
}
