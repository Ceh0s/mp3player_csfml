/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** only one app at a time on the same data/: two of them would write over
** each other's saves. The lock (data/.lock) is let go when the process
** ends, even after a crash.
*/

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include "mp3player.h"

/*
** 0 if this app is the only one; the file stays open until the end
*/
int instance_lock(void)
{
    int fd = 0;

    mkdir(DATA_DIR, 0755);
    fd = open(LOCK_PATH, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0)
        return 0;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        close(fd);
        fprintf(stderr, "MP3player is already running\n");
        return 84;
    }
    return 0;
}
