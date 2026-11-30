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
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "string-extra.h"
#include "system.h"
#include "file.h"
#include "covers_table.h"
#ifdef HAVE_MULTIVOLUME
#include "pathfuncs.h"
#endif
#include "instant_mix_file.h"

/* The file's records, as they lie in it, little-endian */
#define TRACK_SIZE  12
#define INDEX_SIZE  8
#define ALIKE_SIZE  4

static uint32_t get32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint16_t get16(const uint8_t *p)
{
    return p[0] | p[1] << 8;
}

/* len bytes at off, all of them within the file, or false */
static bool read_at(struct mixfile *f, uint32_t off, void *buf, size_t len)
{
    if (off > f->size || len > f->size - off)
        return false;
    if (lseek(f->fd, off, SEEK_SET) != (off_t)off)
        return false;
    return read(f->fd, buf, len) == (ssize_t)len;
}

bool mixfile_open(struct mixfile *f, const char *path)
{
    uint8_t h[MIXFILE_HEADER];
    f->fd = open(path, O_RDONLY);
    if (f->fd < 0)
        return false;
    off_t size = lseek(f->fd, 0, SEEK_END);
    f->size = size > 0 && size < 0x7fffffff ? (uint32_t)size : 0;
    if (!read_at(f, 0, h, sizeof(h)))
        goto bad;
    if (get32(h) != MIXFILE_MAGIC || get32(h + 4) != MIXFILE_VERSION
        || get32(h + 8) != MIXFILE_HEADER)
        goto bad;
    f->count = get32(h + 12);
    f->alike = get32(h + 16);
    f->tracks_off = get32(h + 20);
    f->index_off = get32(h + 24);
    f->rows_off = get32(h + 28);
    f->paths_off = get32(h + 32);
    f->paths_size = get32(h + 36);
    f->created = get32(h + 40);
    f->crc = get32(h + 44);
    /* each table where the one before it ends, and the paths at the file's
       end: then no record read through these can be outside the file, and
       a file cut short is known by its size alone */
    if (f->count < 2 || f->count >= MIXFILE_NO_TRACK
        || f->alike < 1 || f->alike > MIXFILE_MAX_ALIKE
        || f->tracks_off != MIXFILE_HEADER
        || f->index_off != f->tracks_off + f->count * TRACK_SIZE
        || f->rows_off != f->index_off + f->count * INDEX_SIZE
        || f->paths_off != f->rows_off + f->count * f->alike * ALIKE_SIZE
        || f->paths_size < f->count * 2
        || f->paths_off + f->paths_size != f->size)
        goto bad;
    return true;
bad:
    close(f->fd);
    f->fd = -1;
    return false;
}

void mixfile_close(struct mixfile *f)
{
    if (f->fd >= 0)
        close(f->fd);
    f->fd = -1;
}

bool mixfile_check_sum(struct mixfile *f)
{
    static uint8_t buf[4096];
    uint32_t crc = 0;
    uint32_t off = MIXFILE_HEADER;
    while (off < f->size)
    {
        size_t len = MIN(sizeof(buf), f->size - off);
        if (!read_at(f, off, buf, len))
            return false;
        crc = covers_crc32(crc, buf, len);
        off += len;
    }
    return crc == f->crc;
}

uint32_t mixfile_path_hash(const char *path)
{
    uint32_t h = 0x811c9dc5u;
    for (const unsigned char *p = (const unsigned char *)path; *p; p++)
    {
        unsigned char c = *p;
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        h = (h ^ c) * 0x01000193u;
    }
    return h;
}

bool mixfile_track(struct mixfile *f, unsigned int track,
                   struct mixfile_track *out)
{
    uint8_t r[TRACK_SIZE];
    if (track >= f->count
        || !read_at(f, f->tracks_off + track * TRACK_SIZE, r, sizeof(r)))
        return false;
    out->path_off = get32(r);
    out->title = get32(r + 4);
    out->artist = get16(r + 8);
    return out->path_off < f->paths_size;
}

bool mixfile_path(struct mixfile *f, unsigned int track, char *buf,
                  size_t size)
{
    struct mixfile_track t;
    if (size < 2 || !mixfile_track(f, track, &t))
        return false;
    size_t len = MIN(size, f->paths_size - t.path_off);
    if (!read_at(f, f->paths_off + t.path_off, buf, len))
        return false;
    return memchr(buf, '\0', len) != NULL && buf[0] == '/';
}

int mixfile_find(struct mixfile *f, const char *path)
{
#ifdef HAVE_MULTIVOLUME
    /* the file's paths are from the top of the disk it was made on, without
       its volume: the library's "/<HDD0>/iPod_Control/..." is
       "/iPod_Control/..." in it, as in iTunesDB (itunesdb.c) */
    path_strip_volume(path, &path, false);
#endif
    const uint32_t hash = mixfile_path_hash(path);
    uint8_t r[INDEX_SIZE];
    uint32_t lo = 0, hi = f->count;
    while (lo < hi) /* the first of the hash */
    {
        uint32_t mid = lo + (hi - lo) / 2;
        if (!read_at(f, f->index_off + mid * INDEX_SIZE, r, sizeof(r)))
            return -1;
        if (get32(r) < hash)
            lo = mid + 1;
        else
            hi = mid;
    }
    /* each of the hash, its path to be the one: two paths can share one */
    char name[MAX_PATH];
    for (; lo < f->count; lo++)
    {
        if (!read_at(f, f->index_off + lo * INDEX_SIZE, r, sizeof(r))
            || get32(r) != hash)
            return -1;
        uint32_t track = get32(r + 4);
        if (mixfile_path(f, track, name, sizeof(name))
            && !strcasecmp(name, path))
            return track;
    }
    return -1;
}

int mixfile_alike(struct mixfile *f, unsigned int track,
                  struct mixfile_alike *out)
{
    static uint8_t row[MIXFILE_MAX_ALIKE * ALIKE_SIZE];
    if (track >= f->count
        || !read_at(f, f->rows_off + track * f->alike * ALIKE_SIZE, row,
                    f->alike * ALIKE_SIZE))
        return -1;
    int n = 0;
    for (uint32_t i = 0; i < f->alike; i++)
    {
        uint16_t t = get16(row + i * ALIKE_SIZE);
        if (t == MIXFILE_NO_TRACK)
            break;
        if (t >= f->count || t == track)
            continue; /* not of this file: passed over */
        out[n].track = t;
        out[n].score = get16(row + i * ALIKE_SIZE + 2);
        n++;
    }
    return n;
}

/* -- picking ------------------------------------------------------------- */

/* How much each song a next one is near counts: the last picked most, the
   one the mix began with kept in it throughout */
static const unsigned int recent_weight[MIXPICK_RECENT] = { 100, 60, 35 };
#define SEED_WEIGHT     50
/* a song by the artist of the last one counts this much (in 100ths), by
   that of one of the two before it this much */
#define SAME_ARTIST_LAST    40
#define SAME_ARTIST_RECENT  70
/* how many of the nearest are weighed with their artists and titles, and how
   many of those the next is drawn from */
#define LOOK                24
/* once nothing new is left near, a song may come again after this many */
#define AGAIN_AFTER         8
#define DRAW                3
#define SOURCES             (MIXPICK_RECENT + 1)

struct cand
{
    uint16_t track;
    uint32_t score;
};

/* the UI thread's alone, as all of Instant Mix's picking */
static struct cand cands[SOURCES * MIXFILE_MAX_ALIKE];
static struct mixfile_alike row[MIXFILE_MAX_ALIKE];

bool mixpick_used(const struct mixpick *p, unsigned int track)
{
    return track >= MIXFILE_NO_TRACK
           || (p->used[track / 8] & (1 << (track % 8)));
}

static void set_used(struct mixpick *p, unsigned int track)
{
    if (track < MIXFILE_NO_TRACK)
        p->used[track / 8] |= 1 << (track % 8);
}

void mixpick_drop(struct mixpick *p, unsigned int track)
{
    set_used(p, track);
}

static void note_title(struct mixpick *p, uint32_t title)
{
    if (!title)
        return;
    p->titles[p->title_at] = title;
    p->title_at = (p->title_at + 1) % MIXPICK_TITLES;
}

void mixpick_take(struct mixpick *p, unsigned int track,
                  const struct mixfile_track *t)
{
    set_used(p, track);
    for (int i = MIXPICK_RECENT - 1; i > 0; i--)
    {
        p->recent[i] = p->recent[i - 1];
        p->artists[i] = p->artists[i - 1];
    }
    p->recent[0] = track;
    p->artists[0] = t->artist;
    note_title(p, t->title);
}

void mixpick_begin(struct mixpick *p, struct mixfile *f, unsigned int seed)
{
    memset(p, 0, sizeof(*p));
    for (int i = 0; i < MIXPICK_RECENT; i++)
    {
        p->recent[i] = MIXFILE_NO_TRACK;
        p->artists[i] = MIXFILE_NO_ARTIST;
    }
    p->seed = seed;
    struct mixfile_track t = { .title = 0, .artist = MIXFILE_NO_ARTIST };
    mixfile_track(f, seed, &t);
    mixpick_take(p, seed, &t);
}

/* the song taken among the last n, as another file or the same */
static bool title_recent(const struct mixpick *p, uint32_t title, int n)
{
    if (!title)
        return false;
    for (int i = 1; i <= n; i++)
        if (p->titles[(p->title_at + MIXPICK_TITLES - i) % MIXPICK_TITLES]
            == title)
            return true;
    return false;
}

static int by_score(const void *a, const void *b)
{
    const struct cand *x = a, *y = b;
    return x->score < y->score ? 1 : x->score > y->score ? -1
           : (int)x->track - (int)y->track;
}

/* the songs near each source, their nearness times the source's weight
   summed: a song near several counts for each */
static int gather(struct mixfile *f, const uint16_t *src,
                  const unsigned int *weight, int nsrc)
{
    int n = 0;
    for (int s = 0; s < nsrc; s++)
    {
        if (src[s] == MIXFILE_NO_TRACK)
            continue;
        int got = mixfile_alike(f, src[s], row);
        for (int i = 0; i < got; i++)
        {
            uint32_t add = (uint32_t)row[i].score * weight[s] / 100;
            int c;
            for (c = 0; c < n && cands[c].track != row[i].track; c++);
            if (c == n)
            {
                cands[n].track = row[i].track;
                cands[n].score = 0;
                n++;
            }
            cands[c].score += add;
        }
    }
    qsort(cands, n, sizeof(cands[0]), by_score);
    return n;
}

/* of the gathered, the next: drawn from the DRAW best once each artist's
   and title's turn is weighed in, none of the last titles songs again; -1 if
   none can come */
static int choose(struct mixpick *p, struct mixfile *f, int n, int titles,
                  unsigned int random, struct mixfile_track *out)
{
    struct cand best[DRAW];
    struct mixfile_track best_t[DRAW];
    int found = 0, looked = 0;
    for (int i = 0; i < n && looked < LOOK; i++)
    {
        struct mixfile_track t;
        const unsigned int track = cands[i].track;
        if (mixpick_used(p, track) || !mixfile_track(f, track, &t)
            || title_recent(p, t.title, titles))
            continue;
        looked++;
        uint32_t score = cands[i].score;
        if (t.artist != MIXFILE_NO_ARTIST)
        {
            if (t.artist == p->artists[0])
                score = score / 100 * SAME_ARTIST_LAST;
            else
                for (int r = 1; r < MIXPICK_RECENT; r++)
                    if (t.artist == p->artists[r])
                    {
                        score = score / 100 * SAME_ARTIST_RECENT;
                        break;
                    }
        }
        int at = found < DRAW ? found : DRAW;
        while (at > 0 && best[at - 1].score < score)
        {
            if (at < DRAW)
            {
                best[at] = best[at - 1];
                best_t[at] = best_t[at - 1];
            }
            at--;
        }
        if (at < DRAW)
        {
            best[at].track = track;
            best[at].score = score;
            best_t[at] = t;
            if (found < DRAW)
                found++;
        }
    }
    if (!found)
        return -1;
    uint64_t total = 0;
    for (int i = 0; i < found; i++)
        total += best[i].score + 1;
    uint64_t r = random % total;
    int i = 0;
    while (r >= (uint64_t)best[i].score + 1)
        r -= best[i++].score + 1;
    *out = best_t[i];
    return best[i].track;
}

int mixpick_next(struct mixpick *p, struct mixfile *f, unsigned int random,
                 struct mixfile_track *t)
{
    uint16_t src[SOURCES];
    unsigned int weight[SOURCES];
    for (int stage = 0; stage < 3; stage++)
    {
        int nsrc = 0;
        if (stage == 1)
        {
            /* all near the last few taken: further out, from the songs
               nearest the last one, as alike as they are to it */
            int got = mixfile_alike(f, p->recent[0], row);
            for (int i = 0; i < got && nsrc < SOURCES; i++)
            {
                src[nsrc] = row[i].track;
                weight[nsrc++] = 1 + row[i].score * 99u / 65535;
            }
        }
        else
        {
            for (int i = 0; i < MIXPICK_RECENT; i++)
            {
                src[nsrc] = p->recent[i];
                weight[nsrc++] = recent_weight[i];
            }
            src[nsrc] = p->seed;
            weight[nsrc++] = SEED_WEIGHT;
        }
        if (stage == 2)
        {
            /* nothing new left near: the mix's own songs again, but the
               last few and the first */
            memset(p->used, 0, sizeof(p->used));
            for (int i = 0; i < MIXPICK_RECENT; i++)
                set_used(p, p->recent[i]);
            set_used(p, p->seed);
        }
        int n = gather(f, src, weight, nsrc);
        int track = choose(p, f, n, stage == 2 ? AGAIN_AFTER : MIXPICK_TITLES,
                           random, t);
        if (track >= 0)
            return track;
    }
    return -1;
}
