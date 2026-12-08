/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** name of a key on the screen (the shortcuts of the settings): letters,
** digits, F1 to F12 and the usual keys, else "Touche n"
*/

#include "mp3player.h"

typedef struct key_label_s {
    sfKeyCode code;
    char const *name;
} key_label_t;

static const key_label_t labels[] = {
    {sfKeyTab, "Tab"},
    {sfKeyLShift, "Maj gauche"},
    {sfKeyRShift, "Maj droite"},
    {sfKeyLControl, "Ctrl gauche"},
    {sfKeyRControl, "Ctrl droit"},
    {sfKeyLAlt, "Alt"},
    {sfKeyRAlt, "Alt Gr"},
    {sfKeyBackspace, "Retour arrière"},
    {sfKeyInsert, "Inser"},
    {sfKeyDelete, "Suppr"},
    {sfKeyHome, "Début"},
    {sfKeyEnd, "Fin"},
    {sfKeyPageUp, "Page précédente"},
    {sfKeyPageDown, "Page suivante"},
    {sfKeyPause, "Pause"},
    {sfKeyMenu, "Menu"},
    {sfKeySpace, "Espace"},
    {sfKeyEqual, "="},
    {sfKeyHyphen, "-"},
    {sfKeySemicolon, ";"},
    {sfKeyComma, ","},
    {sfKeyPeriod, "."},
    {sfKeySlash, "/"},
    {sfKeyAdd, "Pavé +"},
    {sfKeySubtract, "Pavé -"},
    {sfKeyMultiply, "Pavé *"},
    {sfKeyDivide, "Pavé /"}
};

/*
** buf : at least 32 bytes; returns buf
*/
char const *key_name(int code, char *buf)
{
    if (code >= sfKeyA && code <= sfKeyZ)
        snprintf(buf, 32, "%c", 'A' + code - sfKeyA);
    else if (code >= sfKeyNum0 && code <= sfKeyNum9)
        snprintf(buf, 32, "%d", code - sfKeyNum0);
    else if (code >= sfKeyNumpad0 && code <= sfKeyNumpad9)
        snprintf(buf, 32, "Pavé %d", code - sfKeyNumpad0);
    else if (code >= sfKeyF1 && code <= sfKeyF12)
        snprintf(buf, 32, "F%d", code - sfKeyF1 + 1);
    else
        snprintf(buf, 32, "Touche %d", code);
    for (size_t i = 0; i < sizeof(labels) / sizeof(labels[0]); i++)
        if ((int)labels[i].code == code)
            snprintf(buf, 32, "%s", labels[i].name);
    return buf;
}
