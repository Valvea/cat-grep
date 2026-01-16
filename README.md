# Simple Bash Utils (C)

Краткая реализация двух классических утилит Unix: `cat` и `grep` на C11.
Проект делает упор на POSIX‑поведение, аккуратный CLI и общие вспомогательные
модули.

## Бинарники

- `s21_cat` — аналог `cat`.
  - Флаги: `-b`, `-e`, `-E`, `-n`, `-s`, `-t`, `-T`, `-v`
- `s21_grep` — аналог `grep` (регулярные выражения POSIX).
  - Флаги: `-e`, `-f`, `-i`, `-v`, `-c`, `-l`, `-n`, `-h`, `-s`, `-o`

## Сборка

```bash
cd src/cat
make

cd ../grep
make
```

Выходные файлы: `src/cat/s21_cat` и `src/grep/s21_grep`.

Дополнительно: `make debug`, `make asan`.

## Примеры

```bash
./s21_cat -n file.txt
./s21_cat -e file.txt

./s21_grep -in "pattern" file.txt
./s21_grep -f patterns.txt -c *.log
```

Обе утилиты читают из stdin, если файл не указан. `s21_cat` также принимает `-`
как обозначение stdin.

## Структура

- `src/cat` — реализация cat и Makefile
- `src/grep` — реализация grep и Makefile
- `src/common` — общие вспомогательные функции
