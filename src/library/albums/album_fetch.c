/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** order of the tracks of the albums, read on YouTube Music: the tags of
** the files have no track number. For each album not searched yet, curl
** (an external program, like for the pages of a playlist) asks the page
** of one of its songs, which names the page of the album, then that page:
** year and tracks in their order (album_json.c), kept in album_tracks.tsv
** and applied by album_order.c. One album at a time, in a child process
** followed at each tick (the app never waits), never during a download.
** A network error writes nothing (tried again later); an album without
** a page is tried again after ALBUM_RETRY_S
*/

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include "mp3player.h"

    #define ALBUM_REST_US 2000000
    #define ALBUM_FAIL_US 300000000
    #define ALBUM_IDLE_US 30000000
    #define ALBUM_RETRY_S (30L * 24 * 3600)

/*
** an album never searched, or not found more than ALBUM_RETRY_S ago
*/
static int wanted(library_t *lib, album_t const *album)
{
    album_info_t *info = album_info_find(lib, album->core, album->artist);

    if (!info)
        return 1;
    return info->nb == 0 && time(NULL) - info->tried > ALBUM_RETRY_S;
}

/*
** the video of a song of the album, one made by YouTube Music first
** (it is on the page of the album); returns 0 if none came from a video
*/
static int seed_video(library_t *lib, album_t const *album, char *id)
{
    song_t *song = NULL;

    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < album->list.nb; i++) {
            song = song_by_id(lib, album->list.songs[i]);
            if (song && (pass == 1 || song->autogen)
                && song_video_id(lib, song, id))
                return 1;
        }
    return 0;
}

static void child_exec(char const *body, char const *url)
{
    char *const args[] = {"curl", "-s", "-f", "--max-time", "20", "-o",
        ALBUM_PAGE_FILE, "-H", "Content-Type: application/json", "-H",
        "Origin: " DL_YTM_SITE, "--data", (char *)body, (char *)url, NULL};
    int null = open("/dev/null", O_WRONLY);

    signals_unblock();
    setpgid(0, 0);
    if (null >= 0) {
        dup2(null, STDOUT_FILENO);
        dup2(null, STDERR_FILENO);
        close(null);
    }
    execvp(args[0], args);
    _exit(127);
}

/*
** step ALBUM_STEP_NEXT asks the page of the video key, ALBUM_STEP_BROWSE
** the page of the album key; returns 84 if no process could be made
*/
static int start(album_job_t *job, int step, char const *key)
{
    char body[512];

    if (step == ALBUM_STEP_NEXT)
        snprintf(body, sizeof(body), DL_YTM_CONTEXT "\"videoId\":\"%s\"}",
            key);
    else
        snprintf(body, sizeof(body), DL_YTM_CONTEXT "\"browseId\":\"%s\"}",
            key);
    remove(ALBUM_PAGE_FILE);
    job->pid = fork();
    if (job->pid < 0) {
        job->pid = 0;
        return 84;
    }
    if (job->pid == 0)
        child_exec(body, step == ALBUM_STEP_NEXT ? DL_YTM_NEXT : DL_YTM_API);
    setpgid(job->pid, job->pid);
    job->step = step;
    return 0;
}

static void job_end(album_job_t *job, long rest_us)
{
    remove(ALBUM_PAGE_FILE);
    free(job->core);
    job->core = NULL;
    job->pid = 0;
    job->rest_us = rest_us;
}

/*
** the result is kept and the albums made again with it (the albums
** screen too, if it is shown)
*/
static void found(app_t *app, int browse_ok)
{
    album_job_t *job = &app->album_job;
    album_info_t *info = album_info_add(app->lib, job->core, job->artist);
    char name[NAME_LEN];

    if (!info)
        return;
    info->tried = time(NULL);
    if (browse_ok && album_page_read(info, name, sizeof(name)) == 0)
        snprintf(info->browse, ALBUM_BROWSE, "%s", job->browse);
    app->lib->albums_changed = 1;
    albums_build(app->lib);
    if (app->scene == ALBUMS && app->albums)
        album_rows(app);
}

static void finish(app_t *app, int status)
{
    album_job_t *job = &app->album_job;

    if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
        job->curl = -1;
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        job_end(job, ALBUM_FAIL_US);
        return;
    }
    if (job->step == ALBUM_STEP_NEXT
        && album_next_read(job->browse, ALBUM_BROWSE)) {
        if (start(job, ALBUM_STEP_BROWSE, job->browse) == 0)
            return;
        job_end(job, ALBUM_FAIL_US);
        return;
    }
    found(app, job->step == ALBUM_STEP_BROWSE);
    job_end(job, ALBUM_REST_US);
}

/*
** the next album to search is started; an album without any video is
** kept as not found at once
*/
static void next_album(app_t *app)
{
    album_job_t *job = &app->album_job;
    char id[VIDEO_ID];
    album_t *album = app->lib->albums;

    while (album && !wanted(app->lib, album))
        album = album->next;
    job->rest_us = ALBUM_IDLE_US;
    if (!album)
        return;
    job->core = strdup(album->core);
    job->artist = album->artist;
    job->browse[0] = '\0';
    if (!job->core)
        return;
    if (!seed_video(app->lib, album, id)) {
        found(app, 0);
        job_end(job, 0);
        return;
    }
    if (start(job, ALBUM_STEP_NEXT, id) != 0)
        job_end(job, ALBUM_FAIL_US);
}

/*
** each tick: the search running is followed, or the next one starts
*/
void album_fetch_poll(app_t *app)
{
    album_job_t *job = &app->album_job;
    int status = 0;

    if (job->pid > 0) {
        if (waitpid(job->pid, &status, WNOHANG) == job->pid)
            finish(app, status);
        return;
    }
    if (job->curl == 0)
        job->curl = program_found("curl") ? 1 : -1;
    if (job->curl < 0 || app->download.queue != NULL || !app->lib)
        return;
    if (job->rest_us > 0) {
        job->rest_us -= app->delta_us;
        return;
    }
    next_album(app);
}

/*
** at the end of the app: the search running is stopped
*/
void album_fetch_cancel(app_t *app)
{
    album_job_t *job = &app->album_job;
    int status = 0;

    if (job->pid > 0) {
        kill(-job->pid, SIGTERM);
        waitpid(job->pid, &status, 0);
    }
    job_end(job, 0);
}
