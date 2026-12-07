/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the files removed by the app go to data/trash/ instead of being
** erased: each one is named "<date of removal> <name>" and erased for
** good after TRASH_DAYS days, at launch
*/

#include <dirent.h>
#include <sys/stat.h>
#include "mp3player.h"

/*
** moves the file to the trash; 84 if it could not be moved (the file
** stays where it was)
*/
int trash_file(char const *path)
{
    char const *name = strrchr(path, '/');
    char dest[PATH_LEN + 64];

    name = name ? name + 1 : path;
    mkdir(DATA_DIR, 0755);
    mkdir(TRASH_DIR, 0755);
    snprintf(dest, sizeof(dest), "%s/%ld %s", TRASH_DIR, (long)time(NULL),
        name);
    if (rename(path, dest) != 0) {
        fprintf(stderr, "Cannot move %s to the trash\n", path);
        return 84;
    }
    return 0;
}

/*
** the files older than TRASH_DAYS days are erased
*/
void trash_purge(void)
{
    DIR *dir = opendir(TRASH_DIR);
    struct dirent *entry = NULL;
    long limit = (long)time(NULL) - TRASH_DAYS * 24L * 3600L;
    char path[PATH_LEN + 64];
    long date = 0;

    if (!dir)
        return;
    entry = readdir(dir);
    while (entry) {
        date = atol(entry->d_name);
        if (date > 0 && date < limit) {
            snprintf(path, sizeof(path), "%s/%s", TRASH_DIR, entry->d_name);
            unlink(path);
        }
        entry = readdir(dir);
    }
    closedir(dir);
}
