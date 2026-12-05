/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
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
#include "config.h"
#include <stdio.h>
#include <string.h>
#include "system.h"
#include "string-extra.h"
#include "kernel.h"
#include "general.h"
#include "button.h"
#include "file.h"
#include "rbpaths.h"
#include "audio.h"
#include "playlist.h"
#include "settings.h"
#include "ata_idle_notify.h"
#include "file_write.h"
#include "health_log.h"
#include "splash.h"
#include "lang.h"
#ifdef HAVE_MULTIVOLUME
#include "pathfuncs.h"
#endif
#include "instant_mix_file.h"
#include "instant_mix.h"

/* What a mix was at its last change, for one to go on after a power-off or
   USB: Resume Playback brings its list back, and this its picking */
#define STATE_FILE      ROCKBOX_DIR "/instant_mix.state"
#define STATE_MAGIC     0x53495752u     /* "RWIS" */
#define STATE_VERSION   2   /* 2: the mix keeps to a genre */

/* songs added at a time; more once fewer than LOW are left after the one
   playing */
#define AHEAD   10
#define LOW     4
/* songs whose files are gone, passed over for each one added */
#define TRIES   8
/* a request to the UI thread not answered in this long, as one lost: asked
   again */
#define ASK_AGAIN   (30 * HZ)

/* The mix playing, if one is: the UI thread's, but for active, which the
   audio thread reads */
static struct
{
    volatile bool active;
    bool ended;             /* nothing more near: its list plays to its end */
    unsigned int gen;       /* playlist_generation() of its list */
    uint32_t crc, created, size; /* the file it's of, known by these */
    int last_pos;           /* where in its list the last added is, from 1 */
} mix;
static struct mixpick pick;
/* a mix being begun, its first songs picked before the music is changed */
static struct mixpick trial;
static char paths[AHEAD][MAX_PATH];
/* the volume the mix's songs are named on, as the song it began with is:
   "/<HDD0>" for the library's "/<HDD0>/iPod_Control/...", "" for none. The
   file's paths are without one (tools/instant_mix.py) */
static char volume[16];

/* The file whose sum was checked, and how that went: once for each file,
   kept with the state, as reading all of it takes a second */
static struct
{
    uint32_t crc, created, size;
    bool ok;
} checked;

static bool state_read;
static volatile bool asked;
static volatile long asked_at;

/* -- the state ---------------------------------------------------------- */

struct state
{
    uint32_t magic, version, size;
    uint32_t active, ended, crc, created, size_of_file;
    int32_t last_pos;
    uint32_t checked_crc, checked_created, checked_size, checked_ok;
    struct mixpick pick;
};
/* the state as it was last changed, for the disk's next idle */
static struct state saved;

static void write_state(void)
{
    struct fw w;
    if (fw_open(&w, STATE_FILE, FW_CACHE, NULL, 0))
        fw_put(&w, &saved, sizeof(saved));
    fw_close(&w, true);
}

/* written at the disk's next idle, not spinning it up for itself */
static void save_state(void)
{
    saved.magic = STATE_MAGIC;
    saved.version = STATE_VERSION;
    saved.size = sizeof(saved);
    saved.active = mix.active;
    saved.ended = mix.ended;
    saved.crc = mix.crc;
    saved.created = mix.created;
    saved.size_of_file = mix.size;
    saved.last_pos = mix.last_pos;
    saved.checked_crc = checked.crc;
    saved.checked_created = checked.created;
    saved.checked_size = checked.size;
    saved.checked_ok = checked.ok;
    memcpy(&saved.pick, &pick, sizeof(pick));
    register_storage_idle_func(write_state);
}

/* A mix of before, to be found again in the list playing (adopt()); none if
   there's no state, or it's of another firmware's making */
static void read_state(void)
{
    struct state s;
    int fd = open(STATE_FILE, O_RDONLY);
    if (fd < 0)
        return;
    bool ok = read(fd, &s, sizeof(s)) == (ssize_t)sizeof(s)
              && s.magic == STATE_MAGIC && s.version == STATE_VERSION
              && s.size == sizeof(s);
    close(fd);
    if (!ok)
        return;
    checked.crc = s.checked_crc;
    checked.created = s.checked_created;
    checked.size = s.checked_size;
    checked.ok = s.checked_ok;
    if (!s.active)
        return;
    memcpy(&pick, &s.pick, sizeof(pick));
    mix.ended = s.ended;
    mix.crc = s.crc;
    mix.created = s.created;
    mix.size = s.size_of_file;
    mix.last_pos = s.last_pos;
    mix.gen = playlist_generation() - 1; /* to be found */
    mix.active = true;
}

/* -- the file ------------------------------------------------------------ */

static bool same_file(const struct mixfile *f, uint32_t crc, uint32_t created,
                      uint32_t size)
{
    return f->crc == crc && f->created == created && f->size == size;
}

/* the state, once, before the sums it keeps are asked for */
static void need_state(void)
{
    if (!state_read)
    {
        state_read = true;
        read_state();
    }
}

/* its sum checked, once for each file: all of it read, a second or so for a
   big library's the first time it's asked for, Wait shown meanwhile */
static bool sum_ok(struct mixfile *f)
{
    need_state();
    if (!same_file(f, checked.crc, checked.created, checked.size))
    {
        splash(0, ID2P(LANG_WAIT));
        checked.ok = mixfile_check_sum(f);
        checked.crc = f->crc;
        checked.created = f->created;
        checked.size = f->size;
        if (!checked.ok)
            health_note("instant mix: %s is damaged, no mixes from it",
                        INSTANT_MIX_FILE);
        save_state();
    }
    return checked.ok;
}

/* the file of the mix playing, as it was when the mix began */
static bool open_mix_file(struct mixfile *f)
{
    if (!mixfile_open(f, INSTANT_MIX_FILE))
        return false;
    if (same_file(f, mix.crc, mix.created, mix.size))
        return true;
    mixfile_close(f);
    return false;
}

static unsigned int next_random(void)
{
    static uint32_t x;
    if (!x)
        x = prng_newseed() | 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

/* the volume of a song's path, into volume[] */
static void volume_of(const char *path)
{
    volume[0] = '\0';
#ifdef HAVE_MULTIVOLUME
    const char *rest = path;
    path_strip_volume(path, &rest, false);
    const size_t len = rest - path;
    if (len < sizeof(volume))
    {
        memcpy(volume, path, len);
        volume[len] = '\0';
    }
#else
    (void)path;
#endif
}

/* Up to max songs picked, taken and their paths in paths[], on volume[]:
   each one whose file is there. The number picked. */
static int pick_songs(struct mixpick *p, struct mixfile *f, int max)
{
    char name[MAX_PATH];
    int n = 0;
    while (n < max)
    {
        struct mixfile_track t;
        int track = -1;
        for (int tries = 0; tries < TRIES && track < 0; tries++)
        {
            int c = mixpick_next(p, f, next_random(), &t);
            if (c < 0)
                break;
            if (mixfile_path(f, c, name, sizeof(name))
                && (size_t)snprintf(paths[n], MAX_PATH, "%s%s", volume,
                                    name) < MAX_PATH
                && file_exists(paths[n]))
                track = c;
            else
                mixpick_drop(p, c); /* gone since the file was made */
        }
        if (track < 0)
            break;
        mixpick_take(p, track, &t);
        n++;
    }
    return n;
}

/* -- the mix ------------------------------------------------------------- */

static void end_mix(void)
{
    mix.active = false;
    save_state();
}

/* the song at a place in the list playing, from 1 */
static bool info_at(int pos, struct playlist_track_info *info)
{
    const int amount = playlist_amount();
    if (pos < 1 || pos > amount)
        return false;
    int index = (playlist_get_first_index(NULL) + pos - 1) % amount;
    return playlist_get_track_info(NULL, index, info) >= 0;
}

/* the song at a place in the list playing, from 1, or -1 */
static int track_at(struct mixfile *f, int pos)
{
    struct playlist_track_info info;
    return info_at(pos, &info) ? mixfile_find(f, info.filename) : -1;
}

/* The list playing made anew, as Resume Playback and USB make it from its
   control file: still the mix's if it begins with the mix's first song and
   has its last added where it was. Otherwise it's other music. */
static bool adopt(void)
{
    struct mixfile f;
    if (!open_mix_file(&f))
        return false;
    bool ours = track_at(&f, 1) == pick.seed
                && track_at(&f, mix.last_pos) == pick.recent[0];
    mixfile_close(&f);
    if (ours)
        mix.gen = playlist_generation();
    return ours;
}

static void add_songs(int n)
{
    struct playlist_insert_context c;
    if (playlist_insert_context_create(NULL, &c, PLAYLIST_INSERT_LAST,
                                       false, false) >= 0)
    {
        for (int i = 0; i < n; i++)
            playlist_insert_context_add(&c, paths[i]);
    }
    playlist_insert_context_release(&c);
}

/* more songs, once fewer than LOW are left after the one playing */
static void top_up(void)
{
    if (mix.ended
        || playlist_amount() - playlist_get_display_index() >= LOW)
        return;
    struct mixfile f;
    if (!open_mix_file(&f))
    {
        /* the file is gone or another: what's in the list plays on */
        end_mix();
        return;
    }
    /* named as the mix's first song is */
    struct playlist_track_info info;
    volume_of(info_at(1, &info) ? info.filename : "");
    int n = pick_songs(&pick, &f, AHEAD);
    mixfile_close(&f);
    if (n)
    {
        add_songs(n);
        mix.last_pos = playlist_amount();
    }
    else
        mix.ended = true;
    save_state();
}

/* -- for the menus ------------------------------------------------------- */

bool instant_mix_playing(void)
{
    need_state();
    return mix.active;
}

bool instant_mix_has(const char *path)
{
    struct mixfile f;
    if (!path || !mixfile_open(&f, INSTANT_MIX_FILE))
        return false;
    /* nor for a song of a file found damaged */
    bool has = mixfile_find(&f, path) >= 0 && sum_ok(&f);
    mixfile_close(&f);
    return has;
}

bool instant_mix_start(const char *path)
{
    return instant_mix_start_at(path, 0, 0);
}

bool instant_mix_start_at(const char *song, unsigned long elapsed,
                          unsigned long offset)
{
    /* its own copy: the song playing's path, as Now Playing gives it, is
       gone once the music stops */
    char path[MAX_PATH];
    struct mixfile f;
    if (!song || strmemccpy(path, song, sizeof(path)) == NULL
        || !mixfile_open(&f, INSTANT_MIX_FILE))
        return false;
    int seed = mixfile_find(&f, path);
    int n = 0;
    if (seed >= 0 && sum_ok(&f))
    {
        volume_of(path);
        mixpick_begin(&trial, &f, seed);
        mixpick_set_genre(&trial, &f, global_settings.instant_mix_genre);
        n = pick_songs(&trial, &f, AHEAD);
    }
    const uint32_t crc = f.crc, created = f.created, size = f.size;
    mixfile_close(&f);
    if (!n)
        return false; /* nothing near it on this iPod: as any song */

    /* as tagtree_play_folder(): the music playing stopped first, not taking
       turns with the new list */
    const bool paused = (audio_status() & AUDIO_STATUS_PAUSE) && elapsed;
    if (audio_status() & AUDIO_STATUS_PLAY)
        audio_stop_at_once();
    if (playlist_create(NULL, NULL) < 0)
        return false;
    struct playlist_insert_context c;
    if (playlist_insert_context_create(NULL, &c, PLAYLIST_INSERT_LAST,
                                       false, false) >= 0)
    {
        playlist_insert_context_add(&c, path);
        for (int i = 0; i < n; i++)
            playlist_insert_context_add(&c, paths[i]);
    }
    playlist_insert_context_release(&c);
    if (playlist_amount() < 1)
        return false;
    /* the mix in its order, whatever Shuffle is */
    if (paused)
        playlist_start_paused(0, elapsed, offset);
    else
        playlist_start(0, elapsed, offset);

    memcpy(&pick, &trial, sizeof(pick));
    mix.ended = false;
    mix.gen = playlist_generation();
    mix.crc = crc;
    mix.created = created;
    mix.size = size;
    mix.last_pos = playlist_amount();
    mix.active = true;
    save_state();
    return true;
}

bool instant_mix_chosen(const char *path)
{
    return global_settings.instant_mix && instant_mix_start(path);
}

void instant_mix_setting(bool on)
{
    if (!on && mix.active)
        end_mix();
}

/* -- playback's ---------------------------------------------------------- */

void instant_mix_track_change(void)
{
    /* nothing to do but at the first song after a boot, for a mix of
       before, and while one plays */
    if (state_read && !mix.active)
        return;
    if (asked && TIME_BEFORE(current_tick, asked_at + ASK_AGAIN))
        return;
    asked = true;
    asked_at = current_tick;
    button_queue_post(SYS_INSTANT_MIX, 0);
}

void instant_mix_event(void)
{
    asked = false;
    need_state();
    if (!mix.active)
        return;
    if (playlist_generation() != mix.gen && !adopt())
    {
        end_mix(); /* other music was started */
        return;
    }
    top_up();
}
