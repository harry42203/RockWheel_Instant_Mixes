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
#ifndef _INSTANT_MIX_FILE_H_
#define _INSTANT_MIX_FILE_H_

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* The Instant Mix file: for each song a computer's harmonie analysed, the
   songs of the iPod that sound most like it, the most alike first. It's made
   by tools/instant_mix.py, whose comment has its layout (version 1), or by
   Music Sync, which adds each song's styles, tempo and danceability
   (version 2: musicsync/instantmix.py has its layout); this reads it a
   record at a time, never all of it, and checks every place it reads is
   within it, so that a file cut short or damaged is no more than a song
   that isn't in it. */

#define MIXFILE_MAGIC      0x4D495752u  /* "RWIM" */
#define MIXFILE_VERSION    2            /* the newest read: 1 and 2 */
#define MIXFILE_HEADER     48           /* version 1's header */
#define MIXFILE_HEADER_V2  64
#define MIXFILE_NO_STYLE   0xFFFFu
#define MIXFILE_MAX_STYLES 1024
#define MIXFILE_NO_TRACK   0xFFFFu
#define MIXFILE_NO_ARTIST  0xFFFFu
#define MIXFILE_MAX_ALIKE  200          /* the most the tool lists a song */

struct mixfile
{
    int fd;
    uint32_t count;         /* songs */
    uint32_t alike;         /* listed for each */
    uint32_t tracks_off, index_off, rows_off, paths_off, paths_size;
    uint32_t created;       /* when it was made, for knowing it again */
    uint32_t crc;           /* zlib's CRC-32 of all after the header */
    uint32_t size;          /* of the file */
    uint32_t version;
    /* version 2: each song's sound, and the styles' names; 0 in version 1 */
    uint32_t sounds_off, styles_off, styles_size, styles_count;
};

/* a song's sound (version 2): its three likeliest styles and how likely */
struct mixfile_sound
{
    uint16_t style[3];      /* MIXFILE_NO_STYLE: none */
    uint8_t p[3];           /* 255 certain */
    uint8_t dance;          /* danceability, 255 the most */
    uint16_t bpm10;         /* tempo in tenths of a beat a minute */
};

struct mixfile_track
{
    uint32_t path_off;      /* in the paths */
    uint32_t title;         /* the song's key, the same for one song's
                               files */
    uint16_t artist;        /* MIXFILE_NO_ARTIST: none known */
};

struct mixfile_alike
{
    uint16_t track;         /* MIXFILE_NO_TRACK after the last */
    uint16_t score;         /* how alike, 65535 the same */
};

/* Opened and its header checked against its size; false, and nothing to
   close, if it's missing or isn't a file of this version whole */
bool mixfile_open(struct mixfile *f, const char *path);
void mixfile_close(struct mixfile *f);
/* every byte after the header summed against the header's sum */
bool mixfile_check_sum(struct mixfile *f);

/* the song of a path, as playback has it, with or without its volume
   ("/<HDD0>"), or -1 for one not in the file */
int mixfile_find(struct mixfile *f, const char *path);
bool mixfile_track(struct mixfile *f, unsigned int track,
                   struct mixfile_track *out);
/* its path, into buf, without a volume; false if it doesn't fit or isn't
   ended in the file */
bool mixfile_path(struct mixfile *f, unsigned int track, char *buf,
                  size_t size);
/* the songs most like it, into out (f->alike of them); the number read, or
   -1 */
int mixfile_alike(struct mixfile *f, unsigned int track,
                  struct mixfile_alike *out);

/* a song's sound; false in a version 1 file, or for a song without one */
bool mixfile_sound(struct mixfile *f, unsigned int track,
                   struct mixfile_sound *out);
/* a style's name as Discogs has it ("Rock---Shoegaze"), into buf, and its
   style alone ("Shoegaze") if style_only; false if there's no such style */
bool mixfile_style_name(struct mixfile *f, unsigned int style, char *buf,
                        size_t size, bool style_only);
/* a number for a style's genre ("Rock" of "Rock---Shoegaze"), the same for
   the styles of one genre; 0 for none */
uint32_t mixfile_style_genre(struct mixfile *f, unsigned int style);

/* FNV-1a of a path, its A to Z as a to z, as the tool has it */
uint32_t mixfile_path_hash(const char *path);

/* -- picking -------------------------------------------------------------
   A mix goes from song to song, each next one alike to the last few and to
   the song it began with, so that it moves on but keeps the sound it was
   started for. No song twice in a mix while others are left, no song as
   another file of one played lately, and an artist not twice running when
   another's song is about as alike. */

/* the last songs picked, that the next is like */
#define MIXPICK_RECENT  3
/* the songs not to come again as another file */
#define MIXPICK_TITLES  32

/* how a mix keeps to the styles of the song it began with
   (Settings › Music › Instant Mix Genre) */
enum
{
    MIXPICK_GENRE_OFF = 0,      /* by sound alone */
    MIXPICK_GENRE_BALANCED,     /* songs of its styles first */
    MIXPICK_GENRE_STRICT,       /* others only when none of its are near */
};

struct mixpick
{
    uint16_t seed;
    uint8_t genre;                      /* MIXPICK_GENRE_... */
    bool seed_sound;                    /* the seed's sound is known */
    struct mixfile_sound sound;         /* the seed's */
    uint32_t seed_genre[3];             /* its styles' genres */
    uint16_t recent[MIXPICK_RECENT];    /* the last picked first */
    uint16_t artists[MIXPICK_RECENT];   /* theirs */
    uint32_t titles[MIXPICK_TITLES];    /* a ring of the songs' keys */
    unsigned int title_at;
    uint8_t used[(MIXFILE_NO_TRACK + 7) / 8]; /* in this mix */
};

/* A mix begun at seed */
void mixpick_begin(struct mixpick *p, struct mixfile *f, unsigned int seed);
/* After mixpick_begin(): how the mix keeps to its first song's styles. In a
   version 1 file, or for a seed without styles, it's by sound alone. */
void mixpick_set_genre(struct mixpick *p, struct mixfile *f, int genre);
/* Taken as picked: the next is like it */
void mixpick_take(struct mixpick *p, unsigned int track,
                  const struct mixfile_track *t);
/* Never to be picked in this mix, as a song whose file is gone */
void mixpick_drop(struct mixpick *p, unsigned int track);
bool mixpick_used(const struct mixpick *p, unsigned int track);
/* The next song, not yet taken: the caller checks its file and then takes
   or drops it. -1 if none is left near the songs picked, even with the mix's
   own songs allowed again but the last few. random is a number the caller
   draws, for which of the few nearest it is. */
int mixpick_next(struct mixpick *p, struct mixfile *f, unsigned int random,
                 struct mixfile_track *t);

#endif /* _INSTANT_MIX_FILE_H_ */
