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

/* Daily Mixes, as Spotify's: one for each style of music played most on this
   iPod, made on it each day from the Instant Mix file Music Sync writes
   (version 2: its songs' styles and which sound alike) and the plays,
   ratings and last plays in the library. Each is music played in that style
   and music like it played less or not at all, in the same style.

   They're playlists of the iPod's own in a folder of Playlists, Daily Mixes,
   which is theirs alone: each day's take the last day's place. They're made
   at the first start of a day, or as Playlists is opened on a new day, and
   with Settings › Refresh Daily Mixes at once, a new draw each time. Music
   Sync's Personal Mixes, in Jellyfin, are the same idea, weekly. */

#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "system.h"
#include "file.h"
#include "dir.h"
#include "kernel.h"
#include "timefuncs.h"
#include "string-extra.h"
#include "lang.h"
#include "splash.h"
#include "tagcache.h"
#include "on_the_go.h"
#include "playlist_catalog.h"
#include "library_playlists.h"
#include "instant_mix.h"
#include "instant_mix_file.h"
#include "daily_mixes.h"

#define FOLDER          "Daily Mixes"
#define STATE_FILE      ROCKBOX_DIR "/daily_mixes.dat"
#define STATE_MAGIC     0x58445752u     /* "RWDX" */

#define MAX_MIXES       6
#define SHARE           6       /* % of the listening, for a style's mix */
#define SONGS           50
#define FAMILIAR        20      /* of them, music played in its style */
#define MAX_PER_ARTIST  3
#define SEEDS           20
#define HALF_LIFE       120     /* days, for a play to count half */
#define FAVOURITE       4       /* plays, a rating of four stars or more */
#define STYLE_MIN       38      /* of 255: a song is of a style at 15% */

#define KNOWN_TIME      978307200   /* 2001: a last play before is a count */

#define MAX_PLAYED      6000
#define MAX_STYLES      64
#define MAX_CANDS       400

struct played { uint16_t track, style; uint32_t weight; };
static struct played played[MAX_PLAYED];
static int nplayed;

struct cand { uint16_t track; uint32_t score; };
static struct cand cands[MAX_CANDS];

static struct mixfile_alike row[MIXFILE_MAX_ALIKE];
static char volume[16];   /* the library's "/<HDD0>" before the file's paths */
static uint32_t rnd;

struct state { uint32_t magic, day, crc, created; };

static unsigned int next_random(void)
{
    rnd ^= rnd << 13;
    rnd ^= rnd >> 17;
    rnd ^= rnd << 5;
    return rnd;
}

/* the day as a number: the same all day */
static uint32_t today(void)
{
    const struct tm *tm = get_time();
    return valid_time(tm) ? (uint32_t)(tm->tm_year * 400 + tm->tm_yday) : 0;
}

static bool is_of(struct mixfile *f, unsigned int track, uint16_t style)
{
    struct mixfile_sound s;
    if (!mixfile_sound(f, track, &s))
        return false;
    for (int i = 0; i < 3; i++)
        if (s.style[i] == style && s.p[i] >= STYLE_MIN)
            return true;
    return false;
}

static int played_at(unsigned int track)
{
    int lo = 0, hi = nplayed - 1;
    while (lo <= hi)
    {
        const int mid = (lo + hi) / 2;
        if (played[mid].track == track)
            return mid;
        if (played[mid].track < track)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

static int by_track(const void *a, const void *b)
{
    return (int)((const struct played *)a)->track
           - (int)((const struct played *)b)->track;
}

/* a play's weight, in hundredths: half after HALF_LIFE days, halving on;
   played at a time unknown (before the clock was kept), as if HALF_LIFE ago */
static uint32_t play_weight(long plays, long last, long now)
{
    const long days = last >= KNOWN_TIME && now > last ? (now - last) / 86400
                                                       : HALF_LIFE;
    const long halvings = days / HALF_LIFE;
    if (halvings >= 16)
        return 0;
    uint32_t w = (uint32_t)plays * 100 >> halvings;
    /* within a half-life, a straight line from it to its half */
    return w - w / 2 * (uint32_t)(days % HALF_LIFE) / HALF_LIFE;
}

/* The songs played or rated, as the file numbers them, with their weights
   and first styles; and the volume the library names them on */
static bool gather_played(struct mixfile *f)
{
    nplayed = 0;
    volume[0] = '\0';
    struct tm *tm = get_time();
    if (!tagcache_is_usable() || !valid_time(tm))
        return false;
    const long now = mktime(tm);
    struct tagcache_search tcs;
    static char path[MAX_PATH];
    if (!tagcache_search(&tcs, tag_filename))
        return false;
    while (nplayed < MAX_PLAYED && tagcache_get_next(&tcs, path, sizeof(path)))
    {
        const long plays = tagcache_get_numeric(&tcs, tag_playcount);
        const long rating = tagcache_get_numeric(&tcs, tag_rating);
        if (plays <= 0 && rating < 8)
            continue;
        const int track = mixfile_find(f, path);
        struct mixfile_sound s;
        if (track < 0 || !mixfile_sound(f, track, &s))
            continue;
        uint32_t w = play_weight(plays, tagcache_get_numeric(&tcs, tag_lastplayed), now)
                     + (rating >= 8 ? FAVOURITE * 100 : 0);
        if (!w || s.p[0] < STYLE_MIN)
            continue;
        if (!volume[0])
        {
            /* what's before the file's path in the library's */
            char mine[MAX_PATH];
            if (mixfile_path(f, track, mine, sizeof(mine)))
            {
                const size_t a = strlen(path), b = strlen(mine);
                if (a > b && a - b < sizeof(volume))
                    strmemccpy(volume, path, a - b + 1);
            }
        }
        played[nplayed].track = track;
        played[nplayed].style = s.style[0];
        played[nplayed].weight = w;
        nplayed++;
    }
    tagcache_search_finish(&tcs);
    qsort(played, nplayed, sizeof(played[0]), by_track);
    return nplayed > 0;
}

/* the styles with a mix: SHARE of the listening or more, the most first */
static int choose_styles(uint16_t *styles)
{
    static uint16_t st[MAX_STYLES];
    static uint32_t sw[MAX_STYLES];
    int n = 0;
    uint64_t total = 0;
    for (int i = 0; i < nplayed; i++)
    {
        int s;
        for (s = 0; s < n && st[s] != played[i].style; s++);
        if (s == n)
        {
            if (n == MAX_STYLES)
                continue;
            st[n] = played[i].style;
            sw[n++] = 0;
        }
        sw[s] += played[i].weight;
        total += played[i].weight;
    }
    int chosen = 0;
    while (chosen < MAX_MIXES)
    {
        int best = -1;
        for (int s = 0; s < n; s++)
            if (sw[s] && (best < 0 || sw[s] > sw[best]))
                best = s;
        if (best < 0 || (uint64_t)sw[best] * 100 < total * SHARE)
            break;
        styles[chosen++] = st[best];
        sw[best] = 0;
    }
    return chosen;
}

/* k of n weighted items, without repeats: a draw on the weights' running
   sum, the drawn one's weight then none */
static int draw(uint32_t *w, int n, int k, uint16_t *out, const uint16_t *items)
{
    int got = 0;
    while (got < k)
    {
        uint64_t total = 0;
        for (int i = 0; i < n; i++)
            total += w[i];
        if (!total)
            break;
        uint64_t r = ((uint64_t)next_random() << 16 ^ next_random()) % total;
        int i = 0;
        while (r >= w[i])
            r -= w[i++];
        out[got++] = items[i];
        w[i] = 0;
    }
    return got;
}

static uint32_t isqrt(uint32_t x)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > x)
        b >>= 2;
    while (b)
    {
        if (x >= r + b)
        {
            x -= r + b;
            r = (r >> 1) + b;
        }
        else
            r >>= 1;
        b >>= 2;
    }
    return r;
}

/* One style's mix, its songs into out: those played in it, the most played
   likelier, and those like them of the style not played, the likest
   likelier, spread through each other; MAX_PER_ARTIST an artist. Short of
   music not played, more of the played. */
static int one_mix(struct mixfile *f, uint16_t style, uint16_t *out)
{
    static uint16_t mine[MAX_CANDS], items[MAX_CANDS];
    static uint32_t mine_w[MAX_CANDS], w[MAX_CANDS];
    static uint16_t fam[SONGS], fresh[SONGS];
    /* the played of the style, the heaviest SEEDS as seeds */
    int n = 0;
    for (int i = 0; i < nplayed && n < MAX_CANDS; i++)
        if (is_of(f, played[i].track, style))
        {
            mine[n] = played[i].track;
            mine_w[n++] = played[i].weight;
        }
    static uint16_t seeds[SEEDS];
    static uint32_t seed_w[SEEDS];
    int nseeds = 0;
    for (int i = 0; i < n; i++)
    {
        int at = nseeds < SEEDS ? nseeds++ : SEEDS;
        while (at > 0 && seed_w[at - 1] < mine_w[i])
        {
            if (at < SEEDS)
            {
                seeds[at] = seeds[at - 1];
                seed_w[at] = seed_w[at - 1];
            }
            at--;
        }
        if (at < SEEDS)
        {
            seeds[at] = mine[i];
            seed_w[at] = mine_w[i];
        }
    }
    int nfam = draw(mine_w, n, FAMILIAR, fam, mine);

    /* like the seeds, of the style, not played */
    int nc = 0;
    for (int s = 0; s < nseeds; s++)
    {
        const uint32_t sw = isqrt(seed_w[s]);
        const int got = mixfile_alike(f, seeds[s], row);
        for (int i = 0; i < got; i++)
        {
            const unsigned int t = row[i].track;
            if (played_at(t) >= 0 || !is_of(f, t, style))
                continue;
            int c;
            for (c = 0; c < nc && cands[c].track != t; c++);
            if (c == nc)
            {
                if (nc == MAX_CANDS)
                    continue;
                cands[nc].track = t;
                cands[nc++].score = 0;
            }
            cands[c].score += row[i].score / 256 * sw;
        }
    }
    for (int c = 0; c < nc; c++)
    {
        items[c] = cands[c].track;
        w[c] = cands[c].score + 1;
    }
    const int nfresh = draw(w, nc, SONGS - nfam, fresh, items);
    nfam += draw(mine_w, n, SONGS - nfam - nfresh, fam + nfam, mine);

    /* through each other, an artist MAX_PER_ARTIST times, a song once */
    static uint16_t artists[SONGS], counts[SONGS];
    static uint32_t titles[SONGS];
    int nart = 0, ntitles = 0, got = 0, a = 0, b = 0;
    while ((a < nfam || b < nfresh) && got < SONGS)
    {
        const bool from_fam = a < nfam
            && (b >= nfresh || next_random() % (unsigned)(nfam - a + nfresh - b)
                               < (unsigned)(nfam - a));
        const uint16_t t = from_fam ? fam[a++] : fresh[b++];
        struct mixfile_track tr;
        if (!mixfile_track(f, t, &tr))
            continue;
        bool dup = false;
        for (int i = 0; i < ntitles && !dup; i++)
            dup = tr.title && titles[i] == tr.title;
        if (dup)
            continue;
        int ai = -1;
        if (tr.artist != MIXFILE_NO_ARTIST)
        {
            for (ai = 0; ai < nart && artists[ai] != tr.artist; ai++);
            if (ai == nart)
            {
                artists[nart] = tr.artist;
                counts[nart++] = 0;
            }
            if (counts[ai] >= MAX_PER_ARTIST)
                continue;
            counts[ai]++;
        }
        titles[ntitles++] = tr.title;
        out[got++] = t;
    }
    return got;
}

/* the folder, emptied of the last day's mixes */
static bool fresh_folder(char *dir, size_t size)
{
    catalog_get_directory(dir, size);   /* made if it isn't yet */
    size_t len = strlen(dir);
    if (!len)
        return false;
    while (len > 1 && dir[len - 1] == '/')
        dir[--len] = '\0';
    snprintf(dir + len, size - len, "/" FOLDER);
    if (!dir_exists(dir) && mkdir(dir) != 0)
        return false;
    /* the names first, then removed: none removed while it's read */
    static char names[MAX_MIXES * 2][128];
    int n = 0;
    DIR *d = opendir(dir);
    if (!d)
        return false;
    struct dirent *e;
    while (n < (int)ARRAYLEN(names) && (e = readdir(d)))
    {
        const char *dot = strrchr(e->d_name, '.');
        if (dot && !strcasecmp(dot, ".m3u8"))
            strmemccpy(names[n++], e->d_name, sizeof(names[0]));
    }
    closedir(d);
    char path[MAX_PATH];
    for (int i = 0; i < n; i++)
    {
        if (snprintf(path, sizeof(path), "%s/%s", dir, names[i])
            >= (int)sizeof(path))
            continue;
        if (remove(path) == 0)
        {
            lp_index_forget(path);
            lp_source_moved(path, NULL);
        }
    }
    return true;
}

static long size_of(const char *file)
{
    const int fd = open(file, O_RDONLY);
    if (fd < 0)
        return 0;
    const off_t size = lseek(fd, 0, SEEK_END);
    close(fd);
    return size > 0 ? (long)size : 0;
}

/* a mix written as a playlist of the iPod's own, its index with it */
static bool write_mix(struct mixfile *f, const char *dir, uint16_t style,
                      const uint16_t *songs, int n)
{
    char style_name[64], name[96], file[MAX_PATH], song[MAX_PATH],
         path[MAX_PATH];
    if (!mixfile_style_name(f, style, style_name, sizeof(style_name), true))
        return false;
    snprintf(name, sizeof(name), str(LANG_DAILY_MIX), style_name);
    if (snprintf(file, sizeof(file), "%s/%s.m3u8", dir, name)
        >= (int)sizeof(file))
        return false;
    const int fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return false;
    const bool ok = write(fd, "#EXTM3U\n", 8) == 8;
    if (close(fd) < 0 || !ok)
    {
        remove(file);
        return false;
    }
    lp_index_new(file);
    const long before = size_of(file);
    for (int i = 0; i < n; i++)
        if (mixfile_path(f, songs[i], song, sizeof(song))
            && snprintf(path, sizeof(path), "%s%s", volume, song)
               < (int)sizeof(path))
            playlist_file_append(file, path);
    lp_index_appended(file, before);
    return true;
}

static void save_state(uint32_t day, const struct mixfile *f)
{
    struct state s = { STATE_MAGIC, day, f ? f->crc : 0, f ? f->created : 0 };
    const int fd = open(STATE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return;
    write(fd, &s, sizeof(s));
    close(fd);
}

/* made, for today: the number of mixes, 0 for none (no listening yet, or no
   version 2 file); noted as made today unless the library couldn't be read */
static int make(bool fresh_draw)
{
    struct mixfile f;
    if (!tagcache_is_usable() || !mixfile_open(&f, INSTANT_MIX_FILE))
        return 0;
    int made = 0;
    rnd = today() * 2654435761u ^ (fresh_draw ? (uint32_t)current_tick : 0);
    if (!rnd)
        rnd = 1;
    if (f.version >= 2 && gather_played(&f))
    {
        static uint16_t styles[MAX_MIXES], songs[SONGS];
        const int n = choose_styles(styles);
        char dir[MAX_PATH];
        if (n && fresh_folder(dir, sizeof(dir)))
            for (int i = 0; i < n; i++)
            {
                const int got = one_mix(&f, styles[i], songs);
                if (got >= 10 && write_mix(&f, dir, styles[i], songs, got))
                    made++;
            }
    }
    save_state(today(), &f);
    mixfile_close(&f);
    return made;
}

void daily_mixes_due(void)
{
    struct state s;
    const uint32_t day = today();
    /* no clock, or the library not read yet (being updated): later */
    if (!day || !tagcache_is_usable())
        return;
    int fd = open(STATE_FILE, O_RDONLY);
    bool known = false;
    if (fd >= 0)
    {
        known = read(fd, &s, sizeof(s)) == (ssize_t)sizeof(s)
                && s.magic == STATE_MAGIC;
        close(fd);
    }
    if (known && s.day == day)
    {
        /* made today, from the file as it is: nothing to do */
        struct mixfile f;
        if (!mixfile_open(&f, INSTANT_MIX_FILE))
            return;
        const bool same = f.crc == s.crc && f.created == s.created;
        mixfile_close(&f);
        if (same)
            return;
    }
    splash(0, str(LANG_MAKING_DAILY_MIXES));
    make(false);
}

int daily_mixes_refresh(void)
{
    splash(0, str(LANG_MAKING_DAILY_MIXES));
    const int made = make(true);
    if (made > 0)
        splashf(HZ * 2, str(LANG_DAILY_MIXES_MADE), made);
    else
        splash(HZ * 3, str(LANG_DAILY_MIXES_NONE));
    return 0;
}
