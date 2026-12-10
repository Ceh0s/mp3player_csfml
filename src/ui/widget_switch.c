/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a switch (immediate mode, like the other widgets): a rounded track,
** green when it is on, its disc on the left (off) or on the right (on),
** its label on its right
*/

#include "mp3player.h"

static const sfColor off_color = {110, 110, 110, 255};
static const sfColor on_color = {70, 170, 90, 255};

/*
** rect = {x, y, w, h} of the switch and its label (the track is 2 h
** wide); returns 1 when it is clicked
*/
int widget_switch(app_t *app, float const *rect, int on, char const *label)
{
    sfColor const *color = on ? &on_color : &off_color;
    float radius = rect[3] / 2;
    float middle = rect[1] + radius;

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        app->wg->mode = WG_IDLE;
        return 1;
    }
    if (app->wg->mode != WG_DRAW)
        return 0;
    focus_note(app, rect);
    widget_dot(app, rect[0] + radius, middle, radius, color);
    widget_dot(app, rect[0] + 3 * radius, middle, radius, color);
    widget_rect(app, (float [4]){rect[0] + radius, rect[1], 2 * radius,
        rect[3]}, color);
    widget_dot(app, rect[0] + (on ? 3 : 1) * radius, middle, radius - 4,
        &sfWhite);
    widget_text(app, label, (float [3]){rect[0] + 4 * radius + 16,
        middle - radius * 0.8, radius * 1.3}, &sfWhite);
    return 0;
}
