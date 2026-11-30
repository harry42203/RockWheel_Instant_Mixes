/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * Copyright (C) 2002 by wavey@wavey.org
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/

#ifndef __PLAYLIST_H__
#define __PLAYLIST_H__

#include <stdbool.h>
#include "config.h"
#include "file.h"
#include "kernel.h"
#include "metadata.h"
#include "rbpaths.h"
#include "chunk_alloc.h"

#define PLAYLIST_ATTR_QUEUED    0x01
#define PLAYLIST_ATTR_INSERTED  0x02
#define PLAYLIST_ATTR_SKIPPED   0x04
#define PLAYLIST_ATTR_RETRIEVE_ID3_ATTEMPTED   0x08
#define PLAYLIST_ATTR_RETRIEVE_ID3_SUCCEEDED   0x10

#define PLAYLIST_DISPLAY_COUNT  10

#define PLAYLIST_UNTITLED_PREFIX "Playlist "

#define PLAYLIST_FLAG_MODIFIED (1u << 0) /* playlist was manually modified */
#define PLAYLIST_FLAG_DIRPLAY  (1u << 1) /* enable directory skipping */

enum playlist_command {
    PLAYLIST_COMMAND_PLAYLIST,
    PLAYLIST_COMMAND_ADD,
    PLAYLIST_COMMAND_QUEUE,
    PLAYLIST_COMMAND_DELETE,
    PLAYLIST_COMMAND_SHUFFLE,
    PLAYLIST_COMMAND_UNSHUFFLE,
    PLAYLIST_COMMAND_RESET,
    PLAYLIST_COMMAND_FLAGS,
    PLAYLIST_COMMAND_COMMENT,
    PLAYLIST_COMMAND_ERROR = PLAYLIST_COMMAND_COMMENT + 1 /* Internal */
};

enum {
    PLAYLIST_PREPEND = -1,
    PLAYLIST_INSERT = -2,
    PLAYLIST_INSERT_LAST = -3,
    PLAYLIST_INSERT_FIRST = -4,
    PLAYLIST_INSERT_SHUFFLED = -5,
    PLAYLIST_REPLACE = -6,
    PLAYLIST_INSERT_LAST_SHUFFLED = -7,
    PLAYLIST_INSERT_LAST_ROTATED = -8,
    /* after the queue: the songs queued right after the one playing, or
       right after it without any (Play Last) */
    PLAYLIST_INSERT_QUEUE_END = -9
};

struct playlist_info
{
    bool utf8;           /* playlist is in .m3u8 format             */
    bool control_created; /* has control file been created?         */
    unsigned int flags;  /* flags for misc. state */
    int  fd;             /* descriptor of the open playlist file    */
    int  control_fd;     /* descriptor of the open control file     */
    int  max_playlist_size; /* Max number of files in playlist. Mirror of
                              global_settings.max_files_in_playlist */
    unsigned long *indices; /* array of indices            */

    int  index;          /* index of current playing track          */
    int  first_index;    /* index of first song in playlist         */
    int  amount;         /* number of tracks in the index           */
    int  last_insert_pos; /* last position we inserted a track      */
    bool started;       /* has playlist been started?               */
    int last_shuffled_start; /* number of tracks when insert last
                                    shuffled command start */
    int  seed;           /* shuffle seed                            */
    int  shuffled;       /* how it is ordered now: SHUFFLE_OFF, _SONGS,
                            _ALBUMS, whatever the setting is         */
    unsigned long created_tick;
    struct mutex mutex; /* mutex for control file access    */
#ifdef HAVE_DIRCACHE
    int dcfrefs_handle;
#endif
    int  dirlen;         /* Length of the path to the playlist file */
    char filename[MAX_PATH];  /* path name of m3u playlist on disk  */
    /* full path of control file (with extra room for extensions) */
    char control_filename[sizeof(PLAYLIST_CONTROL_FILE) + 8];
};

struct playlist_track_info
{
    char filename[MAX_PATH]; /* path name of mp3 file               */
    int  attr;               /* playlist attributes for track       */
    int  index;              /* index of track in playlist          */
    int  display_index;      /* index of track for display          */
};

struct playlist_insert_context {
    struct playlist_info* playlist;
    int position;
    bool queue;
    bool progress;
    bool initialized;
    int count;
    int32_t count_langid;
};

/* Exported functions only for current playlist. */
void playlist_init(void) INIT_ATTR;
void playlist_shutdown(void);
int playlist_create(const char *dir, const char *file);
/* a line of a playlist file as the path of its song, as a playlist loads it:
   relative to dir, the playlist's folder, Windows' separators and drive taken
   in; its length, or < 0 */
ssize_t playlist_resolve_path(char *dest, size_t size, const char *line,
                              const char *dir);
/* A line of a playlist file naming a Mac's AppleDouble file, its last part
   "._": Finder writes one beside each song it copies, and a playlist made
   from a folder lists them too. No song: Playlists, the copy it plays,
   On-The-Go, and with the database in memory Play Next and Play Last, pass
   over it as over a comment, never a row, nor counted, nor played, and
   leave it in a file made by hand as it is. An import's own playlist,
   written anew, leaves it out as it does its comments; Rockbox's own loader
   still plays it: from the file browser or a dock, and Play Next and Play
   Last without the database in memory */
static inline bool playlist_line_appledouble(const char *line)
{
    const char *name = line;
    for (const char *c = line; *c; c++)
    {
        if (*c == '/' || *c == '\\')
            name = c + 1;
    }
    return name[0] == '.' && name[1] == '_';
}
int playlist_create_indexed(const char *dir, const char *file,
                            const uint32_t *offsets, int count);
int playlist_create_from_index(const char *dir, const char *file, int fd,
                               int count);
int playlist_place_of(const char *dir, const char *file, int count,
                      unsigned long seek);
int playlist_resume(void);
/* playlist_resume() with nothing shown and no keys read, for the boot and
   Updating Library, with nothing playing: the list in memory before Resume
   Playback is chosen. Given up, and no list left, on any error or once
   reading the control file and the playlist's file has taken 5 s. The
   orders the control file asks for, a sort, a shuffle or one by albums,
   aren't under that limit: each runs to its end, as for Resume Playback.
   True with the list loaded. */
bool playlist_preload(void);
/* The current playlist is what playlist_resume() would read now: as it or
   playlist_preload() read it, with no change made through the playlist's
   functions since, and none since that load began to what it was made of:
   no file outside ROCKBOX_DIR and no playlist or control file in it opened
   to be written, made, removed or renamed (file_change_note()), no setting
   changed, the database the same. Any of them, or a doubt, and it is false
   from then on; nothing is read from the disk to tell. */
bool playlist_resumed(void);
/* what it was read from may be other in a way those don't tell: a library
   update, USB, a plugin */
void playlist_resume_forget(void);
/* a new playlist shuffled by the setting, albums or songs */
int playlist_shuffle(int random_seed, int start_index);
/* Shuffle as shown beside the music: how its list is ordered; the setting
   with nothing playing, and for a show's or a book's own list */
int playlist_shuffle_shown(void);
/* the list playing put in the order of a Shuffle mode, the track playing
   kept: sorted, its songs shuffled or its albums */
void playlist_reorder(int mode);
/* With the music stopped and the playlist just resumed, all its names to be
   read: the track to resume gone, as over USB, the next one still there
   instead, from its start; none of its files left, the playlist let go of,
   nothing to resume. A name not read, nothing changed. */
void playlist_check_resume(void);
/* the track to resume as USB came is gone since, once after it */
bool playlist_resume_gone(void);
unsigned int playlist_get_filename_crc32(struct playlist_info *playlist,
                                         int index);
void playlist_resume_track(int start_index, unsigned int crc,
                           unsigned long elapsed, unsigned long offset);
unsigned int playlist_start_count(void);
unsigned int playlist_generation(void);
void playlist_start(int start_index, unsigned long elapsed,
                    unsigned long offset);
/* the two above with the music paused at the place from the start
   (audio_play_paused()), for it stopped: nothing sounds until it's resumed */
void playlist_resume_track_paused(int start_index, unsigned int crc,
                                  unsigned long elapsed, unsigned long offset);
void playlist_start_paused(int start_index, unsigned long elapsed,
                           unsigned long offset);
bool playlist_check(int steps);
const char *playlist_peek(int steps, char* buf, size_t buf_size);
int playlist_next(int steps);
bool playlist_next_dir(int direction);
int playlist_get_resume_info(int *resume_index);
int playlist_update_resume_info(const struct mp3entry* id3);
/* the file of the track to resume, as the status keeps it, or NULL: none to
   resume, none kept, or one that isn't the resume point's by its crc32 */
const char *playlist_resume_file(void);
int playlist_get_display_index(void);
int playlist_amount(void);
void playlist_set_last_shuffled_start(void);
struct playlist_info *playlist_get_current(void);
bool playlist_dynamic_only(void);
/* Up Next's: the songs queued right after the one playing; its Clear
   Queue removes them all, the number gone or -1 */
int playlist_queue_count(void);
int playlist_queue_clear(void);
/* Play Next and Play Last (onplay.c, Cover Flow): whether songs can be queued
   now; before queueing, the list to queue into in memory, false for none;
   after, the resume point kept with the music stopped */
bool playlist_queue_possible(void);
bool playlist_queue_prepare(void);
void playlist_queue_done(void);
/* playback.c's, after playlist_next(): what the queue did that the tracks
   buffered don't know of. PLAYLIST_QUEUE_LEFT: queued songs left the list,
   played past or moved, so any track buffered before the one playing may
   not be the list's song, however far back: it stays until playback drops
   the tracks before the one playing (playlist_queue_buffer_cleared(), at
   each track_list_clear()) or music starts. PLAYLIST_QUEUE_MOVED: the queue
   moved as the index went back, the tracks buffered after the one playing
   no longer in the list's order; cleared as it's asked */
#define PLAYLIST_QUEUE_LEFT  0x1
#define PLAYLIST_QUEUE_MOVED 0x2
int playlist_queue_changes(void);
void playlist_queue_buffer_cleared(void);
/* playback.c's: the path of the song the list goes on from to the one steps
   away, past the songs queued before it and those passed over or skipped;
   NULL if no queued song is crossed on the way */
const char *playlist_peek_past_queue(int steps, char *buf, size_t buf_size);

/* Exported functions for all playlists.  Pass NULL for playlist_info
   structure to work with current playlist. */
size_t playlist_get_index_bufsz(size_t max_sz);
struct playlist_info* playlist_load(const char* dir, const char* file,
                                    void* index_buffer, int index_buffer_size,
                                    void* temp_buffer, int temp_buffer_size);
int playlist_set_current(struct playlist_info* playlist);
void playlist_close(struct playlist_info* playlist);
void playlist_sync(struct playlist_info* playlist);
int playlist_insert_track(struct playlist_info* playlist, const char *filename,
                          int position, bool queue, bool sync);
int playlist_insert_context_create(struct playlist_info* playlist,
                                   struct playlist_insert_context *context,
                                   int position, bool queue, bool progress);
int playlist_insert_context_add(struct playlist_insert_context *context,
                                const char *filename);
void playlist_insert_context_release(struct playlist_insert_context *context);
int playlist_insert_directory(struct playlist_info* playlist,
                              const char *dirname, int position, bool queue,
                              bool recurse, struct playlist_insert_context *context);
int playlist_insert_playlist(struct playlist_info* playlist, const char *filename,
                             int position, bool queue);
bool playlist_entries_iterate(const char *filename,
                              struct playlist_insert_context *pl_context,
                              bool (*action_cb)(const char *file_name));
void playlist_skip_entry(struct playlist_info *playlist, int steps);
/* The entry of the current playlist steps from the one playing may be passed
   over, as an episode already played: false for one inserted or queued by
   hand, which plays as it was asked for. With mark, it is: stepped over
   from then on as a skipped one, shown as any row, and played when chosen. */
bool playlist_pass_entry(int steps, bool mark);
int playlist_delete(struct playlist_info* playlist, int index);
int playlist_move(struct playlist_info* playlist, int index, int new_index);
int playlist_randomise(struct playlist_info* playlist, unsigned int seed,
                       bool start_current);
int playlist_randomise_albums(struct playlist_info* playlist, unsigned int seed,
                              bool start_current);
int playlist_sort(struct playlist_info* playlist, bool start_current);
bool playlist_modified(const struct playlist_info* playlist);
void playlist_set_modified(struct playlist_info* playlist, bool modified);
bool playlist_allow_dirplay(const struct playlist_info* playlist);
int playlist_get_first_index(const struct playlist_info* playlist);
int playlist_get_seed(const struct playlist_info* playlist);
int playlist_amount_ex(const struct playlist_info* playlist);
char *playlist_name(const struct playlist_info* playlist, char *buf,
                    int buf_size);
char *playlist_get_name(const struct playlist_info* playlist, char *buf,
                        int buf_size);
int playlist_get_track_info(struct playlist_info* playlist, int index,
                            struct playlist_track_info* info);
int playlist_save(struct playlist_info* playlist, char *filename);
int playlist_directory_tracksearch(const char* dirname, bool recurse,
                                   int (*callback)(char*, void*),
                                   void* context);
int playlist_remove_all_tracks(struct playlist_info *playlist);

#endif /* __PLAYLIST_H__ */
