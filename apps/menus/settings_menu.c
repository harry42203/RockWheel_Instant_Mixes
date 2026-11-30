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
#include <string.h>
#include "config.h"
#include "lang.h"
#include "action.h"
#include "gui/ui_theme.h"
#include "settings.h"
#include "rbpaths.h"
#include "menu.h"
#include "open_plugin.h"
#include "keyboard.h"
#include "sound_menu.h"
#include "exported_menus.h"
#include "tree.h"
#include "tagtree.h"
#include "root_menu.h"
#include "usb.h"
#include "splash.h"
#include "yesno.h"
#include "talk.h"
#include "powermgmt.h"
#include "playback.h"
#if CONFIG_RTC
#include "screens.h"
#endif
#include "quickscreen.h"
#ifdef HAVE_DIRCACHE
#include "dircache.h"
#endif
#ifndef HAS_BUTTON_HOLD
#include "mask_select.h"
#endif
#if defined(DX50) || defined(DX90)
#include "governor-ibasso.h"
#include "usb-ibasso.h"
#endif
#include "plugin.h"
#include "onplay.h"
#include "misc.h"
#include "language.h"
#include "viewport.h"

#if !defined(SIMULATOR) && !defined(USB_NONE) && (defined(HAVE_USB_ADB) || defined(HAVE_USB_POWER))
#define HAVE_USB_MODE
#endif

#ifndef HAS_BUTTON_HOLD
static int selectivesoftlock_callback(int action,
                                      const struct menu_item_ex *this_item,
                                      struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;

    switch (action)
    {
        case ACTION_STD_MENU:
        case ACTION_STD_CANCEL:
        case ACTION_EXIT_MENUITEM:
            set_selective_softlock_actions(
                            global_settings.bt_selective_softlock_actions,
                            global_settings.bt_selective_softlock_actions_mask);
            action_autosoftlock_init();
            break;
    }

    return action;
}

static int selectivesoftlock_set_mask(void* param)
{
    (void)param;
int mask = global_settings.bt_selective_softlock_actions_mask;
            struct s_mask_items maskitems[]={
                                       {ID2P(LANG_ACTION_VOLUME), SEL_ACTION_VOL},
                                       {ID2P(LANG_ACTION_PLAY),   SEL_ACTION_PLAY},
                                       {ID2P(LANG_ACTION_SEEK),   SEL_ACTION_SEEK},
                                       {ID2P(LANG_ACTION_SKIP),   SEL_ACTION_SKIP},
 #ifdef HAVE_BACKLIGHT
                                       {ID2P(LANG_ACTION_AUTOLOCK_ON),    SEL_ACTION_AUTOLOCK},
                                       {ID2P(LANG_ACTION_ALWAYSAUTOLOCK), SEL_ACTION_ALWAYSAUTOLOCK},
 #endif
 #if defined(HAVE_TOUCHPAD) || defined(HAVE_TOUCHSCREEN)
                                       {ID2P(LANG_ACTION_DISABLE_TOUCH),  SEL_ACTION_NOTOUCH},
 #endif
                                       {ID2P(LANG_ACTION_DISABLE_NOTIFY), SEL_ACTION_NONOTIFY},
                                       {ID2P(LANG_SOFTLOCK_DISABLE_ALL_NOTIFY), SEL_ACTION_ALLNONOTIFY}
                                            };

            mask = mask_select(mask, ID2P(LANG_SOFTLOCK_SELECTIVE)
                               , maskitems,ARRAYLEN(maskitems));

            if (mask == SEL_ACTION_NONE)
                global_settings.bt_selective_softlock_actions = false;
            else if (global_settings.bt_selective_softlock_actions_mask != mask)
                global_settings.bt_selective_softlock_actions = true;

            global_settings.bt_selective_softlock_actions_mask = mask;

    return true;
}

#endif /* !HAS_BUTTON_HOLD */

/***********************************/
/*    TAGCACHE MENU                */
#ifdef HAVE_TAGCACHE

static void tagcache_rebuild_with_splash(void)
{
    tagcache_rebuild();
    splash(HZ*2, ID2P(LANG_TAGCACHE_FORCE_UPDATE_SPLASH));
}

static void tagcache_update_with_splash(void)
{
    tagcache_update();
    splash(HZ*2, ID2P(LANG_TAGCACHE_FORCE_UPDATE_SPLASH));
}

static int dirs_to_scan(void)
{
    if(plugin_load(VIEWERS_DIR"/db_folder_select.rock", NULL) > PLUGIN_OK)
    {
        static const char *lines[] = {ID2P(LANG_TAGCACHE_BUSY),
                                      ID2P(LANG_TAGCACHE_FORCE_UPDATE)};
        static const struct text_message message = {lines, 2};

        if (gui_syncyesno_run(&message, NULL, NULL) == YESNO_YES)
            tagcache_rebuild_with_splash();
    }
    return 0;
}

#ifdef HAVE_TC_RAMCACHE
MENUITEM_SETTING(tagcache_ram, &global_settings.tagcache_ram, NULL);
#endif
MENUITEM_SETTING(tagcache_autoupdate, &global_settings.tagcache_autoupdate, NULL);
MENUITEM_FUNCTION(tc_init, 0, ID2P(LANG_TAGCACHE_FORCE_UPDATE),
                  (int(*)(void))tagcache_rebuild_with_splash, NULL, Icon_NOICON);
MENUITEM_FUNCTION(tc_update, 0, ID2P(LANG_TAGCACHE_UPDATE),
                  (int(*)(void))tagcache_update_with_splash, NULL, Icon_NOICON);
MENUITEM_SETTING(runtimedb, &global_settings.runtimedb, NULL);

MENUITEM_FUNCTION(tc_export, 0, ID2P(LANG_TAGCACHE_EXPORT),
                  tagtree_export,
                  NULL, Icon_NOICON);

MENUITEM_FUNCTION(tc_import, 0, ID2P(LANG_TAGCACHE_IMPORT),
                  tagtree_import,
                  NULL, Icon_NOICON);
MENUITEM_FUNCTION(tc_paths, 0, ID2P(LANG_SELECT_DATABASE_DIRS),
                  dirs_to_scan, NULL, Icon_NOICON);

MAKE_MENU(tagcache_menu, ID2P(LANG_TAGCACHE), 0, Icon_NOICON,
#ifdef HAVE_TC_RAMCACHE
                &tagcache_ram,
#endif
                &tagcache_autoupdate, &tc_init, &tc_update, &runtimedb,
                &tc_export, &tc_import, &tc_paths
                );
#endif /* HAVE_TAGCACHE */
/*    TAGCACHE MENU                */
/***********************************/

/***********************************/
/*    FILE VIEW MENU               */
MENUITEM_SETTING(sort_case, &global_settings.sort_case, NULL);
MENUITEM_SETTING(sort_dir, &global_settings.sort_dir, NULL);
MENUITEM_SETTING(sort_file, &global_settings.sort_file, NULL);
MENUITEM_SETTING(interpret_numbers, &global_settings.interpret_numbers, NULL);
MENUITEM_SETTING(dirfilter, &global_settings.dirfilter, NULL);
MENUITEM_SETTING(show_filename_ext, &global_settings.show_filename_ext, NULL);
MENUITEM_SETTING(browse_current, &global_settings.browse_current, NULL);
MENUITEM_SETTING(show_path_in_browser, &global_settings.show_path_in_browser, NULL);
#ifdef HAVE_HOTKEY
MENUITEM_FUNCTION_W_PARAM(hotkey_tree_item, 0, ID2P(LANG_HOTKEY_FILE_BROWSER),
                                  tree_context_menu_do_setting, (void*)0,
                                  NULL, Icon_Menu_setting);
#endif
static int clear_start_directory(void)
{
    path_append(global_settings.start_directory, PATH_ROOTSTR,
                PA_SEP_HARD, sizeof(global_settings.start_directory));
    settings_save();
    splash(HZ, ID2P(LANG_RESET_DONE_CLEAR));
    return false;
}
MENUITEM_SETTING(keep_directory, &global_settings.keep_directory, NULL);
MENUITEM_FUNCTION(clear_start_directory_item, 0, ID2P(LANG_RESET_START_DIR),
                  clear_start_directory, NULL, Icon_file_view_menu);

static int filemenu_callback(int action,
                             const struct menu_item_ex *this_item,
                             struct gui_synclist *this_list);
MAKE_MENU(file_menu, ID2P(LANG_FILE), filemenu_callback, Icon_file_view_menu,
                &sort_case, &sort_dir, &sort_file, &interpret_numbers,
                &dirfilter, &show_filename_ext, &browse_current,
                &show_path_in_browser,
                &keep_directory,
                &clear_start_directory_item
#ifdef HAVE_HOTKEY
                ,&hotkey_tree_item
#endif
                );
static int filemenu_callback(int action,
                             const struct menu_item_ex *this_item,
                             struct gui_synclist *this_list)
{
    (void)this_list;

    /* Show File View menu in Settings or File Browser,
       but not in Database or Playlist Catalog */
    if (action == ACTION_REQUEST_MENUITEM &&
        this_item == &file_menu &&
        get_current_activity() != ACTIVITY_SETTINGS &&
        (get_onplay_context() != CONTEXT_TREE
         || *tree_get_context()->dirfilter == SHOW_M3U))
        return ACTION_EXIT_MENUITEM;

    return action;
}

/*    FILE VIEW MENU               */
/***********************************/


/***********************************/
/*    SYSTEM MENU                  */

/* Battery */
#if BATTERY_CAPACITY_INC > 0
MENUITEM_SETTING_SHARED(battery_capacity, &global_settings.battery_capacity, NULL);
#endif
#ifdef HAVE_IDLE_SLEEP
/* here beside Battery Capacity, whose Auto it goes by; and in General, below
   it */
MENUITEM_SETTING_SHARED(sleep_poweroff_item, &global_settings.sleep_poweroff,
                        NULL);
#endif
/* A screen of rows opened from Settings: Menu held goes on to the main menu,
   Play held to Now Playing, past Settings, as from its folders */
static int open_rows(const struct menu_item_ex *menu)
{
    const int ret = do_menu(menu, NULL, NULL, false);
    if (ret == GO_TO_ROOT)
        menu_request_root();
    return ret == GO_TO_PREVIOUS_MUSIC ? ret : 0;
}

/* A screen's rows back as they were at first, as a stock iPod's Reset Main
   Menu has them, at once */
static void reset_rows(bool *first, int count)
{
    for (int i = 0; i < count; i++)
    {
        const struct settings_list *setting = find_setting(&first[i]);
        if (setting)
            reset_setting(setting, &first[i]);
    }
    settings_save();
}

/* Now Playing Menu: which rows the menu held Select opens over Now Playing
   has, each On or Off, as Main Menu has the main menu's */
static int wps_menu_reset(void)
{
    reset_rows(global_settings.wps_menu_show, WPS_MENU_ROWS);
    return 0;
}
MENUITEM_FUNCTION(wps_menu_reset_item, 0, ID2P(LANG_RESET_NOW_PLAYING_MENU),
                  wps_menu_reset, NULL, Icon_NOICON);
#define WPS_MENU_SETTING(name, row) \
    MENUITEM_SETTING(name, &global_settings.wps_menu_show[row], NULL)
#ifdef HAVE_TAGCACHE
WPS_MENU_SETTING(wps_menu_cover_flow, WPS_MENU_COVER_FLOW);
WPS_MENU_SETTING(wps_menu_go_to_artist, WPS_MENU_GO_TO_ARTIST);
WPS_MENU_SETTING(wps_menu_go_to_album, WPS_MENU_GO_TO_ALBUM);
#endif
WPS_MENU_SETTING(wps_menu_shuffle, WPS_MENU_SHUFFLE);
WPS_MENU_SETTING(wps_menu_repeat, WPS_MENU_REPEAT);
#ifdef HAVE_TAGCACHE
WPS_MENU_SETTING(wps_menu_instant_mix, WPS_MENU_INSTANT_MIX);
#endif
WPS_MENU_SETTING(wps_menu_current_playlist, WPS_MENU_CURRENT_PLAYLIST);
WPS_MENU_SETTING(wps_menu_on_the_go, WPS_MENU_ON_THE_GO);
WPS_MENU_SETTING(wps_menu_volume_limit, WPS_MENU_VOLUME_LIMIT);
WPS_MENU_SETTING(wps_menu_eq, WPS_MENU_EQ);
WPS_MENU_SETTING(wps_menu_sound_check, WPS_MENU_SOUND_CHECK);
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
WPS_MENU_SETTING(wps_menu_brightness, WPS_MENU_BRIGHTNESS);
#endif
#if defined(HAVE_ALBUMART) && (LCD_DEPTH >= 16)
/* not in a theme that takes nothing from the cover, whose menu has no such
   row to show */
static int wps_menu_cover_colours_callback(int action,
                                           const struct menu_item_ex *this_item,
                                           struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    if (action == ACTION_REQUEST_MENUITEM && !ui_theme_current()->cover_colours
        && !ui_theme_current()->cover_tone)
        return ACTION_EXIT_MENUITEM;
    return action;
}
MENUITEM_SETTING(wps_menu_cover_colours,
                 &global_settings.wps_menu_show[WPS_MENU_COVER_COLOURS],
                 wps_menu_cover_colours_callback);
#endif
WPS_MENU_SETTING(wps_menu_dark_theme, WPS_MENU_DARK_THEME);
WPS_MENU_SETTING(wps_menu_night_mode, WPS_MENU_NIGHT_MODE);
MAKE_MENU(wps_menu_items, ID2P(LANG_NOW_PLAYING_MENU), NULL, Icon_NOICON,
          /* in the order of the menu's own rows */
          &wps_menu_current_playlist,
#ifdef HAVE_TAGCACHE
          &wps_menu_cover_flow, &wps_menu_go_to_artist, &wps_menu_go_to_album,
#endif
          &wps_menu_shuffle, &wps_menu_repeat,
#ifdef HAVE_TAGCACHE
          &wps_menu_instant_mix,
#endif
          &wps_menu_on_the_go, &wps_menu_volume_limit, &wps_menu_eq,
          &wps_menu_sound_check,
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
          &wps_menu_brightness,
#endif
#if defined(HAVE_ALBUMART) && (LCD_DEPTH >= 16)
          &wps_menu_cover_colours,
#endif
          &wps_menu_dark_theme, &wps_menu_night_mode, &wps_menu_reset_item);

static int wps_menu_open(void)
{
    return open_rows(&wps_menu_items);
}
MENUITEM_FUNCTION(wps_menu_row, MENU_FUNC_CHECK_RETVAL, ID2P(LANG_NOW_PLAYING_MENU),
                  wps_menu_open, NULL, Icon_NOICON);

#ifdef HAVE_TAGCACHE
MENUITEM_SETTING_SHARED(smart_search_item, &global_settings.smart_search, NULL);

static int main_menu_reset(void)
{
    reset_rows(global_settings.main_menu_show, MAIN_MENU_ROWS);
    return 0;
}
MENUITEM_FUNCTION(main_menu_reset_item, 0, ID2P(LANG_RESET_MAIN_MENU),
                  main_menu_reset, NULL, Icon_NOICON);

static int music_menu_reset(void)
{
    reset_rows(global_settings.music_menu_show, MUSIC_SECTIONS);
    reset_rows(&global_settings.music_menu_recently_added, 1);
    reset_rows(&global_settings.artists_by_album_artist, 1);
    tagtree_music_menu_changed(true);
    root_menu_compilations_changed(true);
    root_menu_artists_grouping_changed(global_settings.artists_by_album_artist);
    return 0;
}
MENUITEM_FUNCTION(music_menu_reset_item, 0, ID2P(LANG_RESET_MUSIC_MENU),
                  music_menu_reset, NULL, Icon_NOICON);

/* Music Menu: which sections of Music it shows, each On or Off, as on an iPod
   classic */
MENUITEM_SETTING(music_menu_0, &global_settings.music_menu_show[0], NULL);
MENUITEM_SETTING(music_menu_1, &global_settings.music_menu_show[1], NULL);
MENUITEM_SETTING(music_menu_2, &global_settings.music_menu_show[2], NULL);
MENUITEM_SETTING(music_menu_3, &global_settings.music_menu_show[3], NULL);
MENUITEM_SETTING(music_menu_4, &global_settings.music_menu_show[4], NULL);
MENUITEM_SETTING(music_menu_5, &global_settings.music_menu_show[5], NULL);
MENUITEM_SETTING(music_menu_6, &global_settings.music_menu_show[6], NULL);
MENUITEM_SETTING(music_menu_7, &global_settings.music_menu_show[7], NULL);
MENUITEM_SETTING(music_menu_8, &global_settings.music_menu_show[8], NULL);
MENUITEM_SETTING(music_menu_9, &global_settings.music_menu_show[9], NULL);
MENUITEM_SETTING(music_menu_compilations,
                 &global_settings.music_menu_show[MUSIC_SECTION_COMPILATIONS], NULL);
MENUITEM_SETTING(music_menu_recent, &global_settings.music_menu_recently_added, NULL);
/* and after them what Artists lists */
MENUITEM_SETTING(music_menu_grouping, &global_settings.artists_by_album_artist, NULL);
MAKE_MENU(music_menu_items, ID2P(LANG_MUSIC_MENU), NULL, Icon_NOICON,
          &music_menu_0, &music_menu_1, &music_menu_2, &music_menu_3,
          &music_menu_4, &music_menu_compilations, &music_menu_5,
          &music_menu_6, &music_menu_7, &music_menu_recent, &music_menu_8,
          &music_menu_9, &music_menu_grouping, &music_menu_reset_item);

/* Main Menu: what the main menu has, as on a stock iPod: Music, each of its
   sections, Photos, Extras and Shuffle Songs */
MENUITEM_SETTING(main_menu_music, &global_settings.main_menu_show[MAIN_MENU_MUSIC], NULL);
MENUITEM_SETTING(main_menu_s0, &global_settings.main_menu_show[MAIN_MENU_SECTION + 0], NULL);
MENUITEM_SETTING(main_menu_s1, &global_settings.main_menu_show[MAIN_MENU_SECTION + 1], NULL);
MENUITEM_SETTING(main_menu_s2, &global_settings.main_menu_show[MAIN_MENU_SECTION + 2], NULL);
MENUITEM_SETTING(main_menu_s3, &global_settings.main_menu_show[MAIN_MENU_SECTION + 3], NULL);
MENUITEM_SETTING(main_menu_s4, &global_settings.main_menu_show[MAIN_MENU_SECTION + 4], NULL);
MENUITEM_SETTING(main_menu_s5, &global_settings.main_menu_show[MAIN_MENU_SECTION + 5], NULL);
MENUITEM_SETTING(main_menu_s6, &global_settings.main_menu_show[MAIN_MENU_SECTION + 6], NULL);
MENUITEM_SETTING(main_menu_s7, &global_settings.main_menu_show[MAIN_MENU_SECTION + 7], NULL);
MENUITEM_SETTING(main_menu_s8, &global_settings.main_menu_show[MAIN_MENU_SECTION + 8], NULL);
MENUITEM_SETTING(main_menu_s9, &global_settings.main_menu_show[MAIN_MENU_SECTION + 9], NULL);
MENUITEM_SETTING(main_menu_compilations,
                 &global_settings.main_menu_show[MAIN_MENU_SECTION
                                                 + MUSIC_SECTION_COMPILATIONS], NULL);
#ifdef HAVE_PHOTOS_MENU
MENUITEM_SETTING(main_menu_photos, &global_settings.main_menu_show[MAIN_MENU_PHOTOS], NULL);
#endif
MENUITEM_SETTING(main_menu_extras, &global_settings.main_menu_show[MAIN_MENU_EXTRAS], NULL);
MENUITEM_SETTING(main_menu_shuffle, &global_settings.main_menu_show[MAIN_MENU_SHUFFLE_SONGS], NULL);
MENUITEM_SETTING(main_menu_shuffle_albums, &global_settings.main_menu_shuffle_albums, NULL);
/* as root_menu.c has Photos */
#ifdef HAVE_PHOTOS_MENU
#define MAIN_MENU_PHOTOS_ITEM &main_menu_photos,
#else
#define MAIN_MENU_PHOTOS_ITEM
#endif
MAKE_MENU(main_menu_items, ID2P(LANG_MAIN_MENU), NULL, Icon_NOICON,
          &main_menu_music, &main_menu_s0, &main_menu_s1, &main_menu_s2,
          &main_menu_s3, &main_menu_s4, &main_menu_compilations, &main_menu_s5,
          &main_menu_s6, &main_menu_s7, &main_menu_s8, &main_menu_s9,
          MAIN_MENU_PHOTOS_ITEM
          &main_menu_extras, &main_menu_shuffle, &main_menu_shuffle_albums,
          &main_menu_reset_item);

static int main_menu_open(void)
{
    return open_rows(&main_menu_items);
}
MENUITEM_FUNCTION(main_menu_row, MENU_FUNC_CHECK_RETVAL, ID2P(LANG_MAIN_MENU),
                  main_menu_open, NULL, Icon_NOICON);

static int music_menu_open(void)
{
    return open_rows(&music_menu_items);
}
MENUITEM_FUNCTION(music_menu_row, MENU_FUNC_CHECK_RETVAL, ID2P(LANG_MUSIC_MENU),
                  music_menu_open, NULL, Icon_NOICON);

#endif

#ifdef HAVE_USB_CHARGING_ENABLE
static int usbcharging_callback(int action,
                                const struct menu_item_ex *this_item,
                                struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    switch (action)
    {
        case ACTION_EXIT_MENUITEM: /* on exit */
            usb_charging_enable(global_settings.usb_charging);
            break;
    }
    return action;
}
MENUITEM_SETTING(usb_charging, &global_settings.usb_charging, usbcharging_callback);
#endif /* HAVE_USB_CHARGING_ENABLE */
MAKE_MENU(battery_menu, ID2P(LANG_BATTERY_MENU), 0, Icon_NOICON,
#if BATTERY_CAPACITY_INC > 0
            &battery_capacity,
#endif
#ifdef HAVE_IDLE_SLEEP
            &sleep_poweroff_item,
#endif
#ifdef HAVE_USB_CHARGING_ENABLE
            &usb_charging,
#endif
         );
#ifdef HAVE_USB_MODE
MENUITEM_SETTING(usb_mode, &global_settings.usb_mode, NULL);
#endif
#if defined(HAVE_GENERAL_PURPOSE_LED)
MENUITEM_SETTING(use_led_indicators, &global_settings.use_led_indicators, NULL);
#endif
/* Disk */
#ifdef HAVE_DISK_STORAGE
MENUITEM_SETTING(disk_spindown, &global_settings.disk_spindown, NULL);
#endif
#ifdef HAVE_DIRCACHE
static int dircache_callback(int action,
                             const struct menu_item_ex *this_item,
                             struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    switch (action)
    {
        case ACTION_EXIT_MENUITEM: /* on exit */
            if (global_settings.dircache)
            {
                if (dircache_enable() < 0)
                    splash(HZ*2, ID2P(LANG_PLEASE_REBOOT));
            }
            else
            {
                dircache_disable();
            }
            break;
    }
    return action;
}
MENUITEM_SETTING(dircache, &global_settings.dircache, dircache_callback);
#endif
#if defined(HAVE_DIRCACHE) || defined(HAVE_DISK_STORAGE)
MAKE_MENU(disk_menu, ID2P(LANG_DISK_MENU), 0, Icon_NOICON,
#ifdef HAVE_DISK_STORAGE
          &disk_spindown,
#endif
#ifdef HAVE_DIRCACHE
            &dircache,
#endif
         );
#endif

/* Limits menu */
MENUITEM_SETTING(max_files_in_dir, &global_settings.max_files_in_dir, NULL);
MENUITEM_SETTING(max_files_in_playlist, &global_settings.max_files_in_playlist, NULL);
MENUITEM_SETTING(default_glyphs, &global_settings.glyphs_to_cache, NULL);
MAKE_MENU(limits_menu, ID2P(LANG_LIMITS_MENU), 0, Icon_NOICON,
           &max_files_in_dir, &max_files_in_playlist
           ,&default_glyphs
           );

#ifdef HAVE_PERCEPTUAL_VOLUME
/* Volume adjustment */
MENUITEM_SETTING(volume_adjust_mode, &global_settings.volume_adjust_mode, NULL);
MENUITEM_SETTING(volume_adjust_norm_steps, &global_settings.volume_adjust_norm_steps, NULL);
#endif

/* Keyclick menu */
MENUITEM_SETTING(keyclick, &global_settings.keyclick, NULL);
MENUITEM_SETTING(keyclick_repeats, &global_settings.keyclick_repeats, NULL);
#ifdef HAVE_HARDWARE_CLICK
MENUITEM_SETTING(keyclick_hardware, &global_settings.keyclick_hardware, NULL);
MAKE_MENU(keyclick_menu, ID2P(LANG_KEYCLICK), 0, Icon_NOICON,
           &keyclick, &keyclick_hardware, &keyclick_repeats);
#else
MAKE_MENU(keyclick_menu, ID2P(LANG_KEYCLICK), 0, Icon_NOICON,
           &keyclick, &keyclick_repeats);
#endif

/* The clicker of the iPod settings, without the repeats setting */
#ifdef HAVE_HARDWARE_CLICK
MAKE_MENU(ipod_keyclick_menu, ID2P(LANG_KEYCLICK), 0, Icon_NOICON,
          &keyclick, &keyclick_hardware);
#else
MAKE_MENU(ipod_keyclick_menu, ID2P(LANG_KEYCLICK), 0, Icon_NOICON,
          &keyclick);
#endif

#if CONFIG_CHARGING
MENUITEM_SETTING(car_adapter_mode, &global_settings.car_adapter_mode, NULL);
MENUITEM_SETTING(car_adapter_mode_delay, &global_settings.car_adapter_mode_delay, NULL);
MAKE_MENU(car_adapter_mode_menu, ID2P(LANG_CAR_ADAPTER_MODE), 0, Icon_NOICON,
           &car_adapter_mode, &car_adapter_mode_delay);
#endif
#ifdef IPOD_ACCESSORY_PROTOCOL
MENUITEM_SETTING(serial_bitrate, &global_settings.serial_bitrate, NULL);
#endif
#ifdef HAVE_ACCESSORY_SUPPLY
MENUITEM_SETTING(accessory_supply, &global_settings.accessory_supply, NULL);
#endif
#ifdef HAVE_LINEOUT_POWEROFF
MENUITEM_SETTING(lineout_onoff, &global_settings.lineout_active, NULL);
#endif
#ifdef USB_ENABLE_HID
MENUITEM_SETTING(usb_hid, &global_settings.usb_hid, NULL);
MENUITEM_SETTING(usb_keypad_mode, &global_settings.usb_keypad_mode, NULL);
#endif
#if defined(USB_ENABLE_AUDIO) || defined(HAVE_HOST_USB_AUDIO)
MENUITEM_SETTING(usb_audio, &global_settings.usb_audio, NULL);
#endif
#if defined(USB_ENABLE_STORAGE) && defined(HAVE_MULTIDRIVE)
MENUITEM_SETTING(usb_skip_first_drive, &global_settings.usb_skip_first_drive, NULL);
#endif

#ifdef HAVE_MORSE_INPUT
MENUITEM_SETTING(morse_input, &global_settings.morse_input, NULL);
#endif

#ifdef HAVE_BUTTON_LIGHT
MENUITEM_SETTING(buttonlight_timeout, &global_settings.buttonlight_timeout, NULL);
#endif

#ifdef HAVE_BUTTONLIGHT_BRIGHTNESS
MENUITEM_SETTING(buttonlight_brightness, &global_settings.buttonlight_brightness, NULL);
#endif

#ifdef HAVE_TOUCHPAD_SENSITIVITY_SETTING
MENUITEM_SETTING(touchpad_sensitivity, &global_settings.touchpad_sensitivity, NULL);
#endif

#ifdef HAVE_TOUCHPAD_DEADZONE
MENUITEM_SETTING(touchpad_deadzone, &global_settings.touchpad_deadzone, NULL);
#endif

#ifdef HAVE_QUICKSCREEN
MENUITEM_SETTING(shortcuts_replaces_quickscreen, &global_settings.shortcuts_replaces_qs, NULL);
#endif

#ifndef HAS_BUTTON_HOLD

MENUITEM_SETTING(bt_selective_actions,
                 &global_settings.bt_selective_softlock_actions,
                                                    selectivesoftlock_callback);
MENUITEM_FUNCTION(sel_softlock_mask, 0, ID2P(LANG_SETTINGS),
                  selectivesoftlock_set_mask, selectivesoftlock_callback,
                  Icon_Menu_setting);

MAKE_MENU(sel_softlock, ID2P(LANG_SOFTLOCK_SELECTIVE),
          NULL, Icon_Menu_setting, &bt_selective_actions, &sel_softlock_mask);
#endif /* !HAS_BUTTON_HOLD */

#if defined(DX50) || defined(DX90)
MENUITEM_SETTING(governor, &global_settings.governor, NULL);
#endif

MAKE_MENU(usb_menu, ID2P(LANG_USB_MENU), 0, Icon_NOICON,
#ifdef USB_ENABLE_HID
            &usb_hid,
            &usb_keypad_mode,
#endif
#if defined(USB_ENABLE_AUDIO) || defined(HAVE_HOST_USB_AUDIO)
            &usb_audio,
#endif
#if defined(USB_ENABLE_STORAGE) && defined(HAVE_MULTIDRIVE)
            &usb_skip_first_drive,
#endif
#ifdef HAVE_USB_MODE
            &usb_mode,
#endif
         );

MAKE_MENU(system_menu, ID2P(LANG_SYSTEM),
          0, Icon_System_menu,
#if (BATTERY_CAPACITY_INC > 0) || defined(HAVE_USB_CHARGING_ENABLE) \
    || defined(HAVE_IDLE_SLEEP)
            &battery_menu,
#endif
#if defined(HAVE_DIRCACHE) || defined(HAVE_DISK_STORAGE)
            &disk_menu,
#endif
            &limits_menu,
#ifdef HAVE_PERCEPTUAL_VOLUME
            &volume_adjust_mode,
            &volume_adjust_norm_steps,
#endif
#ifdef HAVE_QUICKSCREEN
            &shortcuts_replaces_quickscreen,
#endif
#ifdef HAVE_MORSE_INPUT
            &morse_input,
#endif
#if CONFIG_CHARGING
            &car_adapter_mode_menu,
#endif
#ifdef IPOD_ACCESSORY_PROTOCOL
            &serial_bitrate,
#endif
#ifdef HAVE_ACCESSORY_SUPPLY
            &accessory_supply,
#endif
#ifdef HAVE_LINEOUT_POWEROFF
            &lineout_onoff,
#endif
#ifdef HAVE_BUTTON_LIGHT
            &buttonlight_timeout,
#endif
#ifdef HAVE_BUTTONLIGHT_BRIGHTNESS
            &buttonlight_brightness,
#endif
            &keyclick_menu,
#ifdef HAVE_TOUCHPAD_SENSITIVITY_SETTING
            &touchpad_sensitivity,
#endif
#ifdef HAVE_TOUCHPAD_DEADZONE
            &touchpad_deadzone,
#endif
#ifndef HAS_BUTTON_HOLD
            &sel_softlock,
#endif
#if defined(USB_ENABLE_HID) || \
    defined(USB_ENABLE_AUDIO) || defined(HAVE_HOST_USB_AUDIO) || \
    (defined(USB_ENABLE_STORAGE) && defined(HAVE_MULTIDRIVE)) || \
    defined(HAVE_USB_MODE)
            &usb_menu,
#endif
#if defined(DX50) || defined(DX90)
            &governor,
#endif
#if defined(HAVE_GENERAL_PURPOSE_LED)
            &use_led_indicators,
#endif
         );

/*    SYSTEM MENU                  */
/***********************************/

/***********************************/
/*    STARTUP/SHUTDOWN MENU      */


char* sleeptimer_getname(int selected_item, void * data,
                         char *buffer, size_t buffer_len)
{
    (void)selected_item;
    (void)data;
    return string_sleeptimer(buffer, buffer_len);
}

int sleeptimer_voice(int selected_item, void*data)
{
    (void)selected_item;
    (void)data;
    talk_sleeptimer(-1);
    return 0;
}

/* Handle restarting a current sleep timer to the newly set default
   duration */
static int sleeptimer_duration_cb(int action,
                                  const struct menu_item_ex *this_item,
                                  struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    static int initial_duration;
    switch (action)
    {
        case ACTION_ENTER_MENUITEM:
            initial_duration = global_settings.sleeptimer_duration;
            break;
        case ACTION_EXIT_MENUITEM:
            if (initial_duration != global_settings.sleeptimer_duration
                    && get_sleep_timer())
                set_sleeptimer_duration(global_settings.sleeptimer_duration);
    }
    return action;
}

/* Sleep Timer as on a stock iPod: a list of durations, or Off */
static const int sleep_timer_minutes[] = { 0, 15, 30, 60, 90, 120 };
#define SLEEP_TIMER_CHOICES ((int)ARRAYLEN(sleep_timer_minutes))

static int sleep_timer_choice = 0; /* the one running, if any */

static int sleep_timer_list(void)
{
    static char labels[SLEEP_TIMER_CHOICES][32];
    struct opt_items items[SLEEP_TIMER_CHOICES];
    for (int i = 0; i < SLEEP_TIMER_CHOICES; i++)
    {
        if (sleep_timer_minutes[i] == 0)
        {
            items[i].string = ID2P(LANG_OFF);
            items[i].voice_id = LANG_OFF;
        }
        else
        {
            snprintf(labels[i], sizeof(labels[i]), str(LANG_SLEEP_TIMER_MINUTES),
                     sleep_timer_minutes[i]);
            items[i].string = labels[i];
            items[i].voice_id = -1;
        }
    }

    if (!get_sleep_timer())
        sleep_timer_choice = 0;
    int choice = sleep_timer_choice;
    set_option(str(LANG_SLEEP_TIMER), &choice, RB_INT,
               items, SLEEP_TIMER_CHOICES, NULL);
    /* a new choice starts the timer afresh, leaving the list doesn't */
    if (choice != sleep_timer_choice)
    {
        sleep_timer_choice = choice;
        set_sleeptimer_duration(sleep_timer_minutes[choice]);
    }
    return 0;
}

/* "Sleep Timer" and the time left while it runs */
static char* sleep_timer_getname(int selected_item, void * data,
                                 char *buffer, size_t buffer_len)
{
    (void)selected_item;
    (void)data;
    int minutes = (get_sleep_timer() + 59) / 60;
    if (!minutes)
        snprintf(buffer, buffer_len, "%s\t%s", str(LANG_SLEEP_TIMER), str(LANG_OFF));
    else
        snprintf(buffer, buffer_len, "%s\t%d:%02d", str(LANG_SLEEP_TIMER),
                 minutes / 60, minutes % 60);
    return buffer;
}

MENUITEM_FUNCTION_DYNTEXT(sleep_timer_item, 0, sleep_timer_list,
                          sleep_timer_getname, sleeptimer_voice, NULL,
                          NULL, Icon_NOICON);

MENUITEM_SETTING(start_screen, &global_settings.start_in_screen, NULL);
MENUITEM_SETTING(poweroff, &global_settings.poweroff, NULL);
MENUITEM_FUNCTION_DYNTEXT(sleeptimer_toggle, 0, toggle_sleeptimer,
                          sleeptimer_getname, sleeptimer_voice, NULL,
                          NULL, Icon_NOICON);
MENUITEM_SETTING(sleeptimer_duration,
                 &global_settings.sleeptimer_duration,
                 sleeptimer_duration_cb);
MENUITEM_SETTING(sleeptimer_on_startup,
                 &global_settings.sleeptimer_on_startup, NULL);
MENUITEM_SETTING(keypress_restarts_sleeptimer,
                 &global_settings.keypress_restarts_sleeptimer, NULL);
MENUITEM_SETTING(show_shutdown_message, &global_settings.show_shutdown_message, NULL);

#if defined(BUTTON_REC) || \
    (CONFIG_KEYPAD == GIGABEAT_PAD) || \
    (CONFIG_KEYPAD == IPOD_4G_PAD) || \
    (CONFIG_KEYPAD == IRIVER_H10_PAD)
#define SETTINGS_CLEAR_ON_HOLD
MENUITEM_SETTING(clear_settings_on_hold,
                 &global_settings.clear_settings_on_hold, NULL);
#endif

MAKE_MENU(startup_shutdown_menu, ID2P(LANG_STARTUP_SHUTDOWN),
          0, Icon_System_menu,
            &show_shutdown_message,
            &start_screen,
            &poweroff,
            &sleeptimer_toggle,
            &sleeptimer_duration,
            &sleeptimer_on_startup,
            &keypress_restarts_sleeptimer,
#if defined(SETTINGS_CLEAR_ON_HOLD)
            &clear_settings_on_hold,
#undef SETTINGS_CLEAR_ON_HOLD
#endif
         );

/*    STARTUP/SHUTDOWN MENU      */
/***********************************/

/***********************************/
/*    BOOKMARK MENU                */
static int bmark_callback(int action,
                          const struct menu_item_ex *this_item,
                          struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    switch (action)
    {
        case ACTION_EXIT_MENUITEM: /* on exit */
            if(global_settings.autocreatebookmark ==  BOOKMARK_RECENT_ONLY_YES ||
               global_settings.autocreatebookmark ==  BOOKMARK_RECENT_ONLY_ASK)
            {
                if(global_settings.usemrb == BOOKMARK_NO)
                    global_settings.usemrb = BOOKMARK_YES;

            }
            break;
    }
    return action;
}
MENUITEM_SETTING(autocreatebookmark,
                 &global_settings.autocreatebookmark, bmark_callback);
MENUITEM_SETTING(autoupdatebookmark, &global_settings.autoupdatebookmark, NULL);
MENUITEM_SETTING(autoloadbookmark, &global_settings.autoloadbookmark, NULL);
MENUITEM_SETTING(usemrb, &global_settings.usemrb, NULL);
MAKE_MENU(bookmark_settings_menu, ID2P(LANG_BOOKMARK_SETTINGS), 0,
          Icon_Bookmark,
          &autocreatebookmark, &autoupdatebookmark, &autoloadbookmark, &usemrb);
/*    BOOKMARK MENU                */
/***********************************/

/***********************************/
/*    AUTORESUME MENU              */
#ifdef HAVE_TAGCACHE

static int autoresume_callback(int action,
                               const struct menu_item_ex *this_item,
                               struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;

    if (action == ACTION_EXIT_MENUITEM  /* on exit */
        && global_settings.autoresume_enable
        && !tagcache_is_usable())
    {
        static const char *lines[] = {ID2P(LANG_TAGCACHE_BUSY),
                                      ID2P(LANG_TAGCACHE_FORCE_UPDATE)};
        static const struct text_message message = {lines, 2};

        if (gui_syncyesno_run(&message, NULL, NULL) == YESNO_YES)
            tagcache_rebuild_with_splash();
    }
    return action;
}

static int autoresume_nexttrack_callback(int action,
                                         const struct menu_item_ex *this_item,
                                         struct gui_synclist *this_list)
{
    (void)this_item;
    (void)this_list;
    static int oldval = 0;
    switch (action)
    {
        case ACTION_ENTER_MENUITEM:
            oldval = global_settings.autoresume_automatic;
            break;
        case ACTION_EXIT_MENUITEM:
            if (global_settings.autoresume_automatic == AUTORESUME_NEXTTRACK_CUSTOM
                && plugin_load(VIEWERS_DIR"/db_folder_select.rock",
                               str(LANG_AUTORESUME)) == PLUGIN_OK)
            {
                global_settings.autoresume_automatic = oldval;
            }
    }
    return action;
}

MENUITEM_SETTING(autoresume_enable, &global_settings.autoresume_enable,
                 autoresume_callback);
MENUITEM_SETTING(autoresume_automatic, &global_settings.autoresume_automatic,
                 autoresume_nexttrack_callback);

MAKE_MENU(autoresume_menu, ID2P(LANG_AUTORESUME),
          0, Icon_NOICON,
          &autoresume_enable, &autoresume_automatic);

#endif /* HAVE_TAGCACHE */
/*    AUTORESUME MENU              */
/***********************************/

/***********************************/
/*    VOICE MENU                   */
static int talk_callback(int action,
                         const struct menu_item_ex *this_item,
                         struct gui_synclist *this_list);

MENUITEM_SETTING(talk_menu_item, &global_settings.talk_menu, NULL);
MENUITEM_SETTING(talk_dir_item, &global_settings.talk_dir, NULL);
MENUITEM_SETTING(talk_dir_clip_item, &global_settings.talk_dir_clip, talk_callback);
MENUITEM_SETTING(talk_file_item, &global_settings.talk_file, NULL);
MENUITEM_SETTING(talk_file_clip_item, &global_settings.talk_file_clip, talk_callback);
static int talk_callback(int action,
                         const struct menu_item_ex *this_item,
                         struct gui_synclist *this_list)
{
    (void)this_list;
    static int oldval = 0;
    switch (action)
    {
        case ACTION_ENTER_MENUITEM:
            oldval = global_settings.talk_file_clip;
            break;
        case ACTION_EXIT_MENUITEM:
#ifdef HAVE_CROSSFADE
            audio_set_crossfade(global_settings.crossfade);
#endif
            if (this_item == &talk_dir_clip_item)
                break;
            if (!oldval && global_settings.talk_file_clip)
            {
                /* force reload if newly talking thumbnails,
                because the clip presence is cached only if enabled */
                reload_directory();
            }
            break;
    }
    return action;
}
MENUITEM_SETTING(talk_filetype_item, &global_settings.talk_filetype, NULL);
MENUITEM_SETTING(talk_battery_level_item,
                 &global_settings.talk_battery_level, NULL);
MENUITEM_SETTING(talk_mixer_amp_item, &global_settings.talk_mixer_amp, NULL);
MAKE_MENU(voice_settings_menu, ID2P(LANG_VOICE), 0, Icon_Voice,
          &talk_menu_item, &talk_dir_item, &talk_dir_clip_item,
          &talk_file_item, &talk_file_clip_item, &talk_filetype_item,
          &talk_battery_level_item, &talk_mixer_amp_item);
/*    VOICE MENU                   */
/***********************************/

/*    WPS_CONTEXT_MENU          */
/***********************************/
static char *wps_context_menu_get_name(int selected_item, void * data,
                                   char *buffer, size_t buffer_len)
{
    int item = (intptr_t)data;
    int act = HK_CTX_GET(item, global_settings.context_wps);
    const struct hotkey_assignment *cur = get_hotkey(act);
#ifdef HAVE_HOTKEY
    if (item == 0)
    {
        snprintf(buffer, buffer_len,"%s [%s]",
                 str(LANG_HOTKEY_WPS), str(cur->lang_id));
    }
    else
#endif
    {
        snprintf(buffer, buffer_len,"%s %d [%s]",
                 str(LANG_SET_CONTEXT_ITEM), item, str(cur->lang_id));
    }
    return buffer;
    (void)selected_item;
}

static int wps_context_menu_speak_item(int selected_item, void * data)
{
    int item = (intptr_t)data;
    int act = HK_CTX_GET(item, global_settings.context_wps);

    const struct hotkey_assignment *cur = get_hotkey(act);
#ifdef HAVE_HOTKEY
    if (item == 0)
    {
        talk_id(LANG_HOTKEY_WPS, false);
    }
    else
#endif
    {
        talk_id(LANG_SET_CONTEXT_ITEM, false);
        talk_number(item, true);
    }
    talk_id(cur->lang_id, true);
    return 0;
    (void)selected_item;
}

#ifdef HAVE_HOTKEY
MENUITEM_FUNCTION_DYNTEXT_W_PARAM(hotkey_wps_item, 0,
                                  wps_context_menu_do_setting, (void*)0,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)0, NULL, Icon_Menu_setting);
#else
MENUITEM_FUNCTION_DYNTEXT_W_PARAM(wps_set_context_item_0, 0,
                                  wps_context_menu_do_setting, (void*)0,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)0, NULL, Icon_Menu_setting);
#endif
MENUITEM_FUNCTION_DYNTEXT_W_PARAM(wps_set_context_item_1, 0,
                                  wps_context_menu_do_setting, (void*)1,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)1, NULL, Icon_Menu_setting);

MENUITEM_FUNCTION_DYNTEXT_W_PARAM(wps_set_context_item_2, 0,
                                  wps_context_menu_do_setting, (void*)2,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)2, NULL, Icon_Menu_setting);

MENUITEM_FUNCTION_DYNTEXT_W_PARAM(wps_set_context_item_3, 0,
                                  wps_context_menu_do_setting, (void*)3,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)3, NULL, Icon_Menu_setting);

MENUITEM_FUNCTION_DYNTEXT_W_PARAM(wps_set_context_item_4, 0,
                                  wps_context_menu_do_setting, (void*)4,
                                  wps_context_menu_get_name,
                                  wps_context_menu_speak_item,
                                  (void*)4, NULL, Icon_Menu_setting);

static void reset_wps_items(void)
{
    reset_setting(find_setting(&global_settings.context_wps), NULL);
}
MENUITEM_FUNCTION(reset_wps_item, 0, ID2P(LANG_RESET), reset_wps_items, NULL, Icon_Queued)
/***********************************/
/*    WPS Settings MENU            */

MAKE_MENU(wps_settings, ID2P(LANG_WPS), 0, Icon_Playback_menu
#ifdef HAVE_HOTKEY
            ,&hotkey_wps_item /* this is item 0 */
#else
            ,&wps_set_context_item_0
#endif
            ,&wps_set_context_item_1
            ,&wps_set_context_item_2
            ,&wps_set_context_item_3
            ,&wps_set_context_item_4
            ,&reset_wps_item
            );
/*    WPS Settings MENU            */
/***********************************/


/***********************************/
/*    SETTINGS MENU                */

static struct browse_folder_info langs = { LANG_DIR, SHOW_LNG };

MENUITEM_FUNCTION_W_PARAM(browse_langs, 0, ID2P(LANG_LANGUAGE),
                          browse_folder, (void*)&langs, NULL, Icon_Language);

/* Language as on a stock iPod: each language by its own name, in this
   order; those Rockbox can't place the combining marks of (NULL) aren't
   offered, other languages files come last by their file names */
static const struct {
    const char *file;
    const char *name;
} lang_names[] = {
    { "catala", "Català" },             { "czech", "Čeština" },
    { "dansk", "Dansk" },               { "deutsch", "Deutsch" },
    { "eesti", "Eesti" },               { "english", "English (UK)" },
    { "english-us", "English (US)" },   { "espanol", "Español" },
    { "esperanto", "Esperanto" },       { "basque", "Euskara" },
    { "francais", "Français" },         { "galego", "Galego" },
    { "hrvatski", "Hrvatski" },         { "islenska", "Íslenska" },
    { "italiano", "Italiano" },         { "latviesu", "Latviešu" },
    { "lietuviu", "Lietuvių" },         { "magyar", "Magyar" },
    { "moldoveneste", "Moldovenească" }, { "nederlands", "Nederlands" },
    { "norsk", "Norsk (bokmål)" },      { "norsk-nynorsk", "Norsk (nynorsk)" },
    { "polski", "Polski" },             { "portugues", "Português" },
    { "portugues-brasileiro", "Português (Brasil)" },
    { "romaneste", "Română" },          { "slovak", "Slovenčina" },
    { "slovenscina", "Slovenščina" },   { "finnish", "Suomi" },
    { "svenska", "Svenska" },           { "tagalog", "Tagalog" },
    { "vietnamese", "Tiếng Việt" },     { "turkce", "Türkçe" },
    { "vlaams", "Vlaams" },             { "walon", "Walon" },
    { "greek", "Ελληνικά" },            { "bulgarian", "Български" },
    { "russian", "Русский" },           { "srpski", "Српски" },
    { "ukrainian", "Українська" },
    { "hebrew", "עברית" },              { "arabic", "العربية" },
    { "hindi", NULL },                  { "thai", NULL },
    { "korean", "한국어" },             { "japanese", "日本語" },
    { "chinese-simp", "简体中文" },     { "chinese-trad", "繁體中文" },
};
/* those the build makes, the table's, and room for others put there */
#define MAX_LANGS (ARRAYLEN(lang_names) + 16)

static int lang_name_index(const char *file)
{
    for (int i = 0; i < (int)ARRAYLEN(lang_names); i++)
        if (!strcmp(lang_names[i].file, file))
            return i;
    return ARRAYLEN(lang_names);
}

int language_screen(void)
{
    static char files[MAX_LANGS][MAX_FILENAME];
    struct opt_items items[MAX_LANGS];
    int order[MAX_LANGS];
    int count = 0, current = 0;

    DIR *dir = opendir(LANG_DIR);
    if (!dir)
        return 0;
    struct dirent *entry;
    while (count < (int)MAX_LANGS && (entry = readdir(dir)))
    {
        /* the Mac's "._" file beside each is none: it took the slots of the
           languages read after it */
        if (is_macos_name(entry->d_name))
            continue;
        char *ext = strrchr(entry->d_name, '.');
        if (!ext || strcasecmp(ext, ".lng") || ext - entry->d_name >= MAX_FILENAME)
            continue;
        strmemccpy(files[count], entry->d_name, ext - entry->d_name + 1);
        int idx = lang_name_index(files[count]);
        if (idx < (int)ARRAYLEN(lang_names) && !lang_names[idx].name)
            continue;
        /* insert by the table's order, then the file name */
        int pos = count;
        while (pos > 0)
        {
            int prev = lang_name_index(files[order[pos - 1]]);
            if (prev < idx || (prev == idx && idx == (int)ARRAYLEN(lang_names)
                               && strcmp(files[order[pos - 1]], files[count]) < 0))
                break;
            order[pos] = order[pos - 1];
            pos--;
        }
        order[pos] = count++;
    }
    closedir(dir);
    /* no language to choose from: set_option can't show an empty list */
    if (!count)
        return 0;

    for (int i = 0; i < count; i++)
    {
        const char *file = files[order[i]];
        int idx = lang_name_index(file);
        items[i].string = (const unsigned char *)
                        (idx < (int)ARRAYLEN(lang_names) ? lang_names[idx].name : file);
        items[i].voice_id = -1;
        if (!strcmp(file, global_settings.lang_file[0] ?
                          (char *)global_settings.lang_file : "english"))
            current = i;
    }

    int choice = current;
    set_option(str(LANG_LANGUAGE), &choice, RB_INT, items, count, NULL);
    if (choice != current)
    {
        /* as choosing the file in a browser does */
        char path[MAX_PATH];
        snprintf(path, sizeof(path), LANG_DIR "/%s.lng", files[order[choice]]);
        splash(0, ID2P(LANG_WAIT));
        if (lang_core_load(path))
        {
            splash(HZ, ID2P(LANG_FAILED));
            return 0;
        }
        set_file(path, (char *)global_settings.lang_file);
        talk_init();
        viewportmanager_theme_changed(THEME_LANGUAGE);
#ifdef HAVE_TAGCACHE
        library_language_stop_music();
#endif
        settings_apply_skins();
#ifdef HAVE_TAGCACHE
        /* the library in its alphabets' order at once, Updating Library
           saying that the language is in */
        if (!library_language_changed())
#endif
            splash(HZ, ID2P(LANG_LANGUAGE_LOADED));
    }
    return 0;
}

static char *language_item_name(int selected_item, void *data,
                                char *buffer, size_t buffer_len)
{
    (void)selected_item; (void)data;
    const char *file = global_settings.lang_file[0] ?
                       (char *)global_settings.lang_file : "english";
    const int idx = lang_name_index(file);
    snprintf(buffer, buffer_len, "%s\t%s", str(LANG_LANGUAGE),
             idx < (int)ARRAYLEN(lang_names) && lang_names[idx].name ?
             lang_names[idx].name : file);
    return buffer;
}

MENUITEM_FUNCTION_DYNTEXT(language_item, 0, language_screen, language_item_name,
                          NULL, NULL, NULL, Icon_Language);

MAKE_MENU(settings_menu_item, ID2P(LANG_GENERAL_SETTINGS), 0,
          Icon_General_settings_menu,
          &wps_settings,
          &playlist_settings, &file_menu,
#ifdef HAVE_TAGCACHE
          &tagcache_menu,
#endif
          &display_menu, &system_menu,
          &startup_shutdown_menu,
          &bookmark_settings_menu,
#ifdef HAVE_TAGCACHE
          &autoresume_menu,
#endif
          &browse_langs, &voice_settings_menu,
          );
/*    SETTINGS MENU                */
/***********************************/
