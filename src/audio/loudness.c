/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** loudness of the files, as YouTube evens the sound of its videos: the
** integrated loudness (LUFS) of each file is measured once by ffmpeg
** (ebur128 filter), in a child process at the lowest priority, one file
** at a time, the song playing first (read at each tick, the app never
** waits); kept by fingerprint in loudness.tsv. A file louder than
** LOUD_TARGET is played lower down to it, a quieter one is left as it is.
** Without ffmpeg nothing is measured, every file plays as it is.
*/

#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <sys/wait.h>
#include "mp3player.h"

    #define LOUD_REST_US 10000000

/*
** volume factor of a song (1 if it is not louder than LOUD_TARGET or not
** measured yet)
*/
float loudness_gain(library_t *lib, song_t const *song)
{
    fprint_t const *fp = song ? fprint_find(lib, song_hash(lib, song))
        : NULL;

    if (!fp || fp->loud != LOUD_MEASURED || fp->lufs <= LOUD_TARGET)
        return 1;
    return powf(10, (LOUD_TARGET - fp->lufs) / 20);
}

/*
** the next file to measure: the song playing, else the first present
** file not measured yet
*/
static fprint_t *next_file(app_t *app)
{
    fprint_t *fp = NULL;

    if (app->player->song) {
        fp = fprint_find(app->lib, song_hash(app->lib, app->player->song));
        if (fp && fp->loud == LOUD_UNKNOWN)
            return fp;
    }
    for (fp = app->lib->fprints; fp; fp = fp->next)
        if (fp->path && fp->loud == LOUD_UNKNOWN)
            return fp;
    return NULL;
}

static void child_exec(int const *fds, char const *path)
{
    char *const args[] = {"nice", "-n", "19", "ffmpeg", "-nostdin",
        "-nostats", "-hide_banner", "-i", (char *)path, "-map", "0:a:0",
        "-af", "ebur128=framelog=quiet", "-f", "null", "-", NULL};

    signals_unblock();
    setpgid(0, 0);
    dup2(fds[1], STDOUT_FILENO);
    dup2(fds[1], STDERR_FILENO);
    close(fds[0]);
    close(fds[1]);
    execvp(args[0], args);
    _exit(127);
}

static void start(app_t *app, fprint_t *fp)
{
    loud_job_t *job = &app->player->loud;
    int fds[2];

    if (pipe(fds) != 0)
        return;
    job->pid = fork();
    if (job->pid < 0) {
        job->pid = 0;
        close(fds[0]);
        close(fds[1]);
        return;
    }
    if (job->pid == 0)
        child_exec(fds, fp->path);
    close(fds[1]);
    job->fd = fds[0];
    fcntl(job->fd, F_SETFL, O_NONBLOCK);
    job->len = 0;
    job->hash = strdup(fp->hash);
}

/*
** what ffmpeg wrote is kept, its last LOUD_OUT bytes (the summary, with
** the line "I: -9.7 LUFS", is at the end)
*/
static void read_output(loud_job_t *job)
{
    char buf[512];
    ssize_t size = read(job->fd, buf, sizeof(buf));
    int keep = 0;

    while (size > 0) {
        if (job->len + size >= LOUD_OUT) {
            keep = LOUD_OUT / 2;
            memmove(job->out, job->out + job->len - keep, keep);
            job->len = keep;
        }
        memcpy(job->out + job->len, buf, size);
        job->len += size;
        size = read(job->fd, buf, sizeof(buf));
    }
    job->out[job->len] = '\0';
}

/*
** the last "I:" of the summary; returns 1 if found
*/
static int parse_lufs(char const *out, float *lufs)
{
    char const *found = NULL;

    for (char const *at = strstr(out, "I:"); at; at = strstr(at + 1, "I:"))
        found = at;
    return found && sscanf(found, "I: %f LUFS", lufs) == 1;
}

/*
** the result goes to its fingerprint; the volume is applied again if it
** is the song being heard
*/
static void finish(app_t *app, int status)
{
    loud_job_t *job = &app->player->loud;
    fprint_t *fp = fprint_find(app->lib, job->hash);
    float lufs = 0;

    read_output(job);
    close(job->fd);
    job->pid = 0;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
        job->ffmpeg = -1;
    if (fp && job->ffmpeg > 0) {
        fp->loud = parse_lufs(job->out, &lufs) && isfinite(lufs)
            ? LOUD_MEASURED : LOUD_UNREADABLE;
        fp->lufs = fp->loud == LOUD_MEASURED ? lufs : 0;
        app->lib->loudness_changed = 1;
        player_volume_apply(app);
    }
    free(job->hash);
    job->hash = NULL;
}

/*
** each tick: the measure running is followed, or the next one starts
** (not during a download, which runs ffmpeg itself); when every file is
** measured, new ones are looked for every LOUD_REST_US
*/
void loudness_poll(app_t *app)
{
    loud_job_t *job = &app->player->loud;
    fprint_t *fp = NULL;
    int status = 0;

    if (job->pid > 0) {
        read_output(job);
        if (waitpid(job->pid, &status, WNOHANG) == job->pid)
            finish(app, status);
        return;
    }
    if (job->ffmpeg == 0)
        job->ffmpeg = program_found("ffmpeg") ? 1 : -1;
    if (job->ffmpeg < 0 || app->download.state == DL_RUNNING)
        return;
    if (job->rest_us > 0) {
        job->rest_us -= app->delta_us;
        return;
    }
    fp = next_file(app);
    if (fp)
        start(app, fp);
    else
        job->rest_us = LOUD_REST_US;
}

/*
** at the end of the app: the measure running is stopped
*/
void loudness_cancel(app_t *app)
{
    loud_job_t *job = &app->player->loud;
    int status = 0;

    if (job->pid <= 0)
        return;
    kill(-job->pid, SIGTERM);
    waitpid(job->pid, &status, 0);
    close(job->fd);
    job->pid = 0;
    free(job->hash);
    job->hash = NULL;
}
