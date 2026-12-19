# Pacman на C + SDL2

2D-аркада в жанре Pacman. Учебный проект: тайловая карта, поведение противников
на конечных автоматах (FSM), навигация по лабиринту алгоритмом BFS, FSM состояний
игры, адаптивная графика.

## Возможности

| # | Функция | Где реализовано |
|---|---------|-----------------|
| 1 | Тайловая карта лабиринта (текстовый формат, загрузка из файла) | `src/map.c`, `assets/levels/` |
| 2 | Противники с разными стратегиями: Blinky, Pinky, Inky, Clyde | `src/game.c` (`chase_target`) |
| 3 | BFS для навигации противников по сетке | `src/pathfind.c` |
| 4 | FSM игры: меню → готовность → игра ⇄ пауза → победа / поражение | `src/game.c` |
| 5 | Очки, энерджайзеры, режим FRIGHTENED | `src/game.c` |
| 6 | Адаптивная графика: изменяемый размер окна, letterbox | `src/render.c`, `src/main.c` |

## Сборка и запуск

Зависимости: `gcc` (или clang), `make`, `libsdl2-dev`, `pkg-config`.

```bash
# Debian / Ubuntu
sudo apt install build-essential libsdl2-dev pkg-config

make            # сборка -> build/pacman
make run        # сборка и запуск
./build/pacman assets/levels/level1.txt
```

## Управление

| Клавиша | Действие |
|---------|----------|
| ← ↑ ↓ → / WASD | движение |
| Enter / Space | старт, подтверждение |
| P / Esc | пауза; в паузе: P — продолжить, Esc — в меню |

## Структура

```
src/map.[ch]        тайловая карта, парсер уровней
src/pathfind.[ch]   BFS
src/game.[ch]       логика игры: FSM игры, FSM призраков, стратегии, очки
src/render.[ch]     отрисовка на SDL2
src/font.[ch]       встроенный растровый шрифт 5×7
src/main.c          окно, цикл событий
assets/levels/      уровень в текстовом формате
docs/               документация
```

Логика (`game.c`) не зависит от SDL — только данные и алгоритмы.

## Документация

- [docs/DESIGN.md](docs/DESIGN.md) — архитектура, FSM, BFS, стратегии
- [docs/VIDEO_SCRIPT.md](docs/VIDEO_SCRIPT.md) — сценарий видеодемонстрации
