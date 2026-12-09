#include "ui.h"
#include "game.h"
#include "dungeon.h" 
#include "map.h" 
#include <stdio.h>
#include <string.h>


//Инициализация интерфейса

void ui_init(void){
    ui_clear();

    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n\n");

}

//очистка экрана
void ui_clear(void){
    printf("\033[2J\033[H");
    fflush(stdout);
}

void ui_draw_main_menu(void){
    
    ui_clear();

    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n\n");    

    printf("       1. Новая игра\n");
    printf("       2. Продолжить\n");
    printf("       3. Выход\n\n");

    printf("Выберите действие: ");
    fflush(stdout);

}

//Выбор в меню

UIMenuChoice ui_get_menu_choice(void){
    char input[32];

    if (fgets(input, sizeof(input), stdin) == NULL) return UI_MENU_EXIT;

    switch (input[0]){
        case '1':
            return UI_MENU_NEW_GAME;
        
        case '2':
            return UI_MENU_CONTINUE;

        case '3':
            return UI_MENU_EXIT;

        default:
            return UI_MENU_INVALID;

    }
}
UICommand ui_get_input(void){
        char input[32];

        printf("\nКоманда: ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) return UI_CMD_EXIT;

        switch (input[0]){
            case 'w':
            case 'W':
                return UI_CMD_MOVE_UP;
            case 's':
            case 'S':
                return UI_CMD_MOVE_DOWN;
            case 'a':
            case 'A':
                return UI_CMD_MOVE_LEFT;
            case 'd':
            case 'D':
                return UI_CMD_MOVE_RIGHT;
            case 'e':
            case 'E':
                return UI_CMD_INTERACT;

            case 'i':
            case 'I':
                return UI_CMD_INVENTORY;

            case 'c':
            case 'C':
                return UI_CMD_STATS;

            case 'm':
            case 'M':
                return UI_CMD_MAP;

            case 'b':
            case 'B':
                return UI_CMD_BACK;

            case 27:
                return UI_CMD_BACK;

            default:
                return UI_CMD_NONE;
        }  
}


void ui_shutdown(void){
    printf("\nСпасибо за игру!\n");
}

/* =========================
   ПОСТОЯННОЕ ИГРОВОЕ ПОЛЕ
   ========================= */
// Символ отрисовки
static char ui_tile_to_char(TileType type)
{
    switch (type) {
        case TILE_WALL:       return '#';
        case TILE_DOOR:       return '+';
        case TILE_FLOOR:      return '.';
        case TILE_STAIRS_DOWN:return '>';
        case TILE_STAIRS_UP:  return '<';
        case TILE_LIFT:       return 'H';
        default:              return '?';
    }
}

static char ui_monster_to_char(const Monster *monster)
{
    if (monster == NULL) return '?';
    if (monster->boss > 0) return 'B';

    switch (monster->type) {
        case MONSTER_SKELETON: return 'S';
        case MONSTER_GOBLIN:   return 'G';
        case MONSTER_ORC:      return 'O';
        case MONSTER_SLIME:    return 'J';
        case MONSTER_BOSS:     return 'B';
        default:               return 'M';
    }
}

void ui_draw_game(unsigned int turn, Position playerPosition, const Floor *floor)
{
    if (floor == NULL || floor->tiles == NULL) return;

    ui_clear();
    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n");
    printf("Ход: %u\n", turn);
    printf("Этаж: %d\n", floor->floorNumber);
    printf("Координаты: X=%d Y=%d\n\n", playerPosition.x, playerPosition.y);

    for (int y = 0; y < floor->height; ++y) {
        for (int x = 0; x < floor->width; ++x) {
            const Tile *tile = map_tile_at_const(floor, x, y);
            if (tile == NULL) {
                putchar(' ');
                continue;
            }

            if (x == playerPosition.x && y == playerPosition.y) {
                putchar('@');
                continue;
            }

            if (!tile->visible) {
                putchar(tile->explored ? ui_tile_to_char(tile->type) : ' ');
                continue;
            }

            const Monster *monster = NULL;
            for (int i = 0; i < floor->monsterCount; ++i) {
                const Monster *candidate = &floor->monsters[i];
                if (candidate->alive && candidate->x == x && candidate->y == y) {
                    monster = candidate;
                    break;
                }
            }
            if (monster != NULL) {
                putchar(ui_monster_to_char(monster));
                continue;
            }

            const Chest *chest = NULL;
            for (int i = 0; i < floor->chestCount; ++i) {
                const Chest *candidate = &floor->chests[i];
                if (candidate->pos.x == x && candidate->pos.y == y) {
                    chest = candidate;
                    break;
                }
            }
            if (chest != NULL) {
                putchar(chest->isOpened ? 'o' : '$');
                continue;
            }

            putchar(ui_tile_to_char(tile->type));
        }
        putchar('\n');
    }

    printf("\n@ - Вы\n");
    printf("S - Скелет   G - Гоблин   O - Орк   J - Слизень\n");
    printf("B - Босс     $ - Закрытый сундук   o - Открытый сундук\n");
    printf("# - Стена    . - Пол    + - Дверь\n");
    printf("> - Лестница вниз   < - Лестница вверх   H - Лифт\n");
    printf("\nУПРАВЛЕНИЕ:\n");
    printf("W A S D - Движение / атака при столкновении с мобом\n");
    printf("E - Открыть сундук / лестница / лифт\n");
    printf("I - Инвентарь\n");
    printf("C - Характеристики\n");
    printf("M - Карта подземелья\n");
    printf("B - Главное меню\n");
}

/* =========================
   ВРЕМЕННОЕ ИГРОВОЕ ПОЛЕ
   ========================= */

void ui_draw_game_placeholder(unsigned int turn, Position playerPosition, unsigned int floorNumber)
{
    ui_clear();

    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n");

    printf("Ход: %u\n", turn);
    printf("Этаж: %u\n", floorNumber);
    printf("Координаты: Х=%d Y=%d \n\n", playerPosition.x, playerPosition.y);

    for (int y = 0; y < UI_TEST_MAP_HEIGHT; y++){
        for (int x = 0; x < UI_TEST_MAP_WIDTH; x++){
            if (x == playerPosition.x && y == playerPosition.y){
                putchar('@');
            }
            else if (x == 0 || x == UI_TEST_MAP_WIDTH - 1 || 
                y == 0 || y == UI_TEST_MAP_HEIGHT - 1){
                    putchar('#');
            }
            else if (x == UI_TEST_MAP_WIDTH - 2 && y == UI_TEST_MAP_HEIGHT -2){
                putchar('>');
            }
            else{
                putchar('.');
            }
        }
        putchar('\n');
    }

    if (playerPosition.x == UI_TEST_MAP_WIDTH - 2 
        && playerPosition.y == UI_TEST_MAP_HEIGHT - 2){
            printf("\n Вы стоите на лестницу. Нажмите E для спуска\n");
        }

    printf("\n@ - Рыцарь\n");
    printf("# - Стена\n");
    printf(". - Пол\n");
    printf("> - Лестница\n");

    printf("\nУПРАВЛЕНИЕ:\n");
    printf("W A S D - Движение\n");
    printf("E - Взаимодействие\n");
    printf("I - Инвентарь\n");
    printf("C - Характеристики\n");
    printf("M - Карта подземелья\n");
    printf("B - Назад\n");
    printf("ESC - Главное меню\n");
}

/* =========================
   МЕНЮ ЛИФТА
   ========================= */

void ui_draw_elevator_menu(void)
{
    ui_clear();
    printf("====================================\n");
    printf("             ЛИФТ                   \n");
    printf("====================================\n\n");
    printf("Лифт позволяет перемещаться только между уже посещёнными этажами,\n");
    printf("на которых установлен лифт.\n\n");
}

/* =========================
   ИНВЕНТАРЬ
   ========================= */

void ui_draw_inventory(const Player *player)
{
    ui_clear();
    if (player == NULL) return;
    printf("====================================\n");
    printf("             ИНВЕНТАРЬ              \n");
    printf("====================================\n\n");

    const Inventory *inv = &player->inventory;

    printf("Вместимость: %d / %d\n", inv->itemCount, inv->capacity);
    if (inv->itemCount == 0){
        printf("Инвентарь пуст \n");
    }
    else
    {
        for (int i = 0; i < inv->itemCount; i++){
            const Item *item = &inv->items[i];
            printf("%d. %s", i + 1, item->name);
            if (item->quantity > 1){
                printf("  x%d", item->quantity);
            }
            printf("\n");
        }
    }
    printf("\n====================================\n");
    printf("             ЭКИПИРОВКА             \n");
    printf("====================================\n\n");
    const Equipment *equ = &player->equipment;
    if (equ->hasItem[SLOT_WEAPON] == true){
        printf("1. Оружие: %s\n",equ->slots[SLOT_WEAPON].name);
    }else{
        printf("1. Оружие: Нет\n");
    }
    if (equ->hasItem[SLOT_SHIELD] == true){
        printf("2. Щит: %s\n",equ->slots[SLOT_SHIELD].name);
    }else{
        printf("2. Щит: Нет\n");
    }
    if (equ->hasItem[SLOT_HELMET] == true){
        printf("3. Шлем: %s\n",equ->slots[SLOT_HELMET].name);
    }else{
        printf("3. Шлем: Нет\n");
    }
    if (equ->hasItem[SLOT_ARMOR] == true){
        printf("4. Броня: %s\n",equ->slots[SLOT_ARMOR].name);
    }else{
        printf("4. Броня: Нет\n");
    }
    if (equ->hasItem[SLOT_ACCESSORY] == true){
        printf("5. Аксессуар: %s\n",equ->slots[SLOT_ACCESSORY].name);
    }else{
        printf("5. Аксессуар: Нет\n");
    }
}

/*Выбор предмета*/
int ui_get_inventory_choice(int itemCount){
    int choice;
    printf("\nВыберите предмет (0 - назад): ");
    if (scanf("%d", &choice) != 1){
        while (getchar() != '\n');
        return -1;
    }

    if (choice < 0 || choice > itemCount){
        return -1;
    }
    return choice;
}

/*Меню действий с предметов*/
int ui_get_item_action(const Item *item){
    if (item == NULL) return -1;
    printf("\nДействия с предметом\n");
    EquipmentSlot slot;
    printf("1. Экипировать.\n");
    printf("2. Использовать.\n");
    printf("3. Выбросить\n");
    printf("0. Назад\n");
    int choice;
    if (scanf("%d", &choice) != 1){
        while (getchar() != '\n');
        return -1;
    }
    if (choice < 0 || choice > 3) return -1;
    if (choice == 1 && item_type_to_slot(item->type, &slot) != RESULT_OK){
        printf("Данный тип предметов нельзя экипировать\n");
        return -1;
    }
    if (choice == 2 && !item->isUsable){
        printf("Данный тип предметов нельзя использовать\n");
        return -1;
    }
    return choice;
}

/* =========================
   ХАРАКТЕРИСТИКИ
   ========================= */

void ui_draw_stats(const Player *player)
{
    if (player == NULL) return;

    ui_clear();

    printf("====================================\n");
    printf("          ХАРАКТЕРИСТИКИ            \n");
    printf("====================================\n\n");

    printf("Имя: %s\n", player->name);
    printf("- Уровень: %d\n", player->level);
    printf("- Опыт: %d\n", player->experience);
    printf("- Здоровье: %d / %d\n", player->health, player->maxHealth);
    printf("- Сила: %d\n", player->strength);
    printf("- Защита: %d\n", player->defense);
    printf("- Ловкость: %d\n", player->agility);
    printf("- Шанс критического удара: %.0f%%\n",
        player->critChance * 100.0f);
}

/* =========================
   КАРТА ПОДЗЕМЕЛЬЯ
   ========================= */

void ui_draw_dungeon_map(const Dungeon *dungeon)
{
    if (dungeon == NULL || dungeon->floors == NULL) return;
    ui_clear();

    printf("====================================\n");
    printf("          КАРТА ПОДЗЕМЕЛЬЯ          \n");
    printf("====================================\n\n");

    for (int i = 0; i < dungeon->floorCount; ++i) {
        const Floor *floor = &dungeon->floors[i];
        printf("Этаж № %d", floor->floorNumber);
        if (i == dungeon->currentFloor) printf("  @ (текущий)");
        else if (floor->isVisited) printf("  ✓ (посещён)");
        else printf("  ? (не посещён)");

        if (floor->stairsUp.x >= 0 && floor->stairsUp.y >= 0) printf("  < вверх");
        if (floor->stairsDown.x >= 0 && floor->stairsDown.y >= 0) printf("  > вниз");
        if (floor->hasLift) printf("  H лифт");
        putchar('\n');

        if (i < dungeon->floorCount - 1) printf("    |\n");
    }
}

/* =========================
   ВЫВОД СООБЩЕНИЯ
   ========================= */

void ui_show_message(const char *message)
{
    if (message == NULL)
        return;

    printf("\n%s\n", message);
    fflush(stdout);
}

/* =========================
   ОЖИДАНИЕ ENTER
   ========================= */

void ui_wait_for_enter(void)
{
    char input[8];

    printf("\nНажмите Enter для продолжения...");
    fflush(stdout);

    (void)fgets(input, sizeof(input), stdin);
}