#include "dungeon.h"

#include <stdlib.h>

/* =========================
   ВНУТРЕННИЕ ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
   =========================
Простой детерминированный генератор случайных чисел.

Функция обновляет *state и возвращает псевдослучайное значение. */
static unsigned int rng_next(unsigned int *state)
{
    /* Константы из Numerical Recipes (классический LCG). */
    *state = (*state * 1664525u) + 1013904223u;
    return *state;
}

/* Возвращает случайное число в диапазоне [min, max] включительно.
   Если min > max - меняет их местами. */
static int rng_range(unsigned int *state, int min, int max)
{
    unsigned int value;
    int temp;
    int range;

    if (state == NULL) {
        return min;
    }

    if (min > max) {
        temp = min;
        min = max;
        max = temp;
    }

    range = max - min + 1;
    value = rng_next(state);
    return min + (int)(value % (unsigned int)range);
}

/* Увеличивает массив этажей при необходимости.
   Новый capacity растёт в 2 раза, чтобы не делать realloc на каждый этаж. */
static bool dungeon_reserve_floors(Dungeon *dungeon, int needed)
{
    int new_capacity;
    Floor *new_floors;

    if (dungeon == NULL || needed <= 0) {
        return false;
    }

    if (dungeon->capacity >= needed) {
        return true;
    }

    new_capacity = dungeon->capacity;
    if (new_capacity <= 0) {
        new_capacity = 4;
    }
    while (new_capacity < needed) {
        new_capacity *= 2;
    }

    new_floors = (Floor *)realloc(dungeon->floors, (size_t)new_capacity * sizeof(Floor));
    if (new_floors == NULL) {
        return false;
    }

    dungeon->floors = new_floors;
    dungeon->capacity = new_capacity;
    return true;
}

/* Вырезает комнату: делает клетки внутри прямоугольника полом.
   Предполагается, что координаты уже проверены. */
static void floor_carve_room(Floor *floor, const Room *room)
{
    int y;
    int x;

    if (floor == NULL || room == NULL) {
        return;
    }

    for (y = room->y; y < room->y + room->height; y++) {
        for (x = room->x; x < room->x + room->width; x++) {
            map_set_tile(floor, x, y, TILE_FLOOR);
        }
    }
}

/* Вырезает горизонтальный коридор шириной 1 клетка.
   Оставляет существующие лестницы/двери нетронутыми. */
static void floor_carve_horizontal_corridor(Floor *floor, int x1, int x2, int y)
{
    int from;
    int to;
    int x;

    if (floor == NULL) {
        return;
    }

    from = x1 < x2 ? x1 : x2;
    to = x1 < x2 ? x2 : x1;

    for (x = from; x <= to; x++) {
        Tile *tile = map_tile_at(floor, x, y);

        if (tile == NULL) {
            continue;
        }

        /* Не затираем лестницы, если вдруг коридор проходит через них. */
        if (tile->type == TILE_WALL) {
            tile->type = TILE_FLOOR;
        }
    }
}

/* Вырезает вертикальный коридор шириной 1 клетка. */
static void floor_carve_vertical_corridor(Floor *floor, int y1, int y2, int x)
{
    int from;
    int to;
    int y;

    if (floor == NULL) {
        return;
    }

    from = y1 < y2 ? y1 : y2;
    to = y1 < y2 ? y2 : y1;

    for (y = from; y <= to; y++) {
        Tile *tile = map_tile_at(floor, x, y);

        if (tile == NULL) {
            continue;
        }

        if (tile->type == TILE_WALL) {
            tile->type = TILE_FLOOR;
        }
    }
}

/* Вырезает L-образный коридор между двумя точками.
   Случайно выбираем порядок: сначала горизонталь, потом вертикаль, или наоборот.
   Это даёт немного больше разнообразия при одинаковой логике. */
static void floor_carve_corridor(Floor *floor, Position from, Position to, unsigned int *rng_state)
{
    bool horizontal_first;

    if (floor == NULL || rng_state == NULL) {
        return;
    }

    horizontal_first = (rng_next(rng_state) % 2u) == 0u;
    if (horizontal_first) {
        floor_carve_horizontal_corridor(floor, from.x, to.x, from.y);
        floor_carve_vertical_corridor(floor, from.y, to.y, to.x);
    } else {
        floor_carve_vertical_corridor(floor, from.y, to.y, from.x);
        floor_carve_horizontal_corridor(floor, from.x, to.x, to.y);
    }
}

/* Проверяет, можно ли разместить комнату:
   - не выходит за границы карты;
   - соблюдён отступ от краёв (минимум 1 клетка для стены);
   - не пересекается с уже размещёнными комнатами. */
static bool floor_room_is_free(const Floor *floor, const Room *room)
{
    int i;

    if (floor == NULL || room == NULL) {
        return false;
    }

    /* Отступ 1 клетка от края карты, чтобы вокруг комнаты оставалась стена. */
    if (room->x < 1 || room->y < 1) {
        return false;
    }
    if (room->x + room->width >= floor->width - 1) {
        return false;
    }
    if (room->y + room->height >= floor->height - 1) {
        return false;
    }

    /* Проверяем пересечение с уже существующими комнатами. */
    for (i = 0; i < floor->roomCount; i++) {
        if (room_intersects(room, &floor->rooms[i], ROOM_PADDING)) {
            return false;
        }
    }

    return true;
}

/* Полностью обнуляет структуру этажа до безопасного состояния. */
static void floor_reset(Floor *floor)
{
    if (floor == NULL) {
        return;
    }

    floor->floorNumber = 0;
    floor->width = 0;
    floor->height = 0;
    floor->tiles = NULL;
    floor->roomCount = 0;
    floor->startPosition.x = 0;
    floor->startPosition.y = 0;
    floor->stairsDown.x = 0;
    floor->stairsDown.y = 0;
    floor->stairsUp.x = 0;
    floor->stairsUp.y = 0;
    floor->seed = 0u;
    floor->isGenerated = false;
    floor->isVisited = false;
}

/* Возвращает индекс этажа в массиве по номеру (номер 1 -> индекс 0). */
static int dungeon_floor_index(int floorNumber)
{
    return floorNumber - 1;
}

/* =========================
   УПРАВЛЕНИЕ ПОДЗЕМЕЛЬЕМ
   ========================= */

bool dungeon_init(Dungeon *dungeon, unsigned int seed)
{
    if (dungeon == NULL) {
        return false;
    }

    dungeon->floors = NULL;
    dungeon->floorCount = 0;
    dungeon->capacity = 0;
    dungeon->currentFloor = -1;
    dungeon->baseSeed = seed;

    /* Этажи создаём лениво: пока не было запроса - ничего не выделяем. */
    return true;
}

void dungeon_free(Dungeon *dungeon)
{
    int i;

    if (dungeon == NULL) {
        return;
    }

    /* Освобождаем каждый этаж по отдельности, затем сам массив. */
    for (i = 0; i < dungeon->floorCount; i++) {
        floor_free(&dungeon->floors[i]);
    }

    free(dungeon->floors);
    dungeon->floors = NULL;
    dungeon->floorCount = 0;
    dungeon->capacity = 0;
    dungeon->currentFloor = -1;
    dungeon->baseSeed = 0u;
}

Floor *dungeon_get_floor(Dungeon *dungeon, int floorNumber)
{
    int index = dungeon_floor_index(floorNumber);

    if (dungeon == NULL || dungeon->floors == NULL) {
        return NULL;
    }

    if (index < 0 || index >= dungeon->floorCount) {
        return NULL;
    }

    return &dungeon->floors[index];
}

unsigned int dungeon_floor_seed(unsigned int baseSeed, int floorNumber)
{
    unsigned int floor_value = (unsigned int)floorNumber;

    /* Небольшое смешивание битов: один и тот же baseSeed даёт разные,
       но детерминированные seed для разных этажей.
       Константы подобраны так, чтобы seed не "склеивались". */
    return baseSeed ^ (floor_value * 2654435761u) ^ (floor_value << 16);
}

bool dungeon_generate_floor(Dungeon *dungeon, int floorNumber)
{
    int index;
    Floor *floor;
    unsigned int seed;
    unsigned int rng_state;
    int attempt;

    if (dungeon == NULL || floorNumber < 1) {
        return false;
    }

    index = dungeon_floor_index(floorNumber);

    /* Если этаж уже есть и он сгенерирован - ничего не делаем. */
    if (index >= 0 && index < dungeon->floorCount) {
        floor = &dungeon->floors[index];
        if (floor->isGenerated && floor->tiles != NULL) {
            return true;
        }
    }

    /* Гарантируем, что в массиве есть место под нужный индекс. */
    if (!dungeon_reserve_floors(dungeon, floorNumber)) {
        return false;
    }

    /* Если мы расширили массив, новые слоты нужно обнулить. */
    while (dungeon->floorCount < floorNumber) {
        floor_reset(&dungeon->floors[dungeon->floorCount]);
        dungeon->floorCount++;
    }

    floor = &dungeon->floors[index];
    if (floor->isGenerated && floor->tiles != NULL) {
        return true;
    }

    seed = dungeon_floor_seed(dungeon->baseSeed, floorNumber);

    /* Если раньше была неудачная попытка, освобождаем старую карту. */
    if (floor->tiles != NULL) {
        floor_free(floor);
    }

    if (!floor_init(floor, floorNumber, MAP_WIDTH, MAP_HEIGHT, seed)) {
        return false;
    }

    /* Генерация может случайно получиться "плохой" (редко, но лучше подстраховаться).
       Поэтому даём несколько попыток, немного меняя состояние генератора. */
    rng_state = seed;
    for (attempt = 0; attempt < 5; attempt++) {
        Position stairs;

        /* Перезаполняем карту стенами перед новой попыткой. */
        map_fill(floor, TILE_WALL);
        floor->roomCount = 0;

        /* Важно: используем локальную копию rng_state для попытки,
           но сохраняем продвижение между попытками, чтобы они отличались. */
        floor->seed = rng_state;

        if (!floor_generate_rooms(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_generate_corridors(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_place_start(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_place_stairs(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }

        /* Проверяем, что до лестницы вниз действительно можно дойти. */
        stairs = floor->stairsDown;
        if (!floor_is_reachable(floor, floor->startPosition, stairs)) {
            rng_state = rng_next(&rng_state);
            continue;
        }

        /* Успех: выставляем видимость вокруг старта и фиксируем состояние. */
        map_update_visibility(floor, floor->startPosition, VIEW_RADIUS);
        floor->isGenerated = true;
        floor->seed = seed;

        /* Если текущий этаж ещё не выбран - делаем этот текущим. */
        if (dungeon->currentFloor < 0) {
            dungeon->currentFloor = index;
        }

        return true;
    }

    /* Все попытки не удались - освобождаем частично созданный этаж. */
    floor_free(floor);
    return false;
}

bool dungeon_go_down(Dungeon *dungeon)
{
    Floor *current;
    int next_number;

    if (dungeon == NULL || dungeon->currentFloor < 0) {
        return false;
    }

    current = &dungeon->floors[dungeon->currentFloor];
    current->isVisited = true;

    next_number = current->floorNumber + 1;

    /* Создаём следующий этаж только когда он реально понадобился. */
    if (!dungeon_generate_floor(dungeon, next_number)) {
        return false;
    }

    dungeon->currentFloor = dungeon_floor_index(next_number);

    /* При входе на этаж (новый или старый) помечаем его посещённым.
       Содержимое уже сохранено в структуре Floor. */
    dungeon->floors[dungeon->currentFloor].isVisited = true;
    return true;
}

bool dungeon_go_up(Dungeon *dungeon)
{
    if (dungeon == NULL || dungeon->currentFloor <= 0) {
        /* Уже на первом этаже или подземелье не готово. */
        return false;
    }

    dungeon->floors[dungeon->currentFloor].isVisited = true;
    dungeon->currentFloor--;
    dungeon->floors[dungeon->currentFloor].isVisited = true;
    return true;
}

/* =========================
   ЖИЗНЕННЫЙ ЦИКЛ ЭТАЖА
   ========================= */

bool floor_init(Floor *floor, int floorNumber, int width, int height, unsigned int seed)
{
    if (floor == NULL || floorNumber < 1) {
        return false;
    }

    /* Сначала приводим структуру в безопасное состояние. */
    floor_reset(floor);

    floor->floorNumber = floorNumber;
    floor->seed = seed;
    floor->isGenerated = false;
    floor->isVisited = false;
    floor->roomCount = 0;

    /* Создаём карту (map_init заполнит её стенами и обнулит туман войны). */
    if (!map_init(floor, width, height)) {
        floor_reset(floor);
        return false;
    }

    return true;
}

void floor_free(Floor *floor)
{
    if (floor == NULL) {
        return;
    }

    /* Освобождаем только то, чем владеет этаж (пока это только tiles). */
    map_free(floor);
    floor_reset(floor);
}

/* =========================
   ГЕНЕРАЦИЯ ЭТАЖА
   ========================= */

bool floor_generate_rooms(Floor *floor)
{
    unsigned int rng_state;
    int target_count;
    int attempts;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    /* Локальное состояние генератора: зависит от seed этажа.
       Никаких глобальных переменных. */
    rng_state = floor->seed;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    target_count = rng_range(&rng_state, MIN_ROOMS, MAX_ROOMS);
    attempts = 0;
    floor->roomCount = 0;

    /* Пытаемся разместить target_count комнат, но не бесконечно. */
    while (floor->roomCount < target_count && attempts < ROOM_PLACEMENT_ATTEMPTS) {
        Room room;

        room.width = rng_range(&rng_state, MIN_ROOM_WIDTH, MAX_ROOM_WIDTH);
        room.height = rng_range(&rng_state, MIN_ROOM_HEIGHT, MAX_ROOM_HEIGHT);

        /* Диапазон позиций учитывает стены по краям карты. */
        room.x = rng_range(&rng_state, 1, floor->width - room.width - 2);
        room.y = rng_range(&rng_state, 1, floor->height - room.height - 2);

        attempts++;

        if (!floor_room_is_free(floor, &room)) {
            continue;
        }

        /* Комната подходит - вырезаем пол и сохраняем её. */
        floor_carve_room(floor, &room);
        floor->rooms[floor->roomCount] = room;
        floor->roomCount++;
    }

    /* Сохраняем продвинутое состояние RNG обратно в seed,
       чтобы следующие этапы генерации продолжили ту же последовательность. */
    floor->seed = rng_state;

    return floor->roomCount >= MIN_ROOMS;
}

bool floor_generate_corridors(Floor *floor)
{
    unsigned int rng_state;
    int i;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    if (floor->roomCount < 2) {
        return false;
    }

    rng_state = floor->seed;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    /* Соединяем каждую комнату с предыдущей.
       Этого достаточно, чтобы граф комнат стал связным. */
    for (i = 1; i < floor->roomCount; i++) {
        Position from = room_center(&floor->rooms[i - 1]);
        Position to = room_center(&floor->rooms[i]);
        floor_carve_corridor(floor, from, to, &rng_state);
    }

    floor->seed = rng_state;
    return true;
}

bool floor_place_start(Floor *floor)
{
    if (floor == NULL || floor->roomCount <= 0) {
        return false;
    }

    /* Простое и предсказуемое правило: старт в центре первой комнаты. */
    floor->startPosition = room_center(&floor->rooms[0]);
    return map_is_inside(floor, floor->startPosition.x, floor->startPosition.y);
}

bool floor_place_stairs(Floor *floor)
{
    int farthest_index;
    int farthest_distance;
    int i;

    if (floor == NULL || floor->roomCount <= 0) {
        return false;
    }

    /* Ищем комнату, центр которой дальше всего от старта.
       Так игроку придётся пройти через уровень, а не спуститься сразу. */
    farthest_index = 0;
    farthest_distance = -1;

    for (i = 0; i < floor->roomCount; i++) {
        Position center = room_center(&floor->rooms[i]);
        int dx = center.x - floor->startPosition.x;
        int dy = center.y - floor->startPosition.y;
        int distance = dx * dx + dy * dy;

        if (distance > farthest_distance) {
            farthest_distance = distance;
            farthest_index = i;
        }
    }

    floor->stairsDown = room_center(&floor->rooms[farthest_index]);
    if (!map_set_tile(floor, floor->stairsDown.x, floor->stairsDown.y, TILE_STAIRS_DOWN)) {
        return false;
    }

    /* Лестница вверх нужна только начиная со второго этажа. */
    if (floor->floorNumber > 1) {
        floor->stairsUp = floor->startPosition;
        if (!map_set_tile(floor, floor->stairsUp.x, floor->stairsUp.y, TILE_STAIRS_UP)) {
            return false;
        }
    } else {
        /* На первом этаже лестницы вверх нет - ставим "пустую" позицию. */
        floor->stairsUp.x = -1;
        floor->stairsUp.y = -1;
    }

    /* Стартовая позиция должна оставаться проходимой.
       Если лестница вверх совпала со стартом, это нормально:
       клетка stairs_up и так проходима. */
    return true;
}

bool floor_is_reachable(const Floor *floor, Position from, Position to)
{
    int width;
    int height;
    size_t count;
    unsigned char *visited;
    Position *queue;
    int head;
    int tail;
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    if (!map_is_inside(floor, from.x, from.y) || !map_is_inside(floor, to.x, to.y)) {
        return false;
    }

    /* Тривиальный случай. */
    if (from.x == to.x && from.y == to.y) {
        return true;
    }

    if (!map_is_walkable(floor, from.x, from.y) || !map_is_walkable(floor, to.x, to.y)) {
        return false;
    }

    width = floor->width;
    height = floor->height;
    count = (size_t)width * (size_t)height;

    /* visited - отметка посещённых клеток, queue - очередь BFS.
       BFS подходит идеально: нам нужен факт достижимости, а не кратчайший путь. */
    visited = (unsigned char *)calloc(count, 1);
    queue = (Position *)malloc(count * sizeof(Position));
    if (visited == NULL || queue == NULL) {
        free(visited);
        free(queue);
        return false;
    }

    head = 0;
    tail = 0;

    queue[tail++] = from;
    visited[(size_t)from.y * (size_t)width + (size_t)from.x] = 1u;

    while (head < tail) {
        Position current = queue[head++];
        int i;

        /* Проверяем 4 соседей (вверх/вниз/влево/вправо). */
        for (i = 0; i < 4; i++) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];
            size_t index;

            if (!map_is_inside(floor, nx, ny)) {
                continue;
            }

            index = (size_t)ny * (size_t)width + (size_t)nx;
            if (visited[index]) {
                continue;
            }
            if (!map_is_walkable(floor, nx, ny)) {
                continue;
            }

            /* Цель достигнута - путь существует. */
            if (nx == to.x && ny == to.y) {
                free(visited);
                free(queue);
                return true;
            }

            visited[index] = 1u;
            queue[tail].x = nx;
            queue[tail].y = ny;
            tail++;
        }
    }

    free(visited);
    free(queue);
    return false;
}

bool floor_find_free_position(const Floor *floor, Position *out)
{
    unsigned int rng_state;
    int attempts;
    int max_attempts;

    if (floor == NULL || out == NULL || floor->tiles == NULL) {
        return false;
    }

    /* Для выбора позиции используем seed этажа как основу,
       но сдвигаем его, чтобы не получать одну и ту же точку при каждом вызове
       в рамках одного процесса генерации. Вызывающая сторона может
       дополнительно варьировать результат через собственный RNG.
       Здесь делаем простой перебор случайных кандидатов. */
    rng_state = floor->seed ^ 0xA5A5A5A5u;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    max_attempts = floor->width * floor->height;
    for (attempts = 0; attempts < max_attempts; attempts++) {
        int x = rng_range(&rng_state, 1, floor->width - 2);
        int y = rng_range(&rng_state, 1, floor->height - 2);
        const Tile *tile = map_tile_at_const(floor, x, y);

        if (tile == NULL) {
            continue;
        }

        /* Подходит только обычный пол. */
        if (tile->type != TILE_FLOOR) {
            continue;
        }

        /* Не ставим на старт и не ставим на лестницы. */
        if (x == floor->startPosition.x && y == floor->startPosition.y) {
            continue;
        }
        if (x == floor->stairsDown.x && y == floor->stairsDown.y) {
            continue;
        }
        if (x == floor->stairsUp.x && y == floor->stairsUp.y) {
            continue;
        }

        out->x = x;
        out->y = y;
        return true;
    }

    return false;
}
