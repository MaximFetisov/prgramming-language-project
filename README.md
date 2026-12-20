# Pacman на C + SDL2

## Описание проекта

Учебный проект — 2D-аркадная игра в жанре Pac-Man, разработанная на языке C с использованием библиотеки SDL2.

В игре реализованы тайловая карта лабиринта, поиск пути противников с помощью алгоритма BFS и конечные автоматы (FSM) для управления состояниями игры и поведением противников.

## Используемые технологии

- C (стандарт C11) — язык программирования.
- SDL2 — графика, создание окна и обработка событий.
- BFS — поиск пути по лабиринту.
- FSM — управление состояниями игры и противников.
- Make — сборка проекта.
- GDB, Valgrind, AddressSanitizer — отладка и проверка памяти.

## Возможности

| № | Функция | Где реализовано |
|---|---|---|
| 1 | Тайловая карта лабиринта с загрузкой из файла | `src/map.c`, `assets/levels/` |
| 2 | Противники с разными стратегиями: Blinky, Pinky, Inky, Clyde | `src/game.c` (`chase_target`) |
| 3 | BFS для поиска пути по сетке | `src/pathfind.c` |
| 4 | FSM игры: меню, готовность, игра, пауза, победа и поражение | `src/game.c` |
| 5 | Сбор очков, энерджайзеры и режим FRIGHTENED | `src/game.c` |
| 6 | Адаптивная графика: изменение размера окна и letterbox | `src/render.c`, `src/main.c` |

## Сборка и запуск

### Зависимости

- GCC или Clang
- Make
- SDL2
- pkg-config

### Установка зависимостей (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install build-essential libsdl2-dev pkg-config gdb valgrind
```

### Сборка и запуск

```bash
make          # сборка -> build/pacman
make run      # сборка и запуск
```

Запускать нужно **из корня проекта**: путь к уровню по умолчанию (`assets/levels/level1.txt`) относительный.

Можно указать файл уровня явно:

```bash
./build/pacman assets/levels/level1.txt
```

### Тесты и отладка

```bash
make test         # тесты логики (SDL не нужен)
make test-asan    # то же с AddressSanitizer + UBSan
make valgrind     # то же под valgrind
make gdb          # игра в отладчике
```
Подробности — в [docs/BUILD_AND_DEBUG.md](docs/BUILD_AND_DEBUG.md).

## Управление

| Клавиша | Действие |
|---|---|
| ← ↑ ↓ → / WASD | Движение |
| Enter / Space | Старт и подтверждение |
| P / Esc | Пауза |
| P (в паузе) | Продолжить игру |
| Esc (в паузе) | Вернуться в меню |

## Структура проекта

```
pacman/
├── src/
│   ├── map.c, map.h           — тайловая карта и загрузка уровней
│   ├── pathfind.c, pathfind.h — алгоритм BFS
│   ├── game.c, game.h         — логика игры, FSM и поведение противников
│   ├── render.c, render.h     — отрисовка с помощью SDL2
│   ├── font.c, font.h         — встроенный растровый шрифт 5×7
│   └── main.c                 — окно, цикл игры и обработка событий
├── tests/
│   └── test_main.c            — безоконные тесты логики
├── assets/
│   └── levels/                — файлы уровней
├── docs/                      — документация проекта
├── Makefile
└── README.md
```

Логика игры (`game.c`) отделена от графической части и не зависит от SDL2, поэтому тестируется без окна.

## Демонстрация проекта
[Посмотреть видео демонстрации Pacman (Google Drive)](https://drive.google.com/file/d/1KVDPxcsqZcQ6Ay9aLaxZftUXsquEWeEC/view?usp=drivesdk)

## Документация

<<<<<<< Updated upstream
- [docs/DESIGN.md](docs/DESIGN.md) — описание архитектуры, конечных автоматов, BFS и стратегий противников.
=======
- [docs/DESIGN.md](docs/DESIGN.md) — архитектура, конечные автоматы, BFS, стратегии противников, тестирование.
>>>>>>> Stashed changes

- [docs/BUILD_AND_DEBUG.md](docs/BUILD_AND_DEBUG.md) — сборка, тесты, gdb, valgrind.