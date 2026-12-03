#include "ui.h"

#include <stdio.h>
#include <stdbool.h>

int main(void)
{
    bool running = true;

    ui_init();

    while (running)
    {
        ui_draw_main_menu();

        UIMenuChoice choice = ui_get_menu_choice();

        switch (choice){
            case UI_MENU_NEW_GAME:
                ui_clear();
                printf("New Game\n");
                printf("No work\n");
                printf("\nEnter to skip\n");
                getchar();
                break;

            case UI_MENU_CONTINUE:
                ui_clear();
                printf("No save\n");
                printf("No work\n");
                printf("\nEnter to skip\n");
                getchar();
                break;                

            case UI_MENU_EXIT:
                running = false;
                break;

            case UI_MENU_INVALID:
                ui_clear();
                printf("No this choice\n");
                printf("\nEnter to skip");
                getchar();
                break;                    
        }
    }
    
    ui_shutdown();

    return 0;
}