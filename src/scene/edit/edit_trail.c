/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a song clicked on the page of an artist is opened in the same edit
** screen (a scene cannot open itself): the page left is kept in
** edit->trail, with the working copy of the song edited then; leaving
** the song (Retour, Échap, Enregistrer...) comes back to that artist
** page, at the same place in its songs, once the event is handled
*/

#include "mp3player.h"

/*
** a full way back forgets its oldest step
*/
static edit_trail_t *push_step(edit_t *edit)
{
    if (edit->trail_len == EDIT_TRAIL) {
        memmove(edit->trail, edit->trail + 1,
            sizeof(edit_trail_t) * (EDIT_TRAIL - 1));
        edit->trail_len--;
    }
    edit->trail_len++;
    return &edit->trail[edit->trail_len - 1];
}

void edit_open_song(app_t *app, song_t *song)
{
    edit_t *edit = app->edit;
    edit_trail_t *step = NULL;

    if (!edit->artist)
        return;
    step = push_step(edit);
    step->song_id = edit->song ? edit->song->id : 0;
    snprintf(step->title, NAME_LEN, "%s", edit->title);
    memcpy(step->artists, edit->artists, sizeof(step->artists));
    step->nb_artists = edit->nb_artists;
    step->artist_id = edit->artist->id;
    step->scroll = edit->titles.to;
    edit_load(app, song);
}

/*
** the artist page of the last step, with the song edited then and its
** working copy; returns 0 if one of them is gone
*/
static int pop_step(app_t *app)
{
    edit_t *edit = app->edit;
    edit_trail_t step = edit->trail[edit->trail_len - 1];
    song_t *song = step.song_id ? song_by_id(app->lib, step.song_id) : NULL;
    artist_t *artist = artist_by_id(app->lib, step.artist_id);

    edit->trail_len--;
    if (!artist || (step.song_id && !song))
        return 0;
    edit_load(app, song);
    snprintf(edit->title, NAME_LEN, "%s", step.title);
    memcpy(edit->artists, step.artists, sizeof(edit->artists));
    edit->nb_artists = step.nb_artists;
    edit->artist = artist;
    edit->mode = EDIT_ARTIST;
    scroll_jump(&edit->titles, step.scroll);
    return 1;
}

/*
** only asked, like scene_back: the code after the call still uses the
** page shown (edit->song), so it changes after the event (edit_leave_now)
*/
void edit_leave(app_t *app)
{
    app->edit->leaving = 1;
}

/*
** back to the artist page left for this song, else to the screen before
*/
void edit_leave_now(app_t *app)
{
    if (!app->edit->leaving)
        return;
    app->edit->leaving = 0;
    if (app->edit->trail_len == 0 || !pop_step(app))
        scene_back(app);
}
