#ifndef UI_H
#define UI_H

#include <common.h>

// Команды игрока

typedef enum{
    UI_CMD_NONE,
    UI_CMD_MOVE_UP,
    UI_CMD_MOVE_DOWN,
    UI_CMD_MOVE_LEFT,
    UI_CMD_MOVE_RIGHT,
    UI_CMD_INTERACT,
    UI_CMD_INVENTORY,
    UI_CMD_STATS,
    UI_CMD_MAP,
    UI_CMD_BACK,
    UI_CMD_EXIT    
} UICommand;

//Выбор в главном меню

typedef enum{
    UI_MENU_NEW_GAME,
    UI_MENU_CONTINUE,
    UI_MENU_EXIT,
    UI_MENU_INVALID
} UIMenuChoice;

//Функции интерфейса

void ui_init(void); //Подготовка интерфейса
void ui_clear(void); //	Очистка экрана

void ui_draw_main_menu(void); //	Показ главного меню

UIMenuChoice ui_get_menu_choice(void); //	Получение выбора меню

UICommand ui_get_input(void); //Получение команды игрока

void ui_shutdown(void); //	Завершение работы интерфейса
#endif