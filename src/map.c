#include "dungeon.h"

#include <stdlib.h>

/* =========================
   ВНУТРЕННИЕ ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
   ========================= */

/* Превращает координаты (x, y) в индекс одномерного массива.
   Предполагается, что координаты уже проверены через map_is_inside(). */
static int map_index(const Floor *floor, int x, int y)
{
    return y * floor->width + x;
}

/* Возвращает знак числа: -1, 0 или 1.
   Нужен для шага алгоритма Брезенхэма. */
static int sign_int(int value)
{
    if (value < 0) {
        return -1;
    }
    if (value > 0) {
        return 1;
    }
    return 0;
}

/* =========================
   ИНИЦИАЛИЗАЦИЯ И ПАМЯТЬ
   ========================= */

bool map_init(Floor *floor, int width, int height)
{
    size_t count;
    size_t i;

    /* Защита от некорректных аргументов. */
    if (floor == NULL || width <= 0 || height <= 0) {
        return false;
    }

    count = (size_t)width * (size_t)height;
    floor->tiles = (Tile *)malloc(count * sizeof(Tile));
    if (floor->tiles == NULL) {
        return false;
    }

    floor->width = width;
    floor->height = height;

    /* По умолчанию вся карта - непроходимая стена и "неизведана". */
    for (i = 0; i < count; i++) {
        floor->tiles[i].type = TILE_WALL;
        floor->tiles[i].visible = false;
        floor->tiles[i].explored = false;
    }

    return true;
}

void map_free(Floor *floor)
{
    if (floor == NULL) {
        return;
    }

    free(floor->tiles);
    floor->tiles = NULL;
    floor->width = 0;
    floor->height = 0;
}

void map_fill(Floor *floor, TileType type)
{
    int y;
    int x;

    if (floor == NULL || floor->tiles == NULL) {
        return;
    }

    /* Проходим по всей сетке и меняем только тип клетки.
       Флаги видимости не трогаем - ими управляет туман войны. */
    for (y = 0; y < floor->height; y++) {
        for (x = 0; x < floor->width; x++) {
            floor->tiles[map_index(floor, x, y)].type = type;
        }
    }
}

/* =========================
   ДОСТУП К КЛЕТКАМ
   ========================= */

bool map_is_inside(const Floor *floor, int x, int y)
{
    if (floor == NULL) {
        return false;
    }

    return x >= 0 && y >= 0 && x < floor->width && y < floor->height;
}

Tile *map_tile_at(Floor *floor, int x, int y)
{
    if (!map_is_inside(floor, x, y) || floor->tiles == NULL) {
        return NULL;
    }

    return &floor->tiles[map_index(floor, x, y)];
}

const Tile *map_tile_at_const(const Floor *floor, int x, int y)
{
    if (!map_is_inside(floor, x, y) || floor->tiles == NULL) {
        return NULL;
    }

    return &floor->tiles[map_index(floor, x, y)];
}

bool map_set_tile(Floor *floor, int x, int y, TileType type)
{
    Tile *tile = map_tile_at(floor, x, y);

    if (tile == NULL) {
        return false;
    }

    tile->type = type;
    return true;
}

bool map_is_walkable(const Floor *floor, int x, int y)
{
    const Tile *tile = map_tile_at_const(floor, x, y);

    if (tile == NULL) {
        return false;
    }

    /* Стена - единственный непроходимый тип.
       Пол, дверь, лестницы и лифт проходимы. */
    return tile->type == TILE_FLOOR ||
           tile->type == TILE_DOOR ||
           tile->type == TILE_STAIRS_DOWN ||
           tile->type == TILE_STAIRS_UP ||
           tile->type == TILE_LIFT;
}

/* =========================
   ТУМАН ВОЙНЫ И ВИДИМОСТЬ
   ========================= */

bool map_has_line_of_sight(const Floor *floor, Position from, Position to)
{
    int x;
    int y;
    int dx;
    int dy;
    int step_x;
    int step_y;
    int error;

    if (floor == NULL) {
        return false;
    }

    if (!map_is_inside(floor, from.x, from.y) || !map_is_inside(floor, to.x, to.y)) {
        return false;
    }

    /* Алгоритм Брезенхэма: идём по клеткам от from к to.
       Если по пути встретили стену (и это не цель) - обзор заблокирован.
       Саму стену видно: поэтому проверка стены идёт после проверки цели. */
    x = from.x;
    y = from.y;
    dx = abs(to.x - from.x);
    dy = abs(to.y - from.y);
    step_x = sign_int(to.x - from.x);
    step_y = sign_int(to.y - from.y);
    error = dx - dy;

    while (1) {
        const Tile *tile = map_tile_at_const(floor, x, y);

        if (tile == NULL) {
            return false;
        }

        /* Дошли до цели - линия видимости есть. */
        if (x == to.x && y == to.y) {
            return true;
        }

        /* Стена блокирует свет, но мы проверяем это только после того,
           как убедились, что текущая клетка - не цель. */
        if (tile->type == TILE_WALL) {
            return false;
        }

        /* Классический шаг Брезенхэма по двум осям. */
        {
            int doubled_error = error * 2;

            if (doubled_error > -dy) {
                error -= dy;
                x += step_x;
            }
            if (doubled_error < dx) {
                error += dx;
                y += step_y;
            }
        }
    }
}

void map_update_visibility(Floor *floor, Position player, int radius)
{
    int y;
    int x;
    int min_x;
    int max_x;
    int min_y;
    int max_y;
    int radius_squared;

    if (floor == NULL || floor->tiles == NULL || radius < 0) {
        return;
    }

    /* Шаг 1: скрываем всё. explored при этом НЕ трогаем,
       чтобы ранее увиденные клетки остались "исследованными". */
    for (y = 0; y < floor->height; y++) {
        for (x = 0; x < floor->width; x++) {
            floor->tiles[map_index(floor, x, y)].visible = false;
        }
    }

    /* Ограничиваем область проверки квадратом вокруг игрока,
       чтобы не перебирать всю карту зря. */
    min_x = player.x - radius;
    max_x = player.x + radius;
    min_y = player.y - radius;
    max_y = player.y + radius;

    if (min_x < 0) {
        min_x = 0;
    }
    if (max_x >= floor->width) {
        max_x = floor->width - 1;
    }
    if (min_y < 0) {
        min_y = 0;
    }
    if (max_y >= floor->height) {
        max_y = floor->height - 1;
    }

    radius_squared = radius * radius;

    /* Шаг 2 и 3: клетки в радиусе и на линии видимости
       становятся видимыми и помечаются как исследованные. */
    for (y = min_y; y <= max_y; y++) {
        for (x = min_x; x <= max_x; x++) {
            int dx = x - player.x;
            int dy = y - player.y;
            Position target;

            /* Быстрая отсечка по кругу (квадрат расстояния). */
            if (dx * dx + dy * dy > radius_squared) {
                continue;
            }

            target.x = x;
            target.y = y;
            if (map_has_line_of_sight(floor, player, target)) {
                Tile *tile = map_tile_at(floor, x, y);
                if (tile != NULL) {
                    tile->visible = true;
                    tile->explored = true;
                }
            }
        }
    }
}

bool map_is_visible(const Floor *floor, int x, int y)
{
    const Tile *tile = map_tile_at_const(floor, x, y);

    if (tile == NULL) {
        return false;
    }

    return tile->visible;
}

bool map_is_explored(const Floor *floor, int x, int y)
{
    const Tile *tile = map_tile_at_const(floor, x, y);

    if (tile == NULL) {
        return false;
    }

    return tile->explored;
}

/* =========================
   ГЕОМЕТРИЯ КОМНАТ
   ========================= */

bool room_intersects(const Room *a, const Room *b, int padding)
{
    int left_a;
    int right_a;
    int top_a;
    int bottom_a;
    int left_b;
    int right_b;
    int top_b;
    int bottom_b;

    if (a == NULL || b == NULL) {
        return false;
    }

    /* Расширяем границы комнаты A на padding в каждую сторону.
       Если после этого прямоугольники пересекаются - комнаты слишком близко. */
    left_a = a->x - padding;
    right_a = a->x + a->width + padding;
    top_a = a->y - padding;
    bottom_a = a->y + a->height + padding;

    left_b = b->x;
    right_b = b->x + b->width;
    top_b = b->y;
    bottom_b = b->y + b->height;

    /* Стандартная проверка пересечения двух AABB-прямоугольников. */
    if (left_a >= right_b || right_a <= left_b) {
        return false;
    }
    if (top_a >= bottom_b || bottom_a <= top_b) {
        return false;
    }

    return true;
}

bool room_contains(const Room *room, int x, int y)
{
    if (room == NULL) {
        return false;
    }

    return x >= room->x &&
           y >= room->y &&
           x < room->x + room->width &&
           y < room->y + room->height;
}

Position room_center(const Room *room)
{
    Position center;

    /* Безопасное значение по умолчанию. */
    center.x = 0;
    center.y = 0;

    if (room == NULL) {
        return center;
    }

    center.x = room->x + room->width / 2;
    center.y = room->y + room->height / 2;
    return center;
}
