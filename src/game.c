#include "ui.h"
#include "game.h"
#include <stdio.h>
#include <string.h>


/* Инициализация игры.
   Возвращает false при ошибке.
*/
bool game_init(Game *game){
    
    if (game == NULL) return false;

    game->state = GAME_MENU;
    game->turn = 0;
    game->isRunning = true;


    game->playerPosition.x = 2;
    game->playerPosition.y = 2;
    game->testFloor = 1;
    return true;
}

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
                            game->turn = 0;
                            game->state = GAME_PLAYING;
                            game->playerPosition.x = 2;
                            game->playerPosition.y = 2;
                            break;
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
                ui_draw_inventory_placeholder();
                ui_wait_for_enter();
                
                game->state = GAME_PLAYING;
                break;
            case GAME_DUNGEON_MAP:
                    ui_draw_dungeon_map_placeholder();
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

    ui_draw_game_placeholder(
        game->turn, 
        game->playerPosition,
        game->testFloor);

       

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

    switch(command){
        case UI_CMD_MOVE_UP:
        case UI_CMD_MOVE_DOWN:
        case UI_CMD_MOVE_LEFT:
        case UI_CMD_MOVE_RIGHT:
        {
            Position nextPosition = game->playerPosition;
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
        
            if (nextPosition.x <= 0 || 
            nextPosition.x >= UI_TEST_MAP_WIDTH - 1||
            nextPosition.y <= 0 ||
            nextPosition.y >= UI_TEST_MAP_HEIGHT -1){
                ui_show_message("Вы упрелись в стену!");
                ui_wait_for_enter();
                return false;
            }
            game->playerPosition = nextPosition;
            return true;
        }
        case UI_CMD_INTERACT:
            if (game->playerPosition.x == UI_TEST_MAP_WIDTH - 2 &&
                game->playerPosition.y == UI_TEST_MAP_HEIGHT - 2)
            {

                game->testFloor++;

                game->playerPosition.x = 2;
                game->playerPosition.y = 2;

                ui_show_message("Вы спустились на следующий этаж!");
                ui_wait_for_enter();

                return true;
            }

            ui_show_message("Рядом нет объекта для взаимодействия.");
            ui_wait_for_enter();

            return false;
        case UI_CMD_INVENTORY:
            game->state = GAME_INVENTORY;
            return false;   
        case UI_CMD_STATS:
            ui_draw_stats_placeholder();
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
    ui_shutdown();
}
