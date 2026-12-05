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
#include <stdlib.h>
#include <string.h>
#include "system.h"
#include "file.h"
#include "core_alloc.h"
#include "misc.h"
#include "dir.h"
#include "pathfuncs.h"
#include "lang.h"
#include "settings.h"
#include "splash.h"
#include "talk.h"
#include "string-extra.h"
#include "itunesdb.h"
#include "library_playlists.h"
#include "music_search.h"
#include "on_the_go.h"
#include "tree.h"
#include "filetree.h"
#include "playlist_catalog.h"
#include "root_menu.h"
#include "ipod_playlists.h"

/* The hashes of the paths in the import's list, sorted: whether a playlist or
   folder is synced, without opening the file. 300 playlists, 2.4 KB. With
   them, where the list may not have them all, those of the import's files
   found by their mark, and of the folders with only such things in them.
   And at the end of the same room, those of its smart ones, sorted too */
static int synced_handle;
static int synced_count;
static int smart_count, smart_at;
static bool synced_loaded;

static int cmp_hash(const void *a, const void *b)
{
    const uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? -1 : x > y;
}

/* The path of a line of the list, read as the import reads them
   (load_old_playlists()): past its hash, size and time; past its hash and
   size, as one kept from an older list has it; the line itself as 1.4.0
   wrote them; or past "dir ". None for a smart one's mark, the version's
   line or the stamp's. */
static const char *list_path(char *line)
{
    if (line[0] == '/')
        return line;
    if (!strncmp(line, "dir /", 5))
        return line + 4;
    if (!strncmp(line, "smart ", 6))
        return NULL;
    char *at = strchr(line, ' ');
    if (at)
        at = strchr(at + 1, ' ');
    if (at && at[1] != '/')
        at = strchr(at + 1, ' ');
    return at && at[1] == '/' ? at + 1 : NULL;
}

/* whether the list, read from its start, has all of the import's: one
   written from the iTunesDB there now, which says so on its second line */
static bool list_of_this_itunesdb(int fd)
{
    char line[48];
    uint32_t size, mtime;
    const size_t stamp = sizeof(ITUNESDB_PLAYLISTS_STAMP) - 1;
    if (read_line(fd, line, sizeof(line)) <= 0 || strncmp(line, "version ", 8)
        || read_line(fd, line, sizeof(line)) <= 0
        || strncmp(line, ITUNESDB_PLAYLISTS_STAMP, stamp)
        || !itunesdb_stamp(&size, &mtime))
        return false;
    char *end;
    return strtoul(line + stamp, &end, 10) == size
           && strtoul(end, NULL, 10) == mtime;
}

/* where iTunesDB, the songs Finder copies and their covers are */
#define IPOD_CONTROL "/iPod_Control"

static bool top_folder(char *root, size_t size);
static bool listed(const char *path, int first, int n);
static bool is_playlist_name(const char *name);

/* the playlists and folders in a folder and in those in it, as far as
   synced_marked() goes */
static int entries_in(char *path, size_t len, int depth)
{
    DIR *dir = opendir(len ? path : "/");
    if (!dir)
        return 0;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(dir)))
    {
        if (e->d_name[0] == '.')
            continue;
        if (!(dir_get_info(dir, e).attribute & ATTR_DIRECTORY))
        {
            n += is_playlist_name(e->d_name);
            continue;
        }
        n++;
        if (depth < 8
            && (size_t)snprintf(path + len, MAX_PATH - len, "/%s", e->d_name)
               < MAX_PATH - len
            && strcasecmp(path, IPOD_CONTROL))
            n += entries_in(path, strlen(path), depth + 1);
    }
    closedir(dir);
    path[len] = '\0';
    return n;
}

/* Whether a folder holds something, and nothing but playlists and folders
   of the import's: by the list's first listed ones, or by the mark of a
   file, or as a folder of such. Those the list hasn't are added after them,
   as many as there's room for before room. The Mac's ._ files count for
   nothing, as for the import (imports_only()); another file makes the folder
   the user's, and so does the iPod's own, which the import never writes in:
   with the disk's top as the catalogue, iTunesDB's folder and the songs'
   aren't gone through. */
static bool synced_marked(char *path, size_t len, int depth, int list,
                          int room)
{
    DIR *dir = opendir(len ? path : "/");
    if (!dir)
        return false;
    bool any = false, only = true;
    struct dirent *e;
    while ((e = readdir(dir)))
    {
        if (e->d_name[0] == '.')
            continue;
        any = true;
        const bool is_dir = dir_get_info(dir, e).attribute & ATTR_DIRECTORY;
        if ((!is_dir && !is_playlist_name(e->d_name))
            || (size_t)snprintf(path + len, MAX_PATH - len, "/%s", e->d_name)
               >= MAX_PATH - len
            || (is_dir && !strcasecmp(path, IPOD_CONTROL)))
        {
            only = false;
            continue;
        }
        const bool in_list = listed(path, 0, list);
        /* a folder gone through as listed too, for the files in it */
        bool marked;
        if (is_dir)
            marked = depth < 8 && synced_marked(path, strlen(path), depth + 1,
                                                list, room);
        else
            marked = !in_list && itunesdb_own_playlist(path);
        if (marked && !in_list && synced_count < room)
        {
            uint64_t *hashes = core_get_data(synced_handle);
            hashes[synced_count++] = itunesdb_path_hash(path);
        }
        only = only && (in_list || marked);
    }
    closedir(dir);
    path[len] = '\0';
    return any && only;
}

void ip_synced_load(void)
{
    if (synced_handle > 0)
        synced_handle = core_free(synced_handle);
    synced_count = smart_count = 0;
    synced_loaded = true;
    int fd = open(ITUNESDB_PLAYLISTS_LIST, O_RDONLY);
    /* a line a playlist or folder: room for each */
    char buf[512];
    int lines = 0;
    ssize_t n;
    while (fd >= 0 && (n = read(fd, buf, sizeof(buf))) > 0)
    {
        for (ssize_t i = 0; i < n; i++)
            lines += buf[i] == '\n';
    }
    /* The list of another iTunesDB, as when an import couldn't write it all,
       one before 2.1.0, or none, as when lost: the marks looked at too, with
       room for each playlist and folder there */
    char root[MAX_PATH];
    const bool whole = fd >= 0 && lseek(fd, 0, SEEK_SET) == 0
                       && list_of_this_itunesdb(fd);
    /* only with an iTunesDB: without one, no import's files are missing
       from its list, and an iPod not synced from a computer has nothing to
       look at */
    uint32_t size, mtime;
    const bool marks = !whole && itunesdb_stamp(&size, &mtime)
                       && top_folder(root, sizeof(root));
    if (marks && !root[1])
        root[0] = '\0'; /* the disk's top, its paths from "/" */
    const size_t root_len = marks ? strlen(root) : 0;
    const int found = marks ? entries_in(root, root_len, 0) : 0;
    const int room = lines + found;
    if (room == 0 || (fd >= 0 && lseek(fd, 0, SEEK_SET) != 0))
    {
        if (fd >= 0)
            close(fd);
        return;
    }
    synced_handle = core_alloc((size_t)room * sizeof(uint64_t));
    if (synced_handle <= 0)
    {
        synced_handle = 0;
        if (fd >= 0)
            close(fd);
        return;
    }
    char line[MAX_PATH + 64];
    while (fd >= 0 && synced_count + smart_count < lines
           && read_line(fd, line, sizeof(line)) > 0)
    {
        uint64_t *hashes = core_get_data(synced_handle);
        const char *path = list_path(line);
        if (path)
            hashes[synced_count++] = itunesdb_path_hash(path);
        else if (!strncmp(line, "smart /", 7))
            hashes[room - ++smart_count] = itunesdb_path_hash(line + 6);
    }
    if (fd >= 0)
        close(fd);
    uint64_t *hashes = core_get_data(synced_handle);
    qsort(hashes, synced_count, sizeof(uint64_t), cmp_hash);
    if (marks)
    {
        const int list = synced_count;
        synced_marked(root, root_len, 0, list, room - smart_count);
        if (synced_count > list)
        {
            hashes = core_get_data(synced_handle);
            qsort(hashes, synced_count, sizeof(uint64_t), cmp_hash);
        }
    }
    hashes = core_get_data(synced_handle);
    qsort(hashes + room - smart_count, smart_count, sizeof(uint64_t), cmp_hash);
    smart_at = room - smart_count;
}

bool ip_synced_loaded(void)
{
    return synced_loaded;
}

/* the hash among n sorted ones from first, of the room's */
static bool listed(const char *path, int first, int n)
{
    if (n == 0)
        return false;
    const uint64_t hash = itunesdb_path_hash(path);
    const uint64_t *hashes = (const uint64_t *)core_get_data(synced_handle) + first;
    int lo = 0, hi = n - 1;
    while (lo <= hi)
    {
        const int mid = (lo + hi) / 2;
        if (hashes[mid] == hash)
            return true;
        if (hashes[mid] < hash)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return false;
}

bool ip_is_synced(const char *path)
{
    return listed(path, 0, synced_count);
}

bool ip_is_smart(const char *path)
{
    return listed(path, smart_at, smart_count);
}

/* a playlist's name or path, not that of the Mac's "._" file beside one */
static bool is_playlist_name(const char *name)
{
    const char *base = strrchr(name, '/');
    if (is_macos_name(base ? base + 1 : name))
        return false;
    const char *ext = strrchr(name, '.');
    return ext && (!strcasecmp(ext, ".m3u8") || !strcasecmp(ext, ".m3u"));
}

bool ip_editable(const char *path)
{
    return path && path[0] && !ip_is_synced(path)
           && strcasecmp(path, OTG_FILE) && !itunesdb_own_playlist(path);
}

/* Each playlist in a folder and those in it, as a path relative to it, to
   each(); false if each() said to stop */
static bool walk(char *path, size_t len, int depth,
                 bool (*each)(const char *path, size_t root, bool dir, void *data),
                 size_t root, void *data)
{
    DIR *dir = opendir(path);
    if (!dir)
        return true;
    bool go_on = true;
    struct dirent *e;
    while (go_on && (e = readdir(dir)))
    {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
            continue;
        const bool is_dir = dir_get_info(dir, e).attribute & ATTR_DIRECTORY;
        if ((size_t)snprintf(path + len, MAX_PATH - len, "/%s", e->d_name)
            >= MAX_PATH - len)
        {
            path[len] = '\0';
            continue;
        }
        if (is_dir && depth < 8)
            go_on = walk(path, strlen(path), depth + 1, each, root, data);
        if (go_on)
            go_on = each(path, root, is_dir, data);
        path[len] = '\0';
    }
    closedir(dir);
    return go_on;
}

static bool synced_in(const char *path, size_t root, bool dir, void *data)
{
    (void)root;
    /* by the list, and by its mark, if the list is gone */
    *(bool *)data = ip_is_synced(path)
                    || (!dir && is_playlist_name(path) && itunesdb_own_playlist(path));
    return !*(bool *)data;
}

bool ip_folder_editable(const char *path)
{
    if (!path || !path[0] || ip_is_synced(path))
        return false;
    char p[MAX_PATH];
    strmemccpy(p, path, sizeof(p));
    bool synced = false;
    walk(p, strlen(p), 0, synced_in, 0, &synced);
    return !synced;
}

/* the catalogue's top folder, without a separator at its end */
static bool top_folder(char *root, size_t size)
{
    if (!catalog_directory_name(root, size))
        return false;
    size_t n = strlen(root);
    while (n > 1 && root[n - 1] == '/')
        root[--n] = '\0';
    return true;
}

/* A name in the folder of path not taken by a playlist or folder: path's
   own with " 2", " 3"... after it, before its extension if it's a file's */
static bool spare_name(char *path, size_t size, bool dir)
{
    char stem[MAX_PATH], ext[8] = "";
    strmemccpy(stem, path, sizeof(stem));
    char *dot = dir ? NULL : strrchr(stem, '.');
    if (dot && dot > strrchr(stem, '/'))
    {
        strmemccpy(ext, dot, sizeof(ext));
        *dot = '\0';
    }
    for (int n = 2; n < 1000; n++)
    {
        char name[MAX_PATH + 16];
        if ((size_t)snprintf(path, size, "%s %d%s", stem, n, ext) >= size)
            break;
        snprintf(name, sizeof(name), "%s %d", stem, n);
        if (dir_exists(name))
            continue;
        snprintf(name, sizeof(name), "%s %d.m3u8", stem, n);
        if (file_exists(name))
            continue;
        snprintf(name, sizeof(name), "%s %d.m3u", stem, n);
        if (!file_exists(name))
            return true;
    }
    strmemccpy(path, stem, size);
    strlcat(path, ext, size);
    return false;
}

void ip_own_place(char *path, size_t size)
{
    char root[MAX_PATH], p[MAX_PATH];
    if (!top_folder(root, sizeof(root)))
        return;
    /* from its folder up to the top, none of the computer's */
    const uint64_t top = itunesdb_path_hash(root);
    strmemccpy(p, path, sizeof(p));
    bool own = false;
    for (char *end = strrchr(p, '/'); end; end = strrchr(p, '/'))
    {
        if (end == p)
        {
            own = !root[1]; /* the top is the disk's */
            break;
        }
        *end = '\0';
        if (itunesdb_path_hash(p) == top)
        {
            own = true;
            break;
        }
        if (ip_is_synced(p))
            break;
    }
    const char *base = strrchr(path, '/');
    if (!own && base)
    {
        snprintf(p, sizeof(p), "%s%s", root, base);
        strmemccpy(path, p, size);
    }
    /* not over one the computer synced, which the next sync writes again */
    if (file_exists(path) && (ip_is_synced(path) || itunesdb_own_playlist(path)))
        spare_name(path, size, false);
}

/* The folder a name is typed for, its name as it is if renamed, and whether
   it's of a folder: taken by a playlist or folder of that name there */
static struct {
    char dir[MAX_PATH];
    char was[MAX_PATH];
} naming;

static bool name_taken(const char *name)
{
    if (naming.was[0] && !strcasecmp(name, naming.was))
        return false;
    char path[2 * MAX_PATH + 8];
    snprintf(path, sizeof(path), "%s/%s", naming.dir, name);
    if (dir_exists(path))
        return true;
    snprintf(path, sizeof(path), "%s/%s.m3u8", naming.dir, name);
    if (file_exists(path))
        return true;
    snprintf(path, sizeof(path), "%s/%s.m3u", naming.dir, name);
    return file_exists(path);
}

/* the room a name has in dir, for a playlist's file with its extension */
static size_t name_room(const char *dir)
{
    const size_t used = strlen(dir) + 1 + sizeof(".m3u8");
    return used < MAX_PATH ? MAX_PATH - used : 0;
}

/* a name typed for something in dir: 1, 0 if given up, -1 for USB */
static int ask_name(const char *title, const char *dir, const char *was,
                    char *name, size_t size)
{
    strmemccpy(naming.dir, dir[0] ? dir : "/", sizeof(naming.dir));
    if (!strcmp(naming.dir, "/"))
        naming.dir[0] = '\0';
    strmemccpy(naming.was, was ? was : "", sizeof(naming.was));
    strmemccpy(name, naming.was, size);
    return music_search_name(title, name, size, name_room(dir), name_taken);
}

/* a new playlist, its name asked with suggested in it, if any */
static int new_playlist(const char *dir, const char *suggested, char *made,
                        size_t size)
{
    char name[MAX_PATH];
    const int ret = ask_name(str(LANG_NEW_PLAYLIST), dir, suggested, name,
                             sizeof(name));
    if (ret <= 0)
        return ret;
    snprintf(made, size, "%s/%s.m3u8", naming.dir, name);
    const int fd = open(made, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0)
        return 0;
    const bool ok = write(fd, "#EXTM3U\n", 8) == 8;
    if (close(fd) < 0 || !ok)
    {
        remove(made);
        return 0;
    }
    /* its index, of no songs yet, which songs added go on from, and its row
       in Playlists */
    lp_index_new(made);
    return 1;
}

int ip_new_playlist(const char *dir, char *made, size_t size)
{
    return new_playlist(dir, NULL, made, size);
}

int ip_new_playlist_named(const char *suggested, char *made, size_t size)
{
    char dir[MAX_PATH];
    if (!top_folder(dir, sizeof(dir)))
        return 0;
    /* a name not taken there, or it'd be the playlist's of that name */
    char name[MAX_PATH], path[2 * MAX_PATH + 8];
    strmemccpy(name, suggested, sizeof(name));
    for (int n = 2; n < 100; n++)
    {
        snprintf(path, sizeof(path), "%s/%s.m3u8", dir, name);
        if (!file_exists(path))
            break;
        snprintf(name, sizeof(name), "%s %d", suggested, n);
    }
    return new_playlist(dir, name, made, size);
}

int ip_new_folder(const char *dir, char *made, size_t size)
{
    char name[MAX_PATH];
    const int ret = ask_name(str(LANG_NEW_FOLDER), dir, NULL, name,
                             sizeof(name));
    if (ret <= 0)
        return ret;
    snprintf(made, size, "%s/%s", naming.dir, name);
    return mkdir(made) == 0 ? 1 : 0;
}

/* A folder renamed or moved: the index of each playlist in it with it */
struct moving {
    const char *from;
    size_t from_len;
};

static bool index_moved(const char *path, size_t root, bool dir, void *data)
{
    const struct moving *m = data;
    if (!dir && is_playlist_name(path))
    {
        char old[MAX_PATH];
        snprintf(old, sizeof(old), "%.*s%s", (int)m->from_len, m->from,
                 path + root);
        lp_index_moved(old, path);
    }
    return true;
}

/* the move of a playlist or folder, done: what goes with it */
static void moved(const char *from, const char *to, bool dir)
{
    if (dir)
    {
        char p[MAX_PATH];
        strmemccpy(p, to, sizeof(p));
        struct moving m = { from, strlen(from) };
        walk(p, strlen(p), 0, index_moved, strlen(to), &m);
    }
    else
        lp_index_moved(from, to);
    lp_source_moved(from, to);
    catalog_playlist_moved(from, to);
}

int ip_rename(const char *path, char *renamed, size_t size)
{
    char dir[MAX_PATH], was[MAX_PATH], name[MAX_PATH];
    const bool is_dir = dir_exists(path);
    strmemccpy(dir, path, sizeof(dir));
    char *base = strrchr(dir, '/');
    if (!base)
        return 0;
    *base++ = '\0';
    strmemccpy(was, base, sizeof(was));
    const char *ext = is_dir ? NULL : strrchr(was, '.');
    char ext_kept[8] = "";
    if (ext)
    {
        strmemccpy(ext_kept, ext, sizeof(ext_kept));
        was[ext - was] = '\0';
    }
    const int ret = ask_name(str(LANG_RENAME), dir, was, name, sizeof(name));
    if (ret <= 0 || !strcmp(name, was))
        return ret < 0 ? ret : 0;
    /* its extension as it was */
    snprintf(renamed, size, "%s/%s%s", naming.dir, name, is_dir ? "" : ext_kept);
    if (rename(path, renamed) < 0)
        return 0;
    moved(path, renamed, is_dir);
    return 1;
}

int ip_move(const char *path, const char *to_dir, char *moved_to, size_t size)
{
    const char *base = strrchr(path, '/');
    if (!base)
        return 0;
    if ((size_t)snprintf(moved_to, size, "%s%s", to_dir, base) >= size)
        return 0;
    if (!strcasecmp(moved_to, path))
        return 0;
    if (file_exists(moved_to) || dir_exists(moved_to))
    {
        splash(HZ, ID2P(LANG_NAME_TAKEN));
        return 0;
    }
    const bool is_dir = dir_exists(path);
    if (rename(path, moved_to) < 0)
        return 0;
    moved(path, moved_to, is_dir);
    return 1;
}

static bool count_playlists(const char *path, size_t root, bool dir, void *data)
{
    (void)root;
    if (!dir && is_playlist_name(path))
        (*(int *)data)++;
    return true;
}

/* each playlist, a Mac's ._ file and folder left empty: the others stay,
   and with them their folder */
static bool remove_each(const char *path, size_t root, bool dir, void *data)
{
    (void)root; (void)data;
    const char *base = strrchr(path, '/');
    if (dir)
        rmdir(path);
    else if ((is_playlist_name(path) && !itunesdb_own_playlist(path))
             || (base && !strncmp(base + 1, "._", 2)))
    {
        if (remove(path) == 0)
        {
            lp_index_forget(path);
            lp_source_moved(path, NULL);
        }
    }
    return true;
}

int ip_delete(const char *path, const char *title)
{
    const bool is_dir = dir_exists(path);
    int count = 0;
    char p[MAX_PATH];
    if (is_dir)
    {
        strmemccpy(p, path, sizeof(p));
        walk(p, strlen(p), 0, count_playlists, 0, &count);
    }
    /* as Clear Playlist asks, Cancel first */
    char what[128];
    if (count > 0)
        snprintf(what, sizeof(what), str(LANG_DELETE_FOLDER_WITH), count);
    else
        strmemccpy(what, str(LANG_DELETE), sizeof(what));
    const struct opt_items items[] = {
        { (const unsigned char *)what, -1 }, { STR(LANG_CANCEL_0) },
    };
    int choice = 1;
    if (set_option(title, &choice, RB_INT, items, ARRAYLEN(items), NULL))
        return -1;
    if (choice != 0)
        return 0;
    if (is_dir)
    {
        strmemccpy(p, path, sizeof(p));
        walk(p, strlen(p), 0, remove_each, 0, NULL);
        rmdir(path);
    }
    else if (remove(path) == 0)
    {
        lp_index_forget(path);
        lp_source_moved(path, NULL);
    }
    return 1;
}

/* An own playlist or folder found in a folder from Music, to the top: by
   its name, or "Name 2" and so on if that's taken there. A playlist's
   bookmark beside it goes with it, and a Mac's ._ file of it goes */
static bool gather_one(const char *path, const char *top, bool dir)
{
    const char *base = strrchr(path, '/');
    /* off the main thread's stack, under the indexes' moves: this isn't
       entered again while it runs, nor elsewhere than at Updating Library */
    static char to[MAX_PATH], a[MAX_PATH + 8], b[MAX_PATH + 8];
    if (!base || (size_t)snprintf(to, sizeof(to), "%s%s", top, base) >= sizeof(to))
        return false;
    strmemccpy(a, to, sizeof(a));
    char *dot = dir ? NULL : strrchr(a, '.');
    if (dot && dot > strrchr(a, '/'))
        *dot = '\0';
    bool taken = dir_exists(a);
    if ((size_t)snprintf(b, sizeof(b), "%s.m3u8", a) < sizeof(b))
        taken |= file_exists(b);
    if ((size_t)snprintf(b, sizeof(b), "%s.m3u", a) < sizeof(b))
        taken |= file_exists(b);
    if (taken && !spare_name(to, sizeof(to), dir))
        return false;
    if (rename(path, to) < 0)
        return false;
    moved(path, to, dir);
    if (!dir && (size_t)snprintf(a, sizeof(a), "%s.bmark", path) < sizeof(a)
        && (size_t)snprintf(b, sizeof(b), "%s.bmark", to) < sizeof(b)
        && file_exists(a))
        rename(a, b);
    if ((size_t)snprintf(a, sizeof(a), "%.*s/._%s", (int)(base - path), path,
                         base + 1) < sizeof(a))
        remove(a);
    return true;
}

/* the iPod's own folder or one in it, as "//iPod_Control" with the disk's
   top as the catalogue too: nothing is moved out of it */
static bool in_ipod_control(const char *path)
{
    while (path[0] == '/' && path[1] == '/')
        path++;
    const size_t n = sizeof(IPOD_CONTROL) - 1;
    return !strncasecmp(path, IPOD_CONTROL, n)
           && (path[n] == '\0' || path[n] == '/');
}

static bool own_playlist_in(const char *path, size_t root, bool dir, void *data)
{
    (void)root;
    *(bool *)data = !dir && is_playlist_name(path) && !ip_is_synced(path)
                    && !itunesdb_own_playlist(path);
    return !*(bool *)data;
}

/* one of the iPod's own playlists in a folder, or in one in it */
static bool holds_own_playlist(const char *path)
{
    char p[MAX_PATH];
    strmemccpy(p, path, sizeof(p));
    bool own = false;
    walk(p, strlen(p), 0, own_playlist_in, 0, &own);
    return own;
}

/* The own ones in a folder from Music, or in an own folder in one that holds
   some of the import's: each own folder with none of the import's in it and
   one of the iPod's playlists at least moved whole, each own playlist on its
   own, and those other folders gone through the same way. Not a folder that
   holds a file of any other kind, in it or deeper (itunesdb_holds_foreign()):
   it is neither moved nor gone into, so that the songs' folders of one an
   older firmware took for the import's stay where they are, and the user's
   playlists beside songs, whose entries may be by their place, stay with
   them. Nor anything of the iPod's own folder. */
static void gather_from(char *path, size_t len, int depth, const char *top)
{
    if (in_ipod_control(path) || itunesdb_holds_foreign(path))
        return;
    /* one at a time, the folder read again after each: none skipped as the
       entries move; none tried twice, as one that didn't move stops it */
    for (int moves = 0; moves < 1000; moves++)
    {
        DIR *dir = opendir(path);
        if (!dir)
            return;
        bool found = false, is_dir = false;
        struct dirent *e;
        while (!found && (e = readdir(dir)))
        {
            if (e->d_name[0] == '.')
                continue;
            is_dir = dir_get_info(dir, e).attribute & ATTR_DIRECTORY;
            if ((size_t)snprintf(path + len, MAX_PATH - len, "/%s", e->d_name)
                >= MAX_PATH - len)
                continue;
            if (is_dir)
                found = !ip_is_synced(path) && ip_folder_editable(path)
                        && !itunesdb_holds_foreign(path)
                        && holds_own_playlist(path);
            else
                found = is_playlist_name(path) && !ip_is_synced(path)
                        && !itunesdb_own_playlist(path);
            if (!found)
                path[len] = '\0';
        }
        closedir(dir);
        if (!found || !gather_one(path, top, is_dir))
            break;
        path[len] = '\0';
    }
    path[len] = '\0';
    if (depth >= 8)
        return;
    DIR *dir = opendir(path);
    if (!dir)
        return;
    struct dirent *e;
    while ((e = readdir(dir)))
    {
        if (e->d_name[0] == '.'
            || !(dir_get_info(dir, e).attribute & ATTR_DIRECTORY)
            || (size_t)snprintf(path + len, MAX_PATH - len, "/%s", e->d_name)
               >= MAX_PATH - len)
            continue;
        /* the import's own are gone through by their lines in its list */
        if (!ip_is_synced(path))
            gather_from(path, strlen(path), depth + 1, top);
        path[len] = '\0';
    }
    closedir(dir);
    path[len] = '\0';
}

void ip_gather_own(void)
{
    /* off the main thread's stack, as gather_one()'s */
    static char top[MAX_PATH], line[MAX_PATH + 64];
    if (synced_count == 0 || !top_folder(top, sizeof(top)))
        return;
    int fd = open(ITUNESDB_PLAYLISTS_LIST, O_RDONLY);
    if (fd < 0)
        return;
    const size_t top_len = strlen(top);
    while (read_line(fd, line, sizeof(line)) > 0)
    {
        /* a folder the import made below the top, as Playlists' folder is
           now: not the top itself, if it was set to one of them, whose own
           would be moved into it again and again, nor one of another */
        if (strncmp(line, "dir /", 5))
            continue;
        const size_t len = strlen(line + 4);
        if (len >= MAX_PATH || (top_len > 1
            && (len <= top_len + 1 || strncasecmp(line + 4, top, top_len)
                || line[4 + top_len] != '/')))
            continue;
        /* the line's folder gone through in the line's own room */
        memmove(line, line + 4, len + 1);
        gather_from(line, len, 0, top);
    }
    close(fd);
}

static long size_of(const char *file)
{
    const int fd = open(file, O_RDONLY);
    if (fd < 0)
        return 0;
    const long size = ffilesize(fd);
    close(fd);
    return size;
}

/* not one of the import's, whatever the list of them says */
static bool can_add_to(const char *target)
{
    return !strcasecmp(target, OTG_FILE) || !itunesdb_own_playlist(target);
}

bool ip_add_file(const char *target, const char *path)
{
    if (!can_add_to(target))
        return false;
    const long before = size_of(target);
    if (!playlist_file_append(target, path))
        return false;
    lp_index_appended(target, before);
    return true;
}

bool ip_add_playlist(const char *target, const char *playlist)
{
    if (!can_add_to(target))
        return false;
    const long before = size_of(target);
    if (!playlist_file_append_playlist(target, playlist))
        return false;
    lp_index_appended(target, before);
    return true;
}

bool ip_add_selection(const char *target)
{
    if (!can_add_to(target))
        return false;
    const long before = size_of(target);
    if (!playlist_file_append_selection(target))
        return false;
    lp_index_appended(target, before);
    return true;
}

/* the iPod's own playlists and folders, of the catalogue picked from: those
   of Unsynced, none synced from the computer, which the next sync
   writes again */
static bool own_only(char *name, int attr, struct tree_context *tc)
{
    const char *ext = strrchr(name, '.');
    if (!(attr & ATTR_DIRECTORY) && ext && !strcasecmp(ext, ".m3u"))
        return false;
    char path[MAX_PATH];
    ft_assemble_path(path, sizeof(path), tc->currdir, name);
    return !ip_is_synced(path);
}

int ip_pick_playlist(char *picked, size_t size)
{
    char root[MAX_PATH];
    if (!catalog_directory_name(root, sizeof(root)))
        return 0;
    picked[0] = '\0';
    struct browse_context browse = {
        .dirfilter = SHOW_M3U,
        .flags = BROWSE_SELECTONLY | BROWSE_NO_CONTEXT_MENU | BROWSE_PICK_PLAYLIST,
        .callback_show_item = own_only,
        .title = str(LANG_PLAYLISTS),
        .icon = Icon_Playlist,
        .root = root,
        .buf = picked,
        .bufsize = size,
    };
    if (rockbox_browse(&browse) == GO_TO_ROOT)
        return -1;
    return (browse.flags & BROWSE_SELECTED) && picked[0] ? 1 : 0;
}
