/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** data-driven ui elements, placed in design coordinates (1920x1080)
*/

#ifndef UI_H_
    #define UI_H_

    #include <SFML/Graphics.h>

/*
** rect = {x, y, w, h, tx, ty, tw, th}
** x, y, w, h     : position and size on screen, in design pixels
** tx, ty, tw, th : area of the texture (atlas) to display
*/
typedef enum anchor_e {
    ANCHOR_TOP,
    ANCHOR_CENTER,
    ANCHOR_BOTTOM
} anchor_t;

/*
** anchor : on screens taller than 16:9, the extra height is added
** between the top and the bottom of the design: elements anchored at
** the bottom move down by all of it, centered ones by half of it.
*/
/*
** icons of the atlas (assets/atlas.png, cells of ATLAS_CELL pixels on
** ATLAS_COLS columns): each one is drawn once in outline, then a second
** time as a filled disc (ICON_X / ICON_Y in mp3player.h); built by
** tools/atlas/make_atlas.sh, the icons after ICON_BACK come from
** tools/atlas/icons/ in the order of tools/atlas/icons.txt
*/
typedef enum icon_e {
    ICON_PLAY,
    ICON_PAUSE,
    ICON_PREV,
    ICON_NEXT,
    ICON_STOP,
    ICON_REWIND,
    ICON_FORWARD,
    ICON_VOL_DOWN,
    ICON_VOL_UP,
    ICON_MUTE,
    ICON_VOLUME,
    ICON_SHUFFLE,
    ICON_REPEAT,
    ICON_LIKE,
    ICON_DISLIKE,
    ICON_LIST,
    ICON_ASC,
    ICON_DESC,
    ICON_NOTE,
    ICON_STAR,
    ICON_SLIDERS,
    ICON_SHARE,
    ICON_GEAR,
    ICON_POWER,
    ICON_BACK,
    ICON_SWORDS,
    ICON_TROPHY,
    ICON_CHART,
    ICON_COPY,
    ICON_DOWNLOAD,
    ICON_SYNC,
    ICON_SEARCH,
    ICON_TRASH,
    ICON_EDIT,
    ICON_CHECK,
    ICON_CLOCK,
    ICON_PLUS,
    ICON_MINUS,
    ICON_CLOSE,
    ICON_SAVE,
    ICON_UNDO,
    ICON_IMAGE,
    ICON_DICE,
    ICON_SKIP,
    ICON_BAN,
    ICON_BRACKET,
    ICON_ALBUM,
    NB_ICONS
} icon_t;

/*
** how an icon is drawn: in outline, as a filled disc (a state that is
** on), or dimmed (a state that is off)
*/
typedef enum icon_state_e {
    ICON_OUTLINE,
    ICON_FILLED,
    ICON_DIM
} icon_state_t;

typedef struct ui_def_s {
    int id;
    anchor_t anchor;
    float rect[8];
} ui_def_t;

/*
** Widgets are drawn in "immediate mode": a single function describes a
** screen, it is called with mode WG_DRAW to draw it, and with WG_CLICK
** when the mouse is released (widget_button then returns 1 for the
** clicked button, and switches to WG_IDLE so nothing else reacts).
*/
typedef enum wg_mode_e {
    WG_DRAW,
    WG_CLICK,
    WG_IDLE
} wg_mode_t;

    #define TIP_LEN 256

/*
** cursor of the field receiving the keys (one at a time): buf : its
** text, pos : byte where the next character goes, first : first byte
** shown (a long text scrolls), shown : 1 if the field was drawn with
** the focus at the last frame (the arrows move the cursor only then);
** anchor : other end of the selection (none if equal to pos), drag : 1
** while the mouse selects, click_ms / click_pos : last click (a second
** one soon after at the same place selects the word)
*/
/*
** a value of a "< >" picker clicked (widget_pick.c): a list of names
** (PICK_LIST) or a number typed (PICK_NUMBER); at : place of the widget
** that opened it; names / nb / current / first : the list, its value
** chosen and its first row shown, cursor : row framed (arrows, mouse);
** text : the number typed; done : 1
** when chosen waits for the widget
*/
    #define PICK_LIST 1
    #define PICK_NUMBER 2
    #define PICK_NAME 64

typedef struct picker_s {
    int open;
    float at[4];
    char (*names)[PICK_NAME];
    int nb;
    int current;
    int first;
    int cursor;
    char text[16];
    int done;
    int chosen;
} picker_t;

/*
** the keyboard in a window over a screen (widget_focus.c): id : of the
** window (0 = none), rects : places of its nb buttons, at : the one under
** the frame, blink : time of its blinking (us); opened / noting : while
** it is drawn, shown : 1 if it was drawn in this frame
*/
    #define FOCUS_MAX 64
    #define FOCUS_BLINK 1200000
    #define FOCUS_SIM 1
    #define FOCUS_INFO 2

typedef struct focus_s {
    int id;
    float rects[FOCUS_MAX][4];
    int nb;
    float at[4];
    long blink;
    int opened;
    int noting;
    int shown;
} focus_t;

/*
** values of a picker: nb, the one chosen, the name of the index-th one
** (buf : PICK_NAME bytes)
*/
struct app_s;

typedef struct pick_s {
    int nb;
    int current;
    void (*name)(struct app_s *app, int index, char *buf);
} pick_t;

typedef struct caret_s {
    char *buf;
    size_t pos;
    size_t first;
    int shown;
    size_t anchor;
    int drag;
    long click_ms;
    size_t click_pos;
} caret_t;

/*
** picture / circle : shapes drawing the images (square or round)
** tip : text of the hovered element, drawn last by widget_tip_draw
** clip : view of the part of the screen drawn (clip.c), clip_on / clip_area
** : while it is used, and the part ({x, y, w, h}): the mouse out of it is
** over nothing
** caret : cursor of the field being typed in (text_caret.c)
** press : where the left button was last pressed (field_select.c)
** icon : sprite of the atlas drawing the icons (widget_icon.c)
*/
typedef struct widgets_s {
    sfText *text;
    sfSprite *icon;
    sfRectangleShape *box;
    sfRectangleShape *picture;
    sfCircleShape *circle;
    sfView *clip;
    int clip_on;
    float clip_area[4];
    char tip[TIP_LEN];
    wg_mode_t mode;
    caret_t caret;
    sfVector2f press;
} widgets_t;

/*
** a list that scrolls in pixels (src/ui/scroll.c): area = {x, y, w, h}
** of its rows on the screen, content = height of all of them, pos = pixels
** hidden above (shown now), to = the same once slid; held / grab : the
** slider held and where; was_down : left button down at the last tick
*/
typedef struct scroll_s {
    float area[4];
    float content;
    float pos;
    float to;
    int held;
    float grab;
    int was_down;
} scroll_t;

/*
** an image loaded for the screens (only those shown are loaded);
** texture is NULL when there is no image file, so it is not looked for
** again at each tick
*/
typedef struct image_s {
    int artist;
    int id;
    int small;
    sfTexture *texture;
    struct image_s *next;
} image_t;

typedef struct ui_s {
    ui_def_t const *defs;
    sfSprite **sprites;
    float (*rects)[4];
    int *visible;
    int nb;
} ui_t;

#endif
