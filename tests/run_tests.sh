#!/bin/sh
# Простые тесты: создаём файл, запускаем программу, сравниваем через diff.

PROGRAM=${PROGRAM:-./sed_simplified}
TMP=$(mktemp -d)
PASSED=0
FAILED=0

ok()   { PASSED=$((PASSED + 1)); echo "ok   - $1"; }
fail() { FAILED=$((FAILED + 1)); echo "FAIL - $1"; }

# check "название" "что в файле" "что должно получиться" команда аргументы...
# (\n в тексте превращается в перевод строки)
check() {
    name=$1
    printf '%b' "$2" > "$TMP/in.txt"
    printf '%b' "$3" > "$TMP/expected.txt"
    shift 3
    $PROGRAM "$TMP/in.txt" "$@"
    code=$?
    if [ $code -eq 0 ] && diff "$TMP/in.txt" "$TMP/expected.txt" > /dev/null; then
        ok "$name"
    else
        fail "$name"
    fi
}

# check_error "название" "что в файле" команда аргументы...
# Ждём код возврата 1 и что файл не изменился
check_error() {
    name=$1
    printf '%b' "$2" > "$TMP/in.txt"
    printf '%b' "$2" > "$TMP/expected.txt"
    shift 2
    $PROGRAM "$TMP/in.txt" "$@" 2> /dev/null
    code=$?
    if [ $code -eq 1 ] && diff "$TMP/in.txt" "$TMP/expected.txt" > /dev/null; then
        ok "$name"
    else
        fail "$name"
    fi
}

echo "== -r замена =="
check "замена всех вхождений"       'old text old\n'  'new text new\n'  -r old new
check "a на aa за один проход"      'aba\n'           'aabaa\n'         -r a aa
check "неперекрывающиеся: aaaa"     'aaaa\n'          'bb\n'            -r aa b
check "пустая замена"               'old text old\n'  ' text \n'        -r old ""
check "нет совпадений"              'hello\n'         'hello\n'         -r x y
check "учёт регистра"               'Abc abc\n'       'Abc X\n'         -r abc X
check "точка и звёздочка буквально" 'a.b*c(d)\n'      'aXc(d)\n'        -r '.b*' X
check "скобки буквально"            'f(x) g(x)\n'     'f[x] g[x]\n'     -r '(x)' '[x]'
check "кириллица"                   'привет мир\n'    'привет сед\n'    -r мир сед
check "последняя строка без перевода строки"    'a\nb'            'a\nc'            -r b c
check "замена на несколько строк"   'a\nb\na\n'       'x\nb\nx\n'       -r a x

echo "== -d удаление строк =="
check "удаление строк с текстом"    'keep\ndelete me\nkeep2\n' 'keep\nkeep2\n' -d delete
check "удаление последней без перевода строки"  'a\nb'            'a\n'             -d b
check "удалить всё"                 'a\na\n'          ''                -d a
check "нет совпадений"              'a\n\nb\n'        'a\n\nb\n'        -d x
check "точка буквально"             'a.b\naxb\n'      'axb\n'           -d 'a.b'

echo "== -p добавить в начало =="
check "в начало, включая пустые"    'a\n\nb\n'        '> a\n> \n> b\n'  -p '> '
check "в начало, без перевода строки в конце"   'a\nb'            '> a\n> b'        -p '> '
check "кириллица"                   'один\n'          'начало: один\n'  -p 'начало: '
check "пустой текст ничего не меняет" 'a\n'           'a\n'             -p ""

echo "== -s добавить в конец =="
check "в конец, включая пустые"     'a\n\nb\n'        'a!\n!\nb!\n'     -s '!'
check "в конец, без перевода строки в конце"    'a\nb'            'a!\nb!'          -s '!'
check "кириллица"                   'один\n'          'один конец\n'    -s ' конец'
check "пустой текст ничего не меняет" 'a\n'           'a\n'             -s ""

echo "== Пустой файл и пустые строки =="
check "пустой файл, -r"             ''                ''                -r a b
check "пустой файл, -d"             ''                ''                -d a
check "пустой файл, -p"             ''                ''                -p x
check "пустой файл, -s"             ''                ''                -s x
check "пустые строки при -r"        '\n\n'            '\n\n'            -r a b

echo "== Ошибки (код 1, файл цел) =="
check_error "пустой шаблон в -r"    'abc\n'           -r "" x
check_error "пустой шаблон в -d"    'abc\n'           -d ""
check_error "неизвестная команда"   'abc\n'           -x abc
check_error "-r без второго аргумента" 'abc\n'        -r abc
check_error "-d с лишним аргументом" 'abc\n'          -d a b
check_error "нет команды"           'abc\n'

# Файла нет
$PROGRAM "$TMP/net_takogo.txt" -r a b 2> /dev/null
if [ $? -eq 1 ]; then ok "нет файла"; else fail "нет файла"; fi

# Совсем без аргументов
$PROGRAM 2> /dev/null
if [ $? -eq 1 ]; then ok "нет аргументов"; else fail "нет аргументов"; fi

# Ошибка записи: на месте временного файла лежит папка, создать файл нельзя
printf 'abc\n' > "$TMP/in.txt"
printf 'abc\n' > "$TMP/expected.txt"
mkdir "$TMP/in.txt.tmp"
$PROGRAM "$TMP/in.txt" -r a b 2> /dev/null
code=$?
if [ $code -eq 1 ] && diff "$TMP/in.txt" "$TMP/expected.txt" > /dev/null; then
    ok "ошибка записи: файл цел"
else
    fail "ошибка записи: файл цел"
fi
rmdir "$TMP/in.txt.tmp"

echo "== Длинная строка =="
head -c 200000 /dev/zero | tr '\0' 'a' > "$TMP/in.txt"
head -c 200000 /dev/zero | tr '\0' 'b' > "$TMP/expected.txt"
$PROGRAM "$TMP/in.txt" -r a b
if [ $? -eq 0 ] && diff "$TMP/in.txt" "$TMP/expected.txt" > /dev/null; then
    ok "строка 200000 символов"
else
    fail "строка 200000 символов"
fi

rm -rf "$TMP"
echo
echo "Прошло: $PASSED, не прошло: $FAILED"
[ $FAILED -eq 0 ]
