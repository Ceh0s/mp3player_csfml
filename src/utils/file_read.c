/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a whole file read in memory, ended by '\0' (NULL if it could not be
** read or is empty); used for the answers of YouTube Music
*/

#include "mp3player.h"

char *file_read(char const *path)
{
    FILE *file = fopen(path, "r");
    char *buf = NULL;
    long size = 0;

    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    buf = size > 0 ? malloc(size + 1) : NULL;
    if (buf && fread(buf, 1, size, file) != (size_t)size) {
        free(buf);
        buf = NULL;
    }
    if (buf)
        buf[size] = '\0';
    fclose(file);
    return buf;
}
