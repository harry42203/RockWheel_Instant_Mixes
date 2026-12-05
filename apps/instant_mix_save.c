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

/* Save Mix as Playlist, in Now Playing's menu while an Instant Mix plays:
   the mix as it stands, the songs played and those to come, as a playlist
   of the iPod's own, its name asked with one made from the mix's styles
   ("Shoegaze & Dream Pop Mix"), or from its first song's title where the
   file has no styles or the mix none that stands out ("Mix from Song"). A
   name already taken gets the day ("Post-Punk Mix · 5 Dec"). */

#include "config.h"
#include <stdio.h>
#include <string.h>
#include "system.h"
#include "file.h"
#include "string-extra.h"
#include "timefuncs.h"
#include "lang.h"
#include "splash.h"
#include "playlist.h"
#include "metadata.h"
#include "on_the_go.h"
#include "playlist_catalog.h"
#include "library_playlists.h"
#include "ipod_playlists.h"
#include "instant_mix.h"
#include "instant_mix_file.h"
#include "instant_mix_save.h"

/* the styles counted: of the first so many of the mix's songs */
#define NAME_FROM       100
/* a style stands out at this share of the songs' likelihoods, two together
   at this */
#define ONE_STYLE       55
#define TWO_STYLES      60

struct tally
{
    uint16_t style[16];
    uint32_t weight[16];
    int n;
    uint32_t total;
};

static void count(struct tally *t, uint16_t style, uint32_t w)
{
    int i;
    for (i = 0; i < t->n && t->style[i] != style; i++);
    if (i == t->n)
    {
        if (t->n == (int)ARRAYLEN(t->style))
            return;
        t->style[t->n] = style;
        t->weight[t->n++] = 0;
    }
    t->weight[i] += w;
}

/* the mix's two likeliest styles, by its songs' first two: false if none
   stands out */
static bool mix_styles(struct mixfile *f, int songs, char *name,
                       size_t size)
{
    static struct tally t;
    memset(&t, 0, sizeof(t));
    struct playlist_track_info info;
    for (int i = 0; i < songs && i < NAME_FROM; i++)
    {
        struct mixfile_sound s;
        if (playlist_get_track_info(NULL, i, &info) < 0)
            continue;
        int track = mixfile_find(f, info.filename);
        if (track < 0 || !mixfile_sound(f, track, &s))
            continue;
        for (int j = 0; j < 2; j++)
            if (s.style[j] != MIXFILE_NO_STYLE)
            {
                count(&t, s.style[j], s.p[j]);
                t.total += s.p[j];
            }
    }
    if (!t.total)
        return false;
    int a = -1, b = -1;
    for (int i = 0; i < t.n; i++)
    {
        if (a < 0 || t.weight[i] > t.weight[a])
        {
            b = a;
            a = i;
        }
        else if (b < 0 || t.weight[i] > t.weight[b])
            b = i;
    }
    char first[64], second[64];
    if (!mixfile_style_name(f, t.style[a], first, sizeof(first), true))
        return false;
    if (t.weight[a] * 100 >= t.total * ONE_STYLE)
    {
        snprintf(name, size, str(LANG_STYLE_MIX), first);
        return true;
    }
    if (b >= 0 && (t.weight[a] + t.weight[b]) * 100 >= t.total * TWO_STYLES
        && mixfile_style_name(f, t.style[b], second, sizeof(second), true))
    {
        snprintf(name, size, str(LANG_STYLES_MIX), first, second);
        return true;
    }
    return false;
}

/* "Mix from" the mix's first song's title, or its file's name */
static void mix_from(char *name, size_t size)
{
    struct playlist_track_info info;
    static struct mp3entry id3;
    const char *title = NULL;
    if (playlist_get_track_info(NULL, 0, &info) >= 0)
    {
        const int fd = open(info.filename, O_RDONLY);
        const bool got = fd >= 0 && get_metadata(&id3, fd, info.filename)
                         && id3.title && id3.title[0];
        if (fd >= 0)
            close(fd);
        if (got)
            title = id3.title;
        else
        {
            const char *slash = strrchr(info.filename, '/');
            title = slash ? slash + 1 : info.filename;
        }
    }
    snprintf(name, size, str(LANG_MIX_FROM), title ? title : "");
}

/* the name with the day, if a playlist has it already */
static void with_day_if_taken(char *name, size_t size)
{
    char dir[MAX_PATH], path[2 * MAX_PATH + 8];
    if (!catalog_directory_name(dir, sizeof(dir)))
        return;
    snprintf(path, sizeof(path), "%s/%s.m3u8", dir, name);
    if (!file_exists(path))
        return;
    static const char *const months[12] = { "Jan", "Feb", "Mar", "Apr", "May",
        "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    const struct tm *tm = get_time();
    if (!tm || tm->tm_mon < 0 || tm->tm_mon > 11)
        return;
    const size_t len = strlen(name);
    snprintf(name + len, size - len, " \xc2\xb7 %d %s", tm->tm_mday,
             months[tm->tm_mon]);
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

int instant_mix_save(void)
{
    const int songs = playlist_amount();
    if (!instant_mix_playing() || songs <= 0)
        return 0;
    char name[MAX_PATH];
    struct mixfile f;
    bool named = false;
    if (mixfile_open(&f, INSTANT_MIX_FILE))
    {
        named = mix_styles(&f, songs, name, sizeof(name));
        mixfile_close(&f);
    }
    if (!named)
        mix_from(name, sizeof(name));
    with_day_if_taken(name, sizeof(name));

    char made[MAX_PATH];
    const int ret = ip_new_playlist_named(name, made, sizeof(made));
    if (ret <= 0)
        return ret;
    /* its songs, then its index once for them all */
    const long before = size_of(made);
    int saved = 0;
    struct playlist_track_info info;
    for (int i = 0; i < songs; i++)
        if (playlist_get_track_info(NULL, i, &info) >= 0
            && playlist_file_append(made, info.filename))
            saved++;
    lp_index_appended(made, before);
    splashf(HZ * 2, str(LANG_MIX_SAVED), saved);
    return 1;
}
