/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * Copyright (C) 2007 Jonathan Gordon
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

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>
#include "config.h"
#include "string.h"
#include "lang.h"
#include "action.h"
#include "settings.h"
#include "night_mode.h"
#include "power.h"
#include "powermgmt.h"
#include "menu.h"
#include "photos_panel.h"
#include "misc.h"
#include "playback.h"
#include "exported_menus.h"
#include "scrobbler.h"
#include "tree.h"
#include "storage.h"
#ifdef HAVE_RECORDING
#include "recording.h"
#endif
#include "yesno.h"
#include "keyboard.h"
#include "screens.h"
#include "plugin.h"
#include "talk.h"
#include "splash.h"
#include "debug_menu.h"
#include "version.h"
#include "time.h"
#include "wps.h"
#include "skin_buffer.h"
#include "disk.h"
#include "tagcache.h"
#include "itunesdb.h"
#include "synced_covers.h"
#include "root_menu.h"
#include "gui/skin_engine/menu_cover.h"
#include "gcc_extensions.h"
#include "viewport.h"
#include "core_alloc.h"
#include "file.h"
#include "about_screen.h"

static const struct browse_folder_info config = {ROCKBOX_DIR, SHOW_CFG};
static int show_info(void);
/***********************************/
/*    MANAGE SETTINGS MENU        */

/* As on a stock iPod: a list to reset or not, on Cancel at first, and then the
   language to have, which a reset keeps until another is chosen */
static int reset_settings(void)
{
    static const struct opt_items items[] = {
        { STR(LANG_RESET) }, { STR(LANG_CANCEL_0) },
    };
    int choice = 1;
    if (set_option(str(LANG_RESET), &choice, RB_INT, items, ARRAYLEN(items), NULL))
        return 1;
    if (choice != 0)
        return 0;

    char lang[sizeof(global_settings.lang_file)];
    strmemccpy(lang, global_settings.lang_file, sizeof(lang));
    settings_reset();
    strmemccpy(global_settings.lang_file, lang, sizeof(global_settings.lang_file));
    /* as after a config is loaded: the default theme's names, and its tone
       or none, in place of those of the theme left */
    night_mode_boot();
    settings_save();
    /* the fonts too taken with the music stopped: under music each would
       start the track again */
    audio_reload_begin();
    settings_apply(true);
    settings_apply_skins();
    audio_reload_end();
    language_screen();
    return 0;
}
static int write_settings_file(void* param)
{
    return settings_save_config((intptr_t)param);
}

MENUITEM_FUNCTION_W_PARAM(browse_configs, 0, ID2P(LANG_CUSTOM_CFG),
                          browse_folder, (void*)&config, NULL, Icon_NOICON);
MENUITEM_FUNCTION_W_PARAM(save_settings_item, 0, ID2P(LANG_SAVE_SETTINGS),
                          write_settings_file, (void*)SETTINGS_SAVE_ALL,
                          NULL, Icon_NOICON);
MENUITEM_FUNCTION_W_PARAM(save_theme_item, 0, ID2P(LANG_SAVE_THEME),
                          write_settings_file, (void*)SETTINGS_SAVE_THEME,
                          NULL, Icon_NOICON);
MENUITEM_FUNCTION_W_PARAM(save_sound_item, 0, ID2P(LANG_SAVE_SOUND),
                          write_settings_file, (void*)SETTINGS_SAVE_SOUND,
                          NULL, Icon_NOICON);
MENUITEM_FUNCTION(reset_settings_item, 0, ID2P(LANG_RESET),
                  reset_settings, NULL, Icon_NOICON);

/* Turn Off: at once, with no question, the way a Play held past the sleep
   powers off (clean_shutdown()): all saved, the place too. On a charger, USB's
   too, where the iPod can't power off (clean_shutdown() skips it there), the
   sleep a held Play gives there instead */
static int turn_off(void)
{
#if CONFIG_CHARGING && !defined(HAVE_POWEROFF_WHILE_CHARGING)
    if (charger_inserted())
    {
#ifdef HAVE_IDLE_SLEEP
        sys_sleep();
#else
        charging_splash();
#endif
        return 0;
    }
#endif
    sys_poweroff();
    return 0;
}

/* MENU_EXITAFTERTHISMENU: no ">" on the row, as it acts at once and opens
   nothing (menu.c); Settings has no exit flag of its own, so it stays */
MENUITEM_FUNCTION(turn_off_item, MENU_EXITAFTERTHISMENU, ID2P(LANG_TURN_OFF),
                  turn_off, NULL, Icon_NOICON);

#if defined(HAVE_TAGCACHE) && defined(HAVE_SYNCED_MENU_COVERS)
/* Rebuild Synced Covers: the computer's artwork is set aside, and the next
   sync makes every cover again, with the frames the main menu's cover is
   read from. Pressed again before that sync, it offers the old ones back;
   after a sync that left some out, which wait for the next one, it offers
   to make those here instead. */
#define COVERS_LINES    10
#define COVERS_LINE     128
/* what a song's covers take in all of Finder's sizes, and its part of
   ArtworkDB: frames of 20,000, 80,000 and 153,600 bytes on the Video, of
   6,272, 39,200 and 77,440 on the photo, their sum in thousands counted as
   KB of 1024 */
#ifdef IPOD_COLOR
#define COVERS_KB       123
#else
#define COVERS_KB       254
#endif
#define COVERS_MARGIN   (32 * 1024) /* KB left free past them */

struct covers_text
{
    char text[COVERS_LINES][COVERS_LINE];
    const char *lines[COVERS_LINES];
    int count;
};

/* the text in the lines of the question's screen, by words */
static void covers_text_add(struct covers_text *t, const unsigned char *text)
{
    struct viewport vp;
    viewport_set_defaults(&vp, SCREEN_MAIN);
    const int width = vp.width - 2 * global_settings.list_text_padding - 12;
    while (*text && t->count < COVERS_LINES)
    {
        const int len = text_line_bytes(text, width);
        strmemccpy(t->text[t->count], text, MIN(len + 1, COVERS_LINE));
        t->lines[t->count] = t->text[t->count];
        t->count++;
        text += len;
        while (*text == ' ')
            text++;
    }
}

/* In units of 1000, as the main menu's "49 GB Free", with a tenth under
   100 GB: what is needed rounded up and what is free down, neither shown as
   more room than there is. The comparison is exact: within a tenth of the
   limit the two can read the other way round. */
static void covers_size(char *buf, size_t len, sector_t kib, bool up)
{
    const uint64_t bytes = (uint64_t)kib * 1024;
    const bool gb = bytes >= 1000000000;
    const bool tenths = gb && bytes < 100000000000ull;
    const uint32_t unit = !gb ? 1000000 : tenths ? 100000000 : 1000000000;
    const int n = (bytes + (up ? unit - 1 : 0)) / unit;
    /* the phrase with its number, which then gets its tenth */
    char whole[24], number[16];
    snprintf(whole, sizeof(whole), str(gb ? LANG_ABOUT_GB : LANG_ABOUT_MB),
             tenths ? n / 10 : n);
    snprintf(number, sizeof(number), "%d", n / 10);
    const char *at = tenths ? strstr(whole, number) : NULL;
    if (at)
        snprintf(buf, len, "%.*s%d%s%d%s", (int)(at - whole), whole, n / 10,
                 str(LANG_POINT), n % 10, at + strlen(number));
    else
        strmemccpy(buf, whole, len);
}

/* The questions' screens, their texts gone from the stack before Updating
   Library, which the main thread's 8 KB are for: true for Select.
   waiting: that many covers to make here rather than at the next sync;
   put_back: the old covers back; else the new artwork beside the old, which
   stays until it is there, and false also with no room for it, after saying so. */
static NO_INLINE bool covers_ask(int waiting, bool put_back, bool playing)
{
    struct covers_text t;
    t.count = 0;
    if (waiting > 0)
    {
        char number[24], text[3 * COVERS_LINE];
        format_count_grouped(number, sizeof(number), waiting);
        snprintf(text, sizeof(text),
                 plural_str(waiting, LANG_COVERS_WAITING_ONE,
                            LANG_COVERS_WAITING_FEW, LANG_COVERS_WAITING_MANY),
                 number);
        covers_text_add(&t, (const unsigned char *)text);
        /* "it" for one cover alone: 21 has the singular noun in the
           one-few-many languages, but not the pronoun */
        covers_text_add(&t, str(waiting == 1 ? LANG_COVERS_WAITING_MAKE_ONE
                                             : LANG_COVERS_WAITING_MAKE_MANY));
    }
    else if (put_back)
    {
        covers_text_add(&t, str(LANG_REBUILD_COVERS_RETURN));
        covers_text_add(&t, str(LANG_REBUILD_COVERS_PUT_BACK));
    }
    else
    {
        sector_t size, free;
        volume_size(IF_MV(0,) &size, &free);
        const sector_t needed = (sector_t)itunesdb_art_count() * COVERS_KB
                                + COVERS_MARGIN;
        char needed_text[24], free_text[24], space[COVERS_LINE];
        covers_size(needed_text, sizeof(needed_text), needed, true);
        covers_size(free_text, sizeof(free_text), free, false);
        snprintf(space, sizeof(space), str(LANG_REBUILD_COVERS_SPACE),
                 needed_text, free_text);
        if (free < needed)
        {
            splashf(HZ * 5, "%s\n%s", str(LANG_NOT_ENOUGH_SPACE), space);
            return false;
        }
        covers_text_add(&t, str(LANG_REBUILD_COVERS_ABOUT));
        covers_text_add(&t, space);
    }
    if (playing)
        covers_text_add(&t, str(LANG_REBUILD_COVERS_MUSIC_STOPS));
    const struct text_message message = { t.lines, t.count };
    return gui_syncyesno_run_w_title(str(LANG_REBUILD_COVERS), &message,
                                     NULL, NULL) == YESNO_YES;
}

/* The covers a sync after Rebuild Synced Covers left out, which the next
   should bring, made here instead, at once, on Updating Library's screen, as
   the covers of copied songs are: Menu leaves the rest to the next one */
static void covers_make_waiting(int waiting, bool playing)
{
    if (!covers_ask(waiting, false, playing))
        return;
    /* the making takes memory */
    if (playing)
        audio_stop();
    if (!tagcache_covers_can_change())
    {
        splash(HZ * 3, ID2P(LANG_TAGCACHE_BUSY));
        return;
    }
    itunesdb_covers_wait_end();
    show_library_update();
    /* the cover of the song to resume, if it's made now */
    menu_cover_resume_look();
}

static int rebuild_covers(void)
{
    const bool playing = audio_status() != 0;
    const bool put_back = synced_covers_waiting();
    /* an import still under way behind the menus, as one USB cut short:
       the covers' index couldn't be made for the change */
    if (!tagcache_covers_can_change())
    {
        splash(HZ * 3, ID2P(LANG_TAGCACHE_BUSY));
        return 0;
    }
    /* the covers a sync since left out, still to come */
    const int waiting = put_back ? 0 : itunesdb_covers_waiting();
    if (waiting > 0)
    {
        covers_make_waiting(waiting, playing);
        return 0;
    }
    enum synced_covers_description described = DESCRIPTION_READY;
    if (!put_back)
    {
        /* it takes memory: under music after the question, which stops it */
        if (!playing)
            described = synced_covers_describe();
        if (described == DESCRIPTION_UNKNOWN)
        {
            splash(HZ * 3, ID2P(LANG_REBUILD_COVERS_CANNOT));
            return 0;
        }
        /* none to set aside: the next sync makes them as it is */
        if (!synced_covers_present())
        {
            splash(HZ * 3, ID2P(LANG_REBUILD_COVERS_NEXT_SYNC));
            return 0;
        }
    }
    if (!covers_ask(0, put_back, playing))
        return 0;
    if (playing)
    {
        audio_stop();
        if (!put_back)
            described = synced_covers_describe();
    }
    /* the import is taken before the folder is renamed: none other starts
       between, and the index is never left for artwork that moved */
    bool moved = false;
    const bool taken = described != DESCRIPTION_UNKNOWN
                       && tagcache_covers_changing();
    if (taken)
    {
        moved = put_back ? synced_covers_put_back() : synced_covers_set_aside();
        /* the covers' index for the artwork as it is now */
        tagcache_covers_changed(moved);
    }
    if (moved)
    {
        show_library_update();
        /* USB, come before the pass could be made, cut the screen short:
           the pass is made after it, and is waited for here too */
        int done, total;
        if (tagcache_get_import(&done, &total) != TAGCACHE_IMPORT_NONE)
            show_library_update();
        /* the cover of the song to resume, by the artwork as it is now */
        menu_cover_resume_look();
    }
    if (put_back ? !moved : moved)
        splash(HZ * 3, ID2P(LANG_REBUILD_COVERS_NEXT_SYNC));
    else if (!put_back)
        splash(HZ * 3, taken || described == DESCRIPTION_UNKNOWN ?
               ID2P(LANG_REBUILD_COVERS_CANNOT) : ID2P(LANG_TAGCACHE_BUSY));
    return 0;
}

MENUITEM_FUNCTION(rebuild_covers_item, 0, ID2P(LANG_REBUILD_COVERS),
                  rebuild_covers, NULL, Icon_NOICON);
#endif

MAKE_MENU(manage_settings, ID2P(LANG_MANAGE_MENU), NULL, Icon_Config,
          &browse_configs, &reset_settings_item,
          &save_settings_item, &save_sound_item, &save_theme_item);
/*    MANAGE SETTINGS MENU        */
/**********************************/

/***********************************/
/*      INFO MENU                  */

static int show_credits(void)
{
    if (plugin_load(VIEWERS_DIR "/credits.rock", NULL) != PLUGIN_OK)
        show_info();
    return 0;
}

/* The notice first, then the licences as the package has them */
static int show_legal(void)
{
    static const char notice[] =
        "RockWheel is built on Rockbox, free software under the GNU General Public "
        "License, version 2 or later, by the Rockbox contributors.\n\n"
        "Theme: modified/derived from iClassic Square theme for iPod Video "
        "(CC-BY-SA 3.0) by Humberto Santana, with elements from the iLike theme by "
        "Alan Brito and H. Pearce.\n\n"
        "Font: Inter, under the SIL Open Font License.\n\n"
        "Apple, iPod, iTunes and Finder are trademarks of Apple Inc. RockWheel has "
        "nothing to do with Apple.\n\n";
    static const char * const files[] =
        { ROCKBOX_DIR "/docs/COPYING.txt", ROCKBOX_DIR "/docs/LICENSES.txt" };

    size_t size = sizeof(notice);
    for (size_t i = 0; i < ARRAYLEN(files); i++)
    {
        const int fd = open(files[i], O_RDONLY);
        if (fd >= 0)
        {
            size += lseek(fd, 0, SEEK_END) + 2;
            close(fd);
        }
    }

    const int handle = core_alloc(size);
    if (handle <= 0)
    {
        splash(HZ, ID2P(LANG_FAILED));
        return 0;
    }
    core_pin(handle);
    char *text = core_get_data(handle);
    size_t length = strlcpy(text, notice, size);
    for (size_t i = 0; i < ARRAYLEN(files); i++)
    {
        const int fd = open(files[i], O_RDONLY);
        if (fd < 0)
            continue;
        const ssize_t got = read(fd, text + length, size - length - 3);
        close(fd);
        if (got > 0)
            length += got;
        text[length++] = '\n';
        text[length++] = '\n';
    }
    text[length] = '\0';

    const char *title_and_text[2] = { str(LANG_LEGAL_NOTICES), text };
    plugin_load(VIEWERS_DIR "/view_text.rock", title_and_text);
    core_unpin(handle);
    core_free(handle);
    return 0;
}

#define SIZE_FMT "%s %s"
struct info_data
{
    sector_t size[NUM_VOLUMES];
    sector_t free[NUM_VOLUMES];
    unsigned long name[NUM_VOLUMES];
    bool new_data;
};

enum infoscreenorder
{
    INFO_BATTERY = 0,
    INFO_BUFFER,
#ifdef HAVE_RECORDING
    INFO_REC_DIR_TITLE,
    INFO_REC_DIR,
#endif
    INFO_ROOT_DIR_TITLE,
    INFO_ROOT_DIR,
    INFO_VERSION_TITLE,
    INFO_VERSION,
#if CONFIG_RTC
    INFO_DATE,
    INFO_TIME,
#endif
    INFO_DISK1, /* capacity/free on internal */
    INFO_COUNT
};

/* NOTE:  This code is not quite right for
   (HAVE_MULTIVOLUME && !HAVE_MULTIDRIVE), but there are no
   in-tree matches so.. eh.
*/
static int refresh_data(struct info_data *info)
{
    int i = 0;
#ifdef HAVE_MULTIVOLUME
#ifdef HAVE_MULTIDRIVE
    int max = -1;
    int special = 0;
#endif
    int drive = 0;
    for (i = 0 ; i < NUM_VOLUMES ; i++)
#endif
    {
	volume_size(IF_MV(i,) &info->size[i], &info->free[i]);
#ifdef HAVE_MULTIVOLUME
#ifdef HAVE_MULTIDRIVE
	drive = volume_drive(i);
#endif
	if (drive > 0)
	    info->name[i] = LANG_DISK_NAME_MMC;
	else
#endif
	    info->name[i] = LANG_DISK_NAME_INTERNAL;
#ifdef HAVE_MULTIDRIVE
	if (drive > max) {
	    max = drive;
        } else if (drive < max) {
            if (max == 0) {
                /* Special case, make sure we display a single entry for
                   secondary drive too */
                special = 1;
            }
#endif
#if defined(HAVE_MULTIVOLUME) && (defined(HAVE_HOTSWAP) || defined(HAVE_DIRCACHE) || defined(HAVE_BOOTDATA)) // Is this #ifdef necessary?
            if (volume_partition(i) == -1)
#endif
	    {
#ifdef HAVE_MULTIDRIVE
                if (special)
                    info->name[i] = LANG_DISK_NAME_MMC;
                else
#endif
                    info->name[i] = 0;
#ifdef HAVE_MULTIVOLUME
                break; /* ie stop when we run out of valid partitions */
#endif
            }
#ifdef HAVE_MULTIDRIVE
        }
#endif
    }

    info->new_data = false;
    return i;
}

static int info_speak_item(int selected_item, void * data)
{
    struct info_data *info = (struct info_data*)data;

#if CONFIG_RTC
    struct tm *tm;
#endif
    int i;

    if (info->new_data)
        refresh_data(info);

    switch (selected_item)
    {
        case INFO_VERSION: /* version */
            talk_id(LANG_VERSION, false);
            talk_spell(rbversion, true);
        case INFO_VERSION_TITLE:  /*fallthrough*/
            break;

#if CONFIG_RTC
        case INFO_TIME:
            talk_id(LANG_CURRENT_TIME, false);
            /* fallthrough */
        case INFO_DATE:
            tm = get_time();

            if (!valid_time(tm))
            {
                talk_id(LANG_UNKNOWN, true);
                break;
            }
            if (selected_item == INFO_DATE)
                talk_date(tm, true);
            else
                talk_time(tm, true);

            break;
#endif

#ifdef HAVE_RECORDING
        case INFO_REC_DIR:
            talk_id(LANG_REC_DIR, false);
            if (global_settings.rec_directory[0])
            {
                talk_fullpath(global_settings.rec_directory, true);
            }
        case INFO_REC_DIR_TITLE:  /*fallthrough*/
            break;
#endif
        case INFO_ROOT_DIR:
            talk_id(LANG_DISPLAY_FULL_PATH, false);
            talk_fullpath(root_realpath(), true);
        case INFO_ROOT_DIR_TITLE: /*fallthrough*/
            break;
        case INFO_BUFFER: /* buffer */
        {
            talk_id(LANG_BUFFER_STAT, false);
            long kib = audio_buffer_size() >> 10; /* to KiB */
            output_dyn_value(NULL, 0, kib, kibyte_units, 3, true);
            break;
        }
        case INFO_BATTERY: /* battery */
#if CONFIG_CHARGING == CHARGING_SIMPLE
            /* Only know if plugged */
            if (charger_inserted())
            {
                talk_id(LANG_BATTERY_CHARGE, true);
                if (battery_level() >= 0)
                    talk_value(battery_level(), UNIT_PERCENT, true);
            }
            else
#elif CONFIG_CHARGING >= CHARGING_MONITOR
            /* Go by what power management reports */
            if (charging_state())
            {
                talk_id(LANG_BATTERY_CHARGE, true);
                if (battery_level() >= 0)
                    talk_value(battery_level(), UNIT_PERCENT, true);
            }
            else
#endif /* CONFIG_CHARGING = */
            if (battery_level() >= 0)
            {
                int time_left = battery_time();
                talk_id(LANG_BATTERY_TIME, false);
                talk_value(battery_level(), UNIT_PERCENT, true);
                if (time_left >= 0)
                    talk_value(time_left * 60, UNIT_TIME, true);
            }
            else talk_id(VOICE_BLANK, false);
            break;
        case INFO_DISK1: /* disk 1 */
        default:
            i = selected_item - INFO_DISK1;
            if (info->size[i]) {
                talk_ids(false, info->name[i], LANG_DISK_FREE_INFO);
                output_dyn_value(NULL, 0, info->free[i], kibyte_units, 3, true);
                talk_id(LANG_DISK_SIZE_INFO, true);
                output_dyn_value(NULL, 0, info->size[i], kibyte_units, 3, true);
#ifdef HAVE_MULTIVOLUME
            } else if (info->name[i]) {
                talk_ids(true, info->name[i], LANG_NOT_PRESENT);
#endif
            }
            break;
    }
    return 0;
}

static int info_action_callback(int action, struct gui_synclist *lists)
{
    struct info_data *info = (struct info_data *)lists->data;
    if (info->new_data)
        refresh_data(info);

    char s1[32];
    char s2[32];
#if CONFIG_RTC
    struct tm *tm;
#endif
    if (action == ACTION_STD_CANCEL)
    {
        return action;
    }
    else if (action == ACTION_STD_OK
#ifdef HAVE_HOTSWAP
        || action == SYS_FS_CHANGED
#endif
        )
    {
        action = ACTION_REDRAW;
        info->new_data = true;
        splash(0, ID2P(LANG_SCANNING_DISK));
#if (CONFIG_PLATFORM & PLATFORM_NATIVE)
        for (int i = 0; i < NUM_VOLUMES; i++)
            volume_recalc_free(IF_MV(i));
#endif
        gui_synclist_speak_item(lists);
    }
#if CONFIG_RTC
    else if (action == ACTION_NONE)
    {
        static int last_redraw = 0;
        if (TIME_AFTER(current_tick, last_redraw + HZ*5))
        {
            last_redraw = current_tick;
        }
        else
            return action;
    }
#endif
/* Note: these need to be in the same order as enum infoscreenorder */
    simplelist_reset_lines();
/* INFO_BATTERY */
#if CONFIG_CHARGING == CHARGING_SIMPLE
    /* Only know if plugged */
    if (charger_inserted())
        simplelist_setline(str(LANG_BATTERY_CHARGE));
    else
#elif CONFIG_CHARGING >= CHARGING_MONITOR
    /* Go by what power management reports */
    if (charging_state())
        simplelist_setline(str(LANG_BATTERY_CHARGE));
    else
#endif /* CONFIG_CHARGING = */
    if (battery_level() >= 0)
        simplelist_addline(str(LANG_BATTERY_TIME),
        battery_level(), battery_time() / 60, battery_time() % 60);
    else
        simplelist_setline("Battery n/a"); /* translating worth it? */

/* INFO_BUFFER */
    long kib = audio_buffer_size() >> 10; /* to KiB */
    output_dyn_value(s1, sizeof(s1), kib, kibyte_units, 3, true);
    simplelist_addline("%s %s", str(LANG_BUFFER_STAT), s1);

#ifdef HAVE_RECORDING
/* INFO_REC_DIR_TITLE*/
    simplelist_setline(str(LANG_REC_DIR));
/* INFO_REC_DIR */
    simplelist_setline(global_settings.rec_directory);
#endif

/* INFO_ROOT_DIR_TITLE */
    simplelist_setline(str(LANG_DISPLAY_FULL_PATH));
/* INFO_ROOT_DIR */
    simplelist_setline(root_realpath());
/* INFO_VERSION_TITLE */
    simplelist_setline(str(LANG_VERSION));
/* INFO_VERSION */
    simplelist_setline(rbversion);
#if CONFIG_RTC

    tm = get_time();
    if (valid_time(tm))
    {
/* INFO_DATE */
        char date[48];
        format_date_text(date, sizeof(date), DATE_DAY_MONTH_YEAR,
                         tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
        simplelist_addline("%s", date);
/* INFO_TIME */
        simplelist_addline("%02d:%02d:%02d %s",
            global_settings.timeformat == 0 ? tm->tm_hour :
                 ((tm->tm_hour + 11) % 12) + 1,
                 tm->tm_min,
                 tm->tm_sec,
                 global_settings.timeformat == 0 ? "" :
                 tm->tm_hour>11 ? "P" : "A");
    }
    else
    {
/* INFO_DATE */
        simplelist_setline(str(LANG_UNKNOWN));
/* INFO_TIME */
        simplelist_setline("--:--:--");
    }
#endif
/* INFO_DISK, capacity/free on internal */
    for (int i = 0; i < NUM_VOLUMES ; i++) {
        if (info->size[i]) {
            output_dyn_value(s1, sizeof s1, info->free[i], kibyte_units, 3, true);
            output_dyn_value(s2, sizeof s2, info->size[i], kibyte_units, 3, true);
            simplelist_addline("%s %s/%s", str(info->name[i]), s1, s2);
#ifdef HAVE_MULTIVOLUME
        } else if (info->name[i]) {
            simplelist_addline("%s %s", str(info->name[i]),
                str(LANG_NOT_PRESENT));
#endif
        }
    }

    return action;
}

static int show_info(void)
{
    struct info_data data = {.new_data = true };
    struct simplelist_info info;
    refresh_data(&data);
    simplelist_info_init(&info, str(LANG_ROCKBOX_INFO), 0, (void*)&data);
    simplelist_setline(str(LANG_WAIT)); /* set a line so list is not empty on load */
    if(global_settings.talk_menu)
         info.get_talk = info_speak_item;
    info.action_callback = info_action_callback;
    return (simplelist_show_list(&info)) ? 1 : 0;
}


/* What this iPod holds and is, on three cards as a stock 5G's */
static int show_about(void)
{
    return about_screen() ? 1 : 0;
}

MENUITEM_FUNCTION(show_info_item, 0, ID2P(LANG_ABOUT),
                  show_about, NULL, Icon_NOICON);

#if CONFIG_RTC
int time_screen(void* ignored);
MENUITEM_FUNCTION(timedate_item, MENU_FUNC_CHECK_RETVAL, ID2P(LANG_TIME_MENU),
                  time_screen,  NULL, Icon_Menu_setting );
#endif

MENUITEM_FUNCTION(show_credits_item, 0, ID2P(LANG_CREDITS),
                  show_credits, NULL, Icon_NOICON);

MENUITEM_FUNCTION(show_runtime_item, 0, ID2P(LANG_RUNNING_TIME),
                  view_runtime, NULL, Icon_NOICON);

MENUITEM_FUNCTION(debug_menu_item, 0, ID2P(LANG_DEBUG),
                  debug_menu, NULL, Icon_NOICON);

MENUITEM_FUNCTION(show_legal_item, 0, ID2P(LANG_LEGAL_NOTICES),
                  show_legal, NULL, Icon_NOICON);

MAKE_MENU(info_menu, ID2P(LANG_SYSTEM), 0, Icon_System_menu,
          &show_info_item, &show_credits_item,
          &show_runtime_item, &show_legal_item, &debug_menu_item);
/*      INFO MENU                  */
/***********************************/

static int main_menu_config(void)
{
    plugin_load(PLUGIN_APPS_DIR "/main_menu_config.rock", NULL);
    return 0;
}

MENUITEM_FUNCTION(main_menu_config_item, 0, ID2P(LANG_MAIN_MENU),
                  main_menu_config, NULL, Icon_Rockbox);

/***********************************/
/*    MAIN MENU                    */

/* Settings in folders by subject, as an iPod nano 6G has them: all that the
   music sounds like in Sound, all of how it plays in Playback */
MAKE_MENU(settings_sound, ID2P(LANG_SOUND_SETTINGS), NULL, Icon_NOICON,
          &ipod_eq_row, &replaygain_type, &volume_limit, &crossfeed, &balance);

#ifdef HAVE_PITCHCONTROL
/* music's Pitch: its values in a list, the one chosen with Select heard at
   once; Now Playing's menu has it too, in a view of its own (wps.c) */
MENUITEM_SETTING(music_pitch_item, &global_settings.music_pitch, NULL);
/* and with it On its view in Now Playing's Select cycle too */
MENUITEM_SETTING(music_pitch_view_item, &global_settings.music_pitch_view, NULL);
#endif

/* the speeds of podcasts and audiobooks not here: Now Playing's speed view
   sets them, on the episode or book that plays (wps.c) */
MAKE_MENU(settings_playback, ID2P(LANG_PLAYBACK), NULL, Icon_NOICON,
#ifdef HAVE_CROSSFADE
          &crossfade,
#endif
#ifdef HAVE_PITCHCONTROL
          &music_pitch_item, &music_pitch_view_item,
#endif
          &resume_rewind,
#ifdef HAVE_HEADPHONE_DETECTION
          &unplug_mode,
#endif
          &cuesheet, &coverflow_pause_item
#ifdef HAVE_SCROBBLER
          , &lastfm_item
#endif
          );

/* General: the wheel and the buttons, the dark screen's and the sleep's, and
   Search's. Keep Picture right under Wake Screen;
   Battery Capacity right above Turn Off After Sleep, whose Auto goes by it */
#if CONFIG_KEYPAD == IPOD_4G_PAD && !defined(IPOD_MINI)
MENUITEM_SETTING(wheel_sensitivity_item, &global_settings.wheel_sensitivity, NULL);
#endif
#ifdef HAVE_USB_ASK
/* USB, under General: whether a computer gets the disk; its values in a list
   of their own, each with its hint (option_select.c) */
MENUITEM_SETTING(usb_item, &global_settings.usb_mode, NULL);
#endif
#ifdef HAVE_CAR_SETTING
/* Car, under USB: what a car finds on the USB port; its values in a
   list of their own, each with its hint (option_select.c) */
MENUITEM_SETTING(car_item, &global_settings.car_mode, NULL);
#endif
MAKE_MENU(settings_general, ID2P(LANG_GENERAL_SETTINGS), NULL, Icon_NOICON,
#ifdef HAVE_BACKLIGHT
          &wake_screen_item,
#ifdef HAVE_LCD_SLEEP_SETTING
          &keep_picture_item,
#endif
          &return_to_wps_item,
#endif
#ifdef HAVE_IDLE_SLEEP
#if BATTERY_CAPACITY_INC > 0
          &battery_capacity,
#endif
          &sleep_poweroff_item,
#endif
#ifdef HAVE_TAGCACHE
          &smart_search_item,
#endif
#if CONFIG_KEYPAD == IPOD_4G_PAD && !defined(IPOD_MINI)
          &wheel_sensitivity_item,
#endif
          &ipod_keyclick_menu);

/* right under Backlight: on external power, the screen lit all the time */
#if defined(HAVE_BACKLIGHT) && CONFIG_CHARGING
MENUITEM_SETTING(backlight_always_on_charging_item,
                 &global_settings.backlight_always_on_charging, NULL);
#endif
/* Dark on Hold under them: On, Hold puts the light out at once; Off, as on
   a stock iPod, the light keeps its timer under Hold */
#if defined(HAVE_BACKLIGHT) && defined(HAS_BUTTON_HOLD)
MENUITEM_SETTING(dark_on_hold_item,
                 &global_settings.backlight_on_button_hold, NULL);
#endif
/* Display's row beside Brightness */
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
MENUITEM_SETTING(brightness_shortcut_item, &global_settings.brightness_shortcut,
                 NULL);
#endif
/* Night Shift under them, the screen warmer all the time: right above Night
   Mode, whose menu has a Night Shift of its own for the night */
#ifdef HAVE_LCD_TINT
MENUITEM_SETTING(night_shift_item, &global_settings.night_shift, NULL);
#endif

/* About, then sections: the music's settings with the sleep timer, which
   stops it; the screen's; the menus' rows; and the system's at the end:
   General, USB, Car, the clock, the language, Legal, Rebuild Synced
   Covers, Reset and Turn Off.
   A section's name is a bar none selects (MENUITEM_GROUP). 1.2's list had
   grown to four screens with Rockbox's groups, and the iPod classic's order
   kept the EQ, Sound Check and Volume Limit apart. Rockbox's full settings
   menus are not shown. */
MENUITEM_GROUP(settings_group_music, ID2P(LANG_MUSIC));
MENUITEM_GROUP(settings_group_display, ID2P(LANG_DISPLAY));
MENUITEM_GROUP(settings_group_menus, ID2P(LANG_SETTINGS_MENUS));
MENUITEM_GROUP(settings_group_system, ID2P(LANG_SYSTEM));
MAKE_MENU(main_menu_, ID2P(LANG_SETTINGS), NULL,
        Icon_Submenu_Entered,
        &show_info_item,
        &settings_group_music,
        &shuffle_item,
#ifdef HAVE_TAGCACHE
        &albums_in_order_item,
#endif
        &repeat_mode,
#ifdef HAVE_TAGCACHE
        &instant_mix_item,
        &instant_mix_genre_item,
        &daily_mixes_item,
#endif
        &settings_sound, &settings_playback,
#if CONFIG_TUNER
        &radio_region_item, /* with the Radio Remote attached */
#endif
        &sleep_timer_item,
        &settings_group_display,
#ifdef HAVE_BACKLIGHT
        &backlight_timeout,
#if CONFIG_CHARGING
        &backlight_always_on_charging_item,
#endif
#ifdef HAS_BUTTON_HOLD
        &dark_on_hold_item,
#endif
#endif
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
        &brightness_item, &brightness_shortcut_item,
#endif
#ifdef HAVE_LCD_TINT
        &night_shift_item,
#endif
        &night_row, &appearance_menu,
        &settings_group_menus,
#ifdef HAVE_TAGCACHE
        &main_menu_row, &music_menu_row,
#endif
        &wps_menu_row,
        &settings_group_system,
        &settings_general,
#ifdef HAVE_USB_ASK
        &usb_item,
#endif
#ifdef HAVE_CAR_SETTING
        &car_item,
#endif
#if CONFIG_RTC
        &timedate_item,
#endif
        &language_item,
        &show_legal_item,
#if defined(HAVE_TAGCACHE) && defined(HAVE_SYNCED_MENU_COVERS)
        &rebuild_covers_item,
#endif
        &reset_settings_item,
        &turn_off_item,
        );
/*    MAIN MENU                    */
/***********************************/
