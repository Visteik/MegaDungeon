#include "ui.h"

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
                return UI_CMD_EXIT;

            default:
                return UI_CMD_NONE;
        }  
}


void ui_shutdown(void){
    printf("\nСпасибо за игру!\n");
}