#ifndef DUNGEON_H
#define DUNGEON_H

#include "map.h"

/* =========================
   FLOOR - один этаж подземелья
   =========================
   Хранит карту, список комнат, стартовую позицию, лестницы и служебные флаги.
   tiles - одномерный массив размером width*height.
   Доступ к клетке: tiles[y * width + x].
*/
typedef struct Floor {
    int floorNumber;
    int width;
    int height;
    Tile *tiles;               /* Непрерывный массив клеток */

    Room rooms[MAX_ROOMS];
    int roomCount;             /* Сколько комнат реально создано */

    Position startPosition;    /* Где появляется игрок на этаже */
    Position stairsDown;
    Position stairsUp;

    unsigned int seed;
    bool isGenerated;          /* Этаж уже сгенерирован и готов к игре */
    bool isVisited;            /* Игрок уже заходил на этот этаж */
} Floor;

/* =========================
   DUNGEON - всё подземелье
   =========================
   Динамический массив этажей. Этажи создаются по мере спуска.
*/
typedef struct {
    Floor *floors;             /* Динамический массив этажей */
    int floorCount;            /* Сколько этажей уже создано */
    int capacity;              /* Под сколько этажей выделена память */
    int currentFloor;          /* Индекс текущего этажа (-1, если пусто) */
    unsigned int baseSeed;     /* Базовый seed для всей игры */
} Dungeon;

/* ---------- Управление подземельем ---------- */

/* Инициализирует пустое подземелье. Первый этаж НЕ создаёт. Его нужно создать отдельным вызовом*/
bool dungeon_init(Dungeon *dungeon, unsigned int seed);

/* Освобождает все этажи и сам массив floors. */
void dungeon_free(Dungeon *dungeon);

/* Возвращает этаж по номеру (1-based) или NULL, если его нет. */
Floor *dungeon_get_floor(Dungeon *dungeon, int floorNumber);

/* Создаёт и генерирует этаж, если он ещё не существует.
   Повторный вызов для уже готового этажа просто вернёт true. */
bool dungeon_generate_floor(Dungeon *dungeon, int floorNumber);

/* Спускает игрока на этаж ниже. Если этаж не создан - генерирует его. */
bool dungeon_go_down(Dungeon *dungeon);

/* Поднимает игрока на этаж выше. На первом этаже вернёт false. */
bool dungeon_go_up(Dungeon *dungeon);

/* Детерминированный seed для конкретного этажа.
   Одинаковые baseSeed+floorNumber всегда дают одинаковый результат. */
unsigned int dungeon_floor_seed(unsigned int baseSeed, int floorNumber);

/* ---------- Жизненный цикл этажа ---------- */

/* Инициализирует структуру этажа и выделяет карту. */
bool floor_init(Floor *floor, int floorNumber, int width, int height, unsigned int seed);

/* Освобождает карту этажа и сбрасывает поля. */
void floor_free(Floor *floor);

/* ---------- Генерация этажа ---------- */

/* Размещает случайные непересекающиеся прямоугольные комнаты. */
bool floor_generate_rooms(Floor *floor);

/* Соединяет комнаты L-образными коридорами. */
bool floor_generate_corridors(Floor *floor);

/* Ставит стартовую позицию игрока в центре первой комнаты. */
bool floor_place_start(Floor *floor);

/* Ставит лестницу вниз (и лестницу вверх, если этаж не первый). */
bool floor_place_stairs(Floor *floor);

/* Проверяет, что из точки from можно дойти до to по проходимым клеткам. */
bool floor_is_reachable(const Floor *floor, Position from, Position to);

/* Находит случайную свободную клетку пола (для спавна монстров/предметов).
   Записывает результат в out. Возвращает false, если свободных клеток нет. */
bool floor_find_free_position(const Floor *floor, Position *out);

#endif /* DUNGEON_H */
