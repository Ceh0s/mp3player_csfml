/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** main of the mp3 player
*/

#include <stdlib.h>
#include "mp3player.h"

/*
** ALSOFT_CONF is read when OpenAL opens the device, at the first sound:
** on headphones OpenAL turns HRTF on by itself, which thins the bass;
** assets/alsoft.conf keeps the stereo as it is (a value already set by
** the user wins)
*/
int main(void)
{
    app_t *app = NULL;

    setenv("ALSOFT_CONF", "assets/alsoft.conf", 0);
    if (instance_lock() != 0)
        return 84;
    app = app_create();
    if (!app)
        return 84;
    while (sfRenderWindow_isOpen(app->window))
        if (loop_run(app) == 84)
            return app_destroy(app, 84);
    return app_destroy(app, 0);
}
