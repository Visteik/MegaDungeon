#include "ui.h"
#include "game.h"
#include "dungeon.h" 
#include "map.h" 
#include <stdio.h>
#include <string.h>


/* Инициализация игры.
   Возвращает false при ошибке.
*/
bool game_init(Game *game){
    
    if (game == NULL) return false;
    memset(game, 0, sizeof(Game));
    game->state = GAME_MENU;
    game->turn = 0;
    game->isRunning = true; 
    return true;
}
unsigned int seed = 12345;
/* Запуск игрового процесса */
void game_start(Game *game){
    if (game == NULL) return;

    while (game->isRunning){
        switch (game->state){
            case GAME_MENU:
                
                    ui_draw_main_menu();

                    UIMenuChoice choice = ui_get_menu_choice();

                    switch(choice){
                        case UI_MENU_NEW_GAME:
                        {
                            game->turn = 0;
                            
                            if (!dungeon_init(&game->dungeon, seed))
                            {
                                // Обработка ошибки
                                return;
                            }
                            if (!dungeon_generate_floor(&game->dungeon, 1)){
                                dungeon_free(&game->dungeon);
                                return;
                            }
                            Floor *floor = dungeon_get_floor(&game->dungeon, 1);
                            if (floor == NULL) {
                                dungeon_free(&game->dungeon);
                                return;
                            }
                            floor->isVisited = true;
                            ActionResult result = player_init(&game->player, 
                                "Knight", floor->startPosition.x, 
                                floor->startPosition.y); 
                            if (result != RESULT_OK){
                                dungeon_free(&game->dungeon);
                                return;
                            }
                            game->state = GAME_PLAYING;
                            break;
                        }    
                        case UI_MENU_CONTINUE:
                            ui_show_message("Сохранений нет");
                            ui_wait_for_enter();
                            break;
                        case UI_MENU_EXIT:
                            game->state = GAME_EXIT;
                            game->isRunning = false;
                            break;
                        case UI_MENU_INVALID:        
                        default:
                            ui_show_message("неверный выбор");
                            ui_wait_for_enter();
                            break;
                        
                    }
                    break;    
                
            case GAME_PLAYING:
                game_update(game);
                break;
            case GAME_INVENTORY:
            {
                ui_draw_inventory(&game->player);
                int itemCount = game->player.inventory.itemCount;
                int choiceItem = ui_get_inventory_choice(itemCount);
                if (choiceItem == 0){
                game->state = GAME_PLAYING;
                break;
                }
                if (choiceItem == -1){
                    printf("Неккоректный ввод");
                    ui_wait_for_enter();
                    break;
                }
                Item *selectedItem = &game->player.inventory.items[choiceItem - 1];
                int action = ui_get_item_action(selectedItem);
                switch (action)
                {
                case 0:
                    /* назад */
                    break;
                case 1:
                /*Экипировать*/
                    ActionResult resultEqu = equipment_equip(&game->player, selectedItem->id);

                    if (resultEqu == RESULT_OK){
                        ui_show_message("Предмет экипирован");
                    }
                    else{
                        ui_show_message("Не удалось экипировать предмет");
                    }
                    ui_wait_for_enter();
                    break;
                case 2:
                /*Использовать*/
                    ActionResult resultUs = item_use(&game->player, selectedItem->id);

                    if (resultUs == RESULT_OK){
                        ui_show_message("Предмет использован");

                    }
                    else{
                        ui_show_message("Не удалось использовать предмет.");
                    }
                    ui_wait_for_enter();
                    break;
                case 3:
                /*Выбросить*/
                    ActionResult resultRem = inventory_remove_item(&game->player.inventory, selectedItem->id, 1);
                    if (resultRem == RESULT_OK){
                        ui_show_message("Предмет выброшен");

                    }
                    else{
                        ui_show_message("Не удалось выбросить предмет.");
                    }
                    ui_wait_for_enter();
                    break;
                    

                default:
                    ui_show_message("Некорректное действие.");
                    ui_wait_for_enter();
                    break;
                }
                game->state = GAME_PLAYING;
                break;

            }
            case GAME_DUNGEON_MAP:
                    ui_draw_dungeon_map(&game->dungeon);
                    ui_wait_for_enter();
                    game->state = GAME_PLAYING;
                    break;
            case GAME_GAME_OVER:
                    ui_clear();
                    ui_show_message("Потрачено");
                    ui_wait_for_enter();

                    game->state = GAME_MENU;
                    break;                    
            case GAME_EXIT:
                    game->state = GAME_EXIT;
                    game->isRunning = false;
                    break;
            default:
                    game->state = GAME_MENU;
                    break;
        }
    }
}

/* Обновление игрового цикла */
void game_update(Game *game){
    if (game == NULL) return;
    if (game->dungeon.currentFloor < 0) return;
    if (game->dungeon.currentFloor >= game->dungeon.floorCount) return;
    if (game->dungeon.floors[game->dungeon.currentFloor].isGenerated == false) return;
    Floor *floor = &game->dungeon.floors[game->dungeon.currentFloor];
    ui_draw_game(
        game->turn, 
        game->player.pos, floor);
    UICommand command = ui_get_input();
    bool turnSpent = game_process_action(game, command);

    if (turnSpent){
        game_next_turn(game);
        game_check_state(game);
    }
}

/* Обработка команды игрока.
   Возвращает true, если действие потратило ход.
*/
bool game_process_action(Game *game, UICommand command){
    if (game == NULL) return false;
    if (game->dungeon.currentFloor < 0) return false;
    if (game->dungeon.currentFloor >= game->dungeon.floorCount) return false;
    Floor *floor = &game->dungeon.floors[game->dungeon.currentFloor];

    switch(command){
        case UI_CMD_MOVE_UP:
        case UI_CMD_MOVE_DOWN:
        case UI_CMD_MOVE_LEFT:
        case UI_CMD_MOVE_RIGHT:
        {
            Position nextPosition = game->player.pos;
            switch (command){
                case UI_CMD_MOVE_UP:
                    nextPosition.y--;
                    break;
                case UI_CMD_MOVE_DOWN:
                    nextPosition.y++;
                    break;            
                case UI_CMD_MOVE_LEFT:
                    nextPosition.x--;
                    break;
                case UI_CMD_MOVE_RIGHT:
                    nextPosition.x++;
                    break;
                default:
                    return false;
            }
        
            if (!map_is_walkable(floor, nextPosition.x, nextPosition.y)) {
                ui_show_message("Вы упёрлись в стену!");
                ui_wait_for_enter();
                return false;
            }
            game->player.pos = nextPosition;
            map_update_visibility(floor, game->player.pos, VIEW_RADIUS);
            return true;
        }
        case UI_CMD_INTERACT:
        {
            Tile *tile = map_tile_at(floor, game->player.pos.x, game->player.pos.y);
            if (tile != NULL && tile->type == TILE_STAIRS_DOWN){
                int newFloorNumber = floor->floorNumber + 1;
                if (!dungeon_generate_floor(&game->dungeon, newFloorNumber)){
                    ui_show_message("Ошибка генерации этажа");
                    ui_wait_for_enter();
                    return false;
                }
                Floor *nextFloor = dungeon_get_floor(&game->dungeon, newFloorNumber);
                if (nextFloor == NULL) {
                    ui_show_message("Ошибка генерации номера этажа");
                    ui_wait_for_enter();
                    return false;
                }
                game->dungeon.currentFloor = newFloorNumber - 1;
                game->player.pos = nextFloor->stairsUp;
                nextFloor->isVisited = true;
                map_update_visibility(nextFloor, game->player.pos, VIEW_RADIUS);
                ui_show_message("Вы спустились на следующий этаж!");
                ui_wait_for_enter();
                
                return true;
            }
            if (tile != NULL && tile->type == TILE_STAIRS_UP){
                if (floor->floorNumber <= 1) return false;
                int previousFloorNumber = floor->floorNumber -1;
                Floor *previousFloor = dungeon_get_floor(&game->dungeon, previousFloorNumber);
                if (previousFloor == NULL){
                    ui_show_message("Ошибка загрузки предыдущего этажа");
                    ui_wait_for_enter();
                    return false;
                }
                game->dungeon.currentFloor = previousFloorNumber - 1;
                game->player.pos = previousFloor->stairsDown;
                previousFloor->isVisited = true;
                map_update_visibility(previousFloor, game->player.pos, VIEW_RADIUS);
                ui_show_message("Вы поднялись на предыдущий этаж!");
                ui_wait_for_enter();
                return true;                
            }
            ui_show_message("Рядом нет объекта для взаимодействия.");
            ui_wait_for_enter();

            return false;
        }
        case UI_CMD_INVENTORY:
            game->state = GAME_INVENTORY;
            return false;   
        case UI_CMD_STATS:
            ui_draw_stats(&game->player);
            ui_wait_for_enter();
            return false;
        case UI_CMD_MAP:
            game->state = GAME_DUNGEON_MAP;
            return false;
        case UI_CMD_BACK:
            game->state = GAME_MENU;
            return false;
        case UI_CMD_EXIT:
            game->state = GAME_EXIT;
            game->isRunning = false;
            return false;

        case UI_CMD_NONE:
        default:
        
            ui_show_message("Нет такой команды");
            ui_wait_for_enter();
            return false;
    }

}

/* Обработка следующего хода */
void game_next_turn(Game *game){
    if (game == NULL) return;

    game->turn++;
}

/* Проверка состояния игры */
void game_check_state(Game *game){
    if (game == NULL) return;
}

/* Завершение игры и освобождение ресурсов */
void game_end(Game *game){
    if (game == NULL) return;
    game->isRunning = false;
    game->state = GAME_EXIT;
    dungeon_free(&game->dungeon);
    ui_shutdown();
}
