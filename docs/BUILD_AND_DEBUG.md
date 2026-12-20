# Сборка, тестирование, отладка

## Цели Makefile

| Команда | Действие |
|---------|----------|
| `make` | сборка `build/pacman` (`-O2 -g`, `-Wall -Wextra -Wpedantic -Wshadow`) |
| `make run` | собрать и запустить |
| `make test` | собрать и запустить тесты логики (SDL не требуется) |
| `make test-asan` | то же с `-fsanitize=address,undefined` |
| `make valgrind` | тесты под `valgrind --leak-check=full` |
| `make debug` | сборка игры с ASan/UBSan, `-O0` |
| `make gdb` | сборка с `-O0 -g3` и запуск `gdb` |
| `make clean` | удалить `build/` |

Тесты нужно запускать из корня проекта: они читают `assets/levels/level1.txt`.

## Что проверяют тесты

`tests/test_main.c` (около 470 000 проверок):

| Группа | Что проверяется |
|--------|-----------------|
| map | размеры, число точек, достижимость каждой точки из старта игрока, проходимость стартов |
| map errors | отказ на рваных строках, неизвестных символах, дубликатах маркеров, отсутствующем файле |
| bfs | оптимальная длина пути, цель в стене, связность и проходимость пути, запрет разворота |
| ghost strategies | цели Blinky / Pinky / Inky / Clyde в заданной ситуации |
| game fsm | переходы меню / игры / паузы / поражения / победы, заморозка мира в паузе, обнуление счёта в новой партии |
| ghost fsm | FRIGHTENED → EATEN → CHASE (+200 очков); энерджайзер и возврат из FRIGHTENED по таймеру |
| fuzz | 10 минут случайной игры; инварианты: никто не стоит в стене, `prog ∈ [0,1]`, счётчик точек равен числу точек на карте |

Фаззинг использует `rand()` призраков, поэтому количество кадров в каждом состоянии от запуска к запуску немного различается, а результат проверок должен быть всегда один.

## valgrind

```bash
make valgrind
```

Ожидаемый итог: `ERROR SUMMARY: 0 errors from 0 contexts` и `All heap blocks were freed -- no leaks are possible`.
Вывод удобно сохранить для отчёта:

```bash
make valgrind 2>&1 | tee docs/valgrind_output.txt
```

Саму игру под valgrind запускать можно (`valgrind --leak-check=full ./build/pacman`), но SDL и драйвер видеокарты
дают много шума. Смотрите на блоки, в стеке которых есть файлы `src/*.c`.

## gdb: типовые сценарии

```bash
make gdb
(gdb) break ghost_choose
(gdb) run
(gdb) bt                              # откуда вызвали
(gdb) print *gh                       # состояние привидения
(gdb) print gh->state                 # GST_CHASE / GST_FRIGHTENED / GST_EATEN
(gdb) print ghost_target(g, gh)       # цель BFS
(gdb) watch g->fright_timer           # когда меняется таймер страха
(gdb) condition 1 gh->id == GH_INKY   # остановка только на Inky
```

Тесты под отладчиком: `gdb --args ./build/test_pacman`.

## Типичные проблемы

| Симптом | Причина / решение |
|---------|-------------------|
| `SDL2/SDL.h: No such file` | не установлен `libsdl2-dev` |
| `level error: cannot open ...` | игра запущена не из корня проекта |
| после правки `.h` игра ведёт себя странно | выполните `make clean && make` (зависимости от заголовков отслеживаются через `-MMD`) |
