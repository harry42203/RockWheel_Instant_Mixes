/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * Copyright (C) 2002 by Stuart Martin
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

#ifndef __SETTINGS_H__
#define __SETTINGS_H__

#include <stdbool.h>
#include <stddef.h>
#include "inttypes.h"
#include "config.h"
#include "audiohw.h" /* for the AUDIOHW_* defines */
#include "statusbar.h" /* for the statusbar values */
#include "quickscreen.h"
#include "button.h"
#include "audio.h"
#include "dsp_proc_settings.h"
#include "gui/list.h"
#include "gui/ui_theme.h" /* UI_MAIN_MENU_PANE */
#include "eq_files.h" /* EQ_PATH_MAX */
#include "usb_iap2.h" /* HAVE_CAR_SETTING */
#include "usb.h" /* HAVE_USB_ASK */

struct opt_items {
    unsigned const char* string;
    int32_t voice_id;
};

/** Setting values defines **/
#define MAX_FILENAME 32
#define MAX_PATHNAME 80
#define MAX_PATHLIST (MAX_PATHNAME*2)

/* The values are assigned to the enums so that they correspond to */
/* setting values in settings_list.c                               */

/* Shared by all bookmark parameters */
enum {
    BOOKMARK_NO = 0,
    BOOKMARK_YES = 1,
};

/* Auto create bookmark */
enum {
    BOOKMARK_ASK = 2,
    BOOKMARK_RECENT_ONLY_YES = 3,
    BOOKMARK_RECENT_ONLY_ASK = 4,
};

/* Most recent bookmark */
enum {
    BOOKMARK_ONE_PER_PLAYLIST = 2,
    BOOKMARK_ONE_PER_TRACK = 3,
};

enum
{
    TRIG_MODE_OFF = 0,
    TRIG_MODE_NOREARM,
    TRIG_MODE_REARM
};

enum
{
    TRIG_TYPE_STOP = 0,
    TRIG_TYPE_PAUSE,
    TRIG_TYPE_NEW_FILE
};

enum {
    PLAYLIST_VIEWER_ENTRY_SHOW_FILE_NAME = 0,
    PLAYLIST_VIEWER_ENTRY_SHOW_FULL_PATH = 1,
    PLAYLIST_VIEWER_ENTRY_SHOW_ID3_TITLE_AND_ALBUM = 2,
    PLAYLIST_VIEWER_ENTRY_SHOW_ID3_TITLE = 3
};

#ifdef HAVE_CROSSFADE
enum {
    CROSSFADE_ENABLE_OFF = 0,
    CROSSFADE_ENABLE_AUTOSKIP,
    CROSSFADE_ENABLE_MANSKIP,
    CROSSFADE_ENABLE_SHUFFLE,
    CROSSFADE_ENABLE_SHUFFLE_OR_MANSKIP,
    CROSSFADE_ENABLE_ALWAYS,
};
#endif

enum {
    FOLDER_ADVANCE_OFF = 0,
    FOLDER_ADVANCE_NEXT,
    FOLDER_ADVANCE_RANDOM,
};

/* repeat mode options */
enum
{
    REPEAT_OFF = 0,
    REPEAT_ALL,
    REPEAT_ONE,
    REPEAT_SHUFFLE,
#ifdef AB_REPEAT_ENABLE
    REPEAT_AB,
#endif
    NUM_REPEAT_MODES
};

/* Shuffle: the list's songs at random, or its albums, each in order */
enum
{
    SHUFFLE_OFF = 0,
    SHUFFLE_SONGS,
    SHUFFLE_ALBUMS,
};

/* single mode options */
enum {
    SINGLE_MODE_OFF = 0,
    SINGLE_MODE_TRACK,
    SINGLE_MODE_ALBUM,
    SINGLE_MODE_ALBUM_ARTIST,
    SINGLE_MODE_ARTIST,
    SINGLE_MODE_COMPOSER,
    SINGLE_MODE_GROUPING,
    SINGLE_MODE_GENRE,
    SINGLE_MODE_PLAYLIST,
};

enum
{
    QUEUE_HIDE = 0,
    QUEUE_SHOW_AT_TOPLEVEL,
    QUEUE_SHOW_IN_SUBMENU
};

#ifdef HAVE_ALBUMART
enum
{
    AA_OFF = 0,
    AA_PREFER_EMBEDDED,
    AA_PREFER_IMAGE_FILE
};
#endif

enum
{
    TAGCACHE_RAM_OFF = 0,
    TAGCACHE_RAM_ON = 1,
    TAGCACHE_RAM_QUICK = 2
};

/* dir filter options */
/* Note: Any new filter modes need to be added before NUM_FILTER_MODES.
 *       Any new rockbox browse filter modes (accessible through the menu)
 *       must be added after NUM_FILTER_MODES. */
enum { SHOW_ALL, SHOW_SUPPORTED, SHOW_MUSIC, SHOW_PLAYLIST, SHOW_ID3DB,
       NUM_FILTER_MODES,
       SHOW_WPS, SHOW_RWPS, SHOW_FMS, SHOW_RFMS, SHOW_SBS, SHOW_RSBS, SHOW_FMR, SHOW_CFG,
       SHOW_LNG, SHOW_MOD, SHOW_FONT, SHOW_PLUGINS, SHOW_M3U, SHOW_WRS, SHOW_RWRS};

/* file and dir sort options */
enum { SORT_ALPHA, SORT_DATE, SORT_DATE_REVERSED, SORT_TYPE, /* available as settings */
       SORT_ALPHA_REVERSED, SORT_TYPE_REVERSED, SORT_AS_FILE }; /* internal use only */
enum { SORT_INTERPRET_AS_DIGIT, SORT_INTERPRET_AS_NUMBER };

/* recursive dir insert options */
enum { RECURSE_OFF, RECURSE_ON, RECURSE_ASK };

/* show path types */
enum { SHOW_PATH_OFF = 0, SHOW_PATH_CURRENT, SHOW_PATH_FULL };

/* scrollbar visibility/position */
enum { SCROLLBAR_OFF = 0, SCROLLBAR_LEFT, SCROLLBAR_RIGHT };

/* autoresume settings */
enum { AUTORESUME_NEXTTRACK_NEVER = 0, AUTORESUME_NEXTTRACK_ALWAYS,
       AUTORESUME_NEXTTRACK_CUSTOM};

/* Alarm settings */
#ifdef HAVE_RTC_ALARM
enum {  ALARM_START_WPS = 0,
#if CONFIG_TUNER
        ALARM_START_FM,
#endif
#ifdef HAVE_RECORDING
        ALARM_START_REC,
#endif
        ALARM_START_COUNT
    };
#if CONFIG_TUNER && defined(HAVE_RECORDING)
#define ALARM_SETTING_TEXT "wps,fm,rec"
#elif CONFIG_TUNER
#define ALARM_SETTING_TEXT "wps,fm"
#elif defined(HAVE_RECORDING)
#define ALARM_SETTING_TEXT "wps,rec"
#endif

#endif /* HAVE_RTC_ALARM */

/* Keyclick stuff */

 /* Not really a setting but several files should stay synced */
#define KEYCLICK_DURATION 2

/* Wake Screen, what a press does with the screen dark: Stock, it acts and
   lights the screen, whatever it is; Wheel & Buttons, it lights it, the first
   press only that if so set (bl_filter_first_keypress), Play working unseen;
   Select & Menu, those alone light it, the music's buttons and Now Playing's
   volume working unseen. In the list's order; config.cfg has them by word */
#define WAKE_STOCK       0
#define WAKE_ANY         1
#define WAKE_SELECT_MENU 2

/* Return to Now Playing: never, as the screen goes dark, or once it has been
   dark 10 or 30 s */
#define RETURN_WPS_NO     0
#define RETURN_WPS_AT_OFF 1
#define RETURN_WPS_OFF_10 2
#define RETURN_WPS_OFF_30 3

/* Cover Flow, Search, Playlists, Artists, Albums, Songs, Podcasts, Genres,
   Composers, Audiobooks, Compilations: each one shown in Music or not
   (tagtree.c). Compilations last, as it came last, though Music has it after
   Albums: config.cfg names each, and the others keep their numbers */
#define MUSIC_SECTIONS 11
#define MUSIC_SECTION_COMPILATIONS 10
/* the rows of Settings > Main Menu: Music, its sections, Photos, Extras,
   Shuffle Songs */
enum {
    MAIN_MENU_MUSIC,
    MAIN_MENU_SECTION, /* the first of MUSIC_SECTIONS */
    MAIN_MENU_PHOTOS = MAIN_MENU_SECTION + MUSIC_SECTIONS,
    MAIN_MENU_EXTRAS,
    MAIN_MENU_SHUFFLE_SONGS,
    MAIN_MENU_ROWS
};

/* the rows of Settings > Now Playing Menu: those of the menu held Select
   opens over Now Playing, in its order (onplay.c) */
enum {
    WPS_MENU_COVER_FLOW,
    WPS_MENU_GO_TO_ARTIST,
    WPS_MENU_GO_TO_ALBUM,
    WPS_MENU_SHUFFLE,
    WPS_MENU_REPEAT,
    WPS_MENU_CURRENT_PLAYLIST,
    WPS_MENU_ON_THE_GO,
    WPS_MENU_VOLUME_LIMIT,
    WPS_MENU_EQ,
    WPS_MENU_SOUND_CHECK,
    WPS_MENU_BRIGHTNESS,
    WPS_MENU_COVER_COLOURS,
    WPS_MENU_DARK_THEME,
    WPS_MENU_NIGHT_MODE,
    WPS_MENU_INSTANT_MIX,
    WPS_MENU_ROWS
};

/** virtual pointer stuff.. move to another .h maybe? **/
/* These define "virtual pointers", which could either be a literal string,
   or a mean a string ID if the pointer is in a certain range.
   This helps to save space for menus and options.

   While using 0 as the base address is fastest/simplest,
   it could result in a nullptr when ID==0 which C compilers try to
   helpfully "optimize" away.

   NOTE:  VIRT_PTR must point at an *invalid* address in the target
          memory map!
*/

#define VIRT_SIZE 0xFFFF /* more than enough for our string ID range */
#if defined(CPU_S5L87XX)
/* 256K IRAM at 0x0 */
#define VIRT_PTR ((unsigned char*)0x40000)
#elif CONFIG_CPU==DM320 || CONFIG_CPU == RK27XX
/* 4K of IRAM at 0x0 */
#define VIRT_PTR ((unsigned char*)0x4000)
#elif defined(CPU_TCC780X)
/* 1K of IRAM at 0x0 */
#define VIRT_PTR ((unsigned char*)0x1000)
#elif CONFIG_CPU == S3C2440 || defined(CPU_PP) || CONFIG_CPU==IMX31L
/* up to 64MB of DRAM at 0x0 */
#define VIRT_PTR ((unsigned char*)0x4000000)
#elif CONFIG_CPU == STM32H743
/* 64k ITCM at 0x0 */
#define VIRT_PTR ((unsigned char*)0x10000)
#else
/* offset from 0x0 slightly */
#define VIRT_PTR ((unsigned char*)sizeof(char*))
#endif

/* form a "virtual pointer" out of a language ID */
#define ID2P(id) (VIRT_PTR + id)

/* resolve a pointer which could be a virtualized ID or a literal */
#define P2STR(p) (char *)((p>=VIRT_PTR && p<VIRT_PTR+VIRT_SIZE) ? str(p-VIRT_PTR) : p)

/* get the string ID from a virtual pointer, -1 if not virtual */
#define P2ID(p) ((p>=VIRT_PTR && p<VIRT_PTR+VIRT_SIZE) ? p-VIRT_PTR : -1)

/* !defined(HAVE_LCD_COLOR) implies HAVE_LCD_CONTRAST with default 40.
   Explicitly define HAVE_LCD_CONTRAST in config file for newer ports for
   simplicity. */



/** function prototypes **/
void reset_runtime(void);
void update_runtime(void);
void zero_runtime(void);
void settings_load(void) INIT_ATTR;
/* there were no settings to load: the iPod's first start, or after they were deleted */
bool settings_first_start(void);
bool settings_load_config(const char* file, bool apply);

/* of the settings as they are in memory now, saved or not: unequal after
   any change of one */
uint32_t settings_crc(void);
void status_save(bool force);
int settings_save(void);

/* defines for the options paramater */
enum {
    SETTINGS_SAVE_CHANGED = 0,
    SETTINGS_SAVE_ALL,
    SETTINGS_SAVE_THEME,
    SETTINGS_SAVE_SOUND,
#ifdef HAVE_RECORDING
    SETTINGS_SAVE_RECPRESETS,
#endif
    SETTINGS_SAVE_EQPRESET,
    SETTINGS_SAVE_RESUMEINFO,
};
bool settings_save_config(int options);

struct settings_list;
struct filename_setting;
void reset_setting(const struct settings_list *setting, void *var);
void settings_reset(void);
void sound_settings_apply(void);

/* call this after loading a .wps/.rwps or other skin files, so that the
 * skin buffer is reset properly
 */
void settings_apply_skins(void);

void settings_apply(bool read_disk);
void settings_apply_pm_range(void);
#if defined(HAVE_BACKLIGHT) && CONFIG_CHARGING
/* the timeout on external power from Backlight's and Always On When
   Charging's values, which may be ones being chosen, to the backlight and
   to backlight_timeout_plugged */
void settings_backlight_plugged(int timeout, bool always_on);
#endif
#ifdef HAVE_IDLE_SLEEP
/* Turn Off After Sleep's choice to the power management */
void sleep_poweroff_apply(int choice);
#endif
#ifdef HAVE_COMPOSITE_VIDEO_OUT
void settings_apply_videoout(int mode);
#endif
void settings_display(void);

enum optiontype { RB_INT, RB_BOOL };

const struct settings_list* find_setting(const void* variable);
const struct settings_list* find_setting_by_cfgname(const char* name);
bool cfg_int_to_string(const struct settings_list *setting, int val, char* buf, int buf_len);
bool cfg_string_to_int(const struct settings_list *setting, int* out, const char* str);
void cfg_to_string(const struct settings_list *setting, char* buf, int buf_len);
bool string_to_cfg(const char *name, char* value, bool *theme_changed);

bool copy_filename_setting(char *buf, size_t buflen, const char *input,
                           const struct filename_setting *fs);
bool set_bool_options(const char* string, const bool* variable,
                      const char* yes_str, int yes_voice,
                      const char* no_str, int no_voice,
                      void (*function)(bool));

bool set_bool(const char* string, const bool* variable);
bool set_int(const unsigned char* string, const char* unit, int voice_unit,
             const int* variable,
             void (*function)(int), int step, int min, int max,
             const char* (*formatter)(char*, size_t, int, const char*) );

/* use this one if you need to create a lang from the value (i.e with TALK_ID()) */
bool set_int_ex(const unsigned char* string, const char* unit, int voice_unit,
             const int* variable,
             void (*function)(int), int step, int min, int max,
             const char* (*formatter)(char*, size_t, int, const char*),
             int32_t (*get_talk_id)(int, int));

void set_file(const char* filename, char* setting);

bool set_option(const char* string, const void* variable, enum optiontype type,
                const struct opt_items* options, int numoptions, void (*function)(int));

const char* setting_get_cfgvals(const struct settings_list *setting);

/** global_settings and global_status struct definitions **/

struct system_status
{
    int volume;     /* audio output volume in decibels range depends on the dac */
    int resume_index;  /* index in playlist (-1 for no active resume) */
    uint32_t resume_crc32; /* crc32 of the name of the file */
    uint32_t resume_elapsed; /* elapsed time in last file */
    uint32_t resume_offset; /* byte offset in mp3 file */
#ifdef HAVE_PITCHCONTROL
    int32_t resume_pitch;
    int32_t resume_speed;
#endif
    int runtime;       /* current runtime since last charge */
    int topruntime;    /* top known runtime */
#ifdef HAVE_DIRCACHE
    int dircache_size;      /* directory cache structure last size, 22 bits */
#endif
#if CONFIG_TUNER
    int last_frequency;  /* Last frequency for resuming, in FREQ_STEP units,
                            relative to MIN_FREQ */
#endif
    int last_screen;
    int last_browser;
    int  viewer_icon_count;
    int last_volume_change; /* tick the last volume change happened. skins use this */
    int font_id[NB_SCREENS]; /* font id of the settings font for each screen */

    int resume_modified; /* playlist is modified (=> warn before erase) */
    char browse_last_folder[MAX_PATH];/* only saved if keep_directory = true */
    char resume_file[MAX_PATH]; /* the file at resume_index, of resume_crc32:
                                   see playlist_resume_file() */
};

#ifdef HAVE_PITCHCONTROL
/* The fastest a podcast or an audiobook is offered at, in per cent: 200, 175,
   150 or 125. Their settings' values, config.cfg's names and Now Playing's
   row of speeds all end here. */
#define SPEECH_SPEED_TOP 200
/* a podcast's speeds start at the normal one, an audiobook's a step under it */
#define PODCAST_SPEEDS   ((SPEECH_SPEED_TOP - 100) / 25 + 1)
#define AUDIOBOOK_SPEEDS (PODCAST_SPEEDS + 1)
#endif

struct user_settings
{
    /* audio settings */
    int balance;    /* stereo balance: -100 - +100 -100=left  0=bal +100=right  */
    int bass;       /* bass boost/cut in decibels                               */
    int treble;     /* treble boost/cut in decibels                             */
    int channel_config; /* Stereo, Mono, Custom, Mono left, Mono right, Karaoke */
    int stereo_width; /* 0-255% */

#ifdef AUDIOHW_HAVE_BASS_CUTOFF
    int bass_cutoff;
#endif
#ifdef AUDIOHW_HAVE_TREBLE_CUTOFF
    int treble_cutoff;
#endif

#ifdef HAVE_CROSSFADE
    /* Crossfade */
    int crossfade;     /* Enable crossfade (0=off, 1=shuffle, 2=trackskip,
                                            3=shuff&trackskip, 4=always) */
    int crossfade_fade_in_delay;      /* Fade in delay (0-15s)             */
    int crossfade_fade_out_delay;     /* Fade out delay (0-15s)            */
    int crossfade_fade_in_duration;   /* Fade in duration (0-15s)          */
    int crossfade_fade_out_duration;  /* Fade out duration (0-15s)         */
    int crossfade_fade_out_mixmode;   /* Fade out mode (0=crossfade,1=mix) */
#endif

    /* Replaygain */
    struct replaygain_settings replaygain_settings;

    /* Crossfeed */
    int crossfeed;                              /* crossfeed type */
    unsigned int crossfeed_direct_gain;         /* dB x 10 */
    unsigned int crossfeed_cross_gain;          /* dB x 10 */
    unsigned int crossfeed_hf_attenuation;      /* dB x 10 */
    unsigned int crossfeed_hf_cutoff;           /* Frequency in Hz */

    /* EQ */
    bool eq_enabled;            /* Enable equalizer */
    unsigned int eq_precut;     /* dB */
    struct eq_band_setting eq_band_settings[EQ_NUM_BANDS]; /* for each band */
    int eq_preset;              /* the EQ's preset by its id (eq_menu.c), or 0 */

    /* Misc. swcodec */
    int  beep;              /* system beep volume when changing tracks etc. */
    int  keyclick;          /* keyclick volume */
    int  keyclick_repeats;  /* keyclick on repeats */
    bool dithering_enabled;
#ifdef HAVE_PITCHCONTROL
    bool timestretch_enabled;
#endif

#ifdef HAVE_RECORDING
    int rec_format;    /* record format index */
    int rec_mono_mode; /* how to create mono: L, R, L+R */

    /* Encoder Settings Start - keep these together */
    struct mp3_enc_config     mp3_enc_config;
#if 0 /* These currently contain no members but their places in line
         should be held */
    struct aiff_enc_config    aiff_enc_config;
    struct wav_enc_config     wav_enc_config;
    struct wavpack_enc_config wavpack_enc_config;
#endif
    /* Encoder Settings End */

    int rec_source;    /* 0=mic, 1=line, 2=S/PDIF, 2 or 3=FM Radio */
    int rec_frequency; /* 0 = 44.1kHz (depends on target)
                          1 = 48kHz
                          2 = 32kHz
                          3 = 22.05kHz
                          4 = 24kHz
                          5 = 16kHz */
    int rec_channels;  /* 0=Stereo, 1=Mono */

    int rec_mic_gain;   /* depends on target */
    int rec_left_gain;  /* depends on target */
    int rec_right_gain; /* depends on target */
    bool peak_meter_clipcounter; /* clipping count indicator */
    bool rec_editable; /* true means that the bit reservoir is off */

    /* note: timesplit setting is not saved */
    int rec_timesplit;  /* IN MINUTES 0 = off */
    int rec_sizesplit; /* 0 = off,
                          1 = 5MB, 2 = 10MB, 3 = 15MB, 4 = 32MB
                          5 = 64MB, 6 = 75MB, 7 = 100MB, 8 = 128MB
                          9 = 256MB, 10= 512MB, 11= 650MB, 12= 700MB,
                          13= 1GB, 14 = 1.5GB 15 = 1.75MB*/
    int rec_split_type; /* split/stop */
    int rec_split_method; /* time/filesize */

    int rec_prerecord_time; /* In seconds, 0-30, 0 means OFF */
    char rec_directory[MAX_PATHNAME+1];
    int cliplight; /* 0 = off
                      1 = main lcd
                      2 = main and remote lcd
                      3 = remote lcd */

    int rec_start_thres_db;
    int rec_start_thres_linear;
    int rec_start_duration; /* index of trig_durations */
    int rec_stop_thres_db;
    int rec_stop_thres_linear;
    int rec_stop_postrec;
    int rec_stop_gap;       /* index of trig_durations */
    int rec_trigger_mode;   /* see TRIG_MODE_XXX constants */
    int rec_trigger_type;   /* what to do when trigger released */
#ifdef HAVE_HISTOGRAM
    int histogram_interval; /* recording peakmeter histogram */
#endif

#ifdef HAVE_AGC
    int rec_agc_preset_mic; /* AGC mic preset modes:
                             0 = Off
                             1 = Safety (clip)
                             2 = Live (slow)
                             3 = DJ-Set (slow)
                             4 = Medium
                             5 = Voice (fast) */
    int rec_agc_preset_line; /* AGC line-in preset modes:
                              0 = Off
                              1 = Safety (clip)
                              2 = Live (slow)
                              3 = DJ-Set (slow)
                              4 = Medium
                              5 = Voice (fast) */
    int rec_agc_maxgain_mic;  /* AGC maximum mic gain */
    int rec_agc_maxgain_line; /* AGC maximum line-in gain */
    int rec_agc_cliptime;     /* 0.2, 0.4, 0.6, 0.8, 1s */
#endif
#endif /* HAVE_RECORDING */

#if CONFIG_TUNER
    int fm_region;
    bool fm_force_mono;  /* Forces Mono mode if true */
    unsigned char fmr_file[MAX_FILENAME+1]; /* last fmr preset */
    unsigned char fms_file[MAX_FILENAME+1];  /* last fms */
#ifdef HAVE_REMOTE_LCD
    unsigned char rfms_file[MAX_FILENAME+1];  /* last remote-fms */
#endif
#endif /* CONFIG_TUNER */
#if defined(HAVE_RDS_CAP) && defined(CONFIG_RTC)
    bool sync_rds_time; /* use RDS time to set the clock */
#endif

    /* misc options */
#ifndef HAVE_WHEEL_ACCELERATION
    int list_accel_start_delay; /* ms before we start increaseing step size */
    int list_accel_wait; /* ms between increases */
#endif

#ifdef HAVE_TOUCHPAD_SENSITIVITY_SETTING
    int touchpad_sensitivity;
#endif

#ifdef HAVE_TOUCHPAD_DEADZONE
    int touchpad_deadzone;
#endif

    int  pause_rewind; /* time in s to rewind when pausing */
#if defined(HAVE_HEADPHONE_DETECTION) || defined(HAVE_LINEOUT_DETECTION)
    int  unplug_mode; /* pause on headphone unplug */
    bool unplug_autoresume; /* disable auto-resume if no phones */
#endif

#ifdef HAVE_QUICKSCREEN
    const struct settings_list *qs_items[QUICKSCREEN_ITEM_COUNT];
#endif

    int timeformat;    /* time format: 0=24 hour clock, 1=12 hour clock */

#ifdef HAVE_DISK_STORAGE
    int disk_spindown; /* time until disk spindown, in seconds (0=off) */
    int buffer_margin; /* audio buffer watermark margin, in seconds */
#endif

    int dirfilter;     /* 0=display all, 1=only supported, 2=only music,
                          3=dirs+playlists, 4=ID3 database */
    int show_filename_ext; /* show filename extensions in file browser?
                              0 = no, 1 = yes, 2 = only unknown 0 */
    int default_codepage;   /* set default codepage for tag conversion */
    bool hold_lr_for_scroll_in_list; /* hold L/R scrolls the list left/right */
    bool play_selected; /* Plays selected file even in shuffle mode */
    int single_mode;    /* single mode - stop after every track, album, album artist,
                           artist, composer, work, or genre */
    bool party_mode;    /* party mode - unstoppable music */
    bool cuesheet;
    bool car_adapter_mode; /* 0=off 1=on */
    int car_adapter_mode_delay; /* delay before resume,  in seconds*/
    int start_in_screen;
#if defined(HAVE_RTC_ALARM) && \
    (defined(HAVE_RECORDING) || CONFIG_TUNER)
    int alarm_wake_up_screen;
#endif
    int ff_rewind_min_step; /* FF/Rewind minimum step size */
    int ff_rewind_accel; /* FF/Rewind acceleration (in seconds per doubling) */

    int peak_meter_release;   /* units per read out */
    int peak_meter_hold;      /* hold time for peak meter in 1/100 s */
    int peak_meter_clip_hold; /* hold time for clips */
    bool peak_meter_dbfs;     /* show linear or dbfs values */
    int peak_meter_min; /* range minimum */
    int peak_meter_max; /* range maximum */

    unsigned char wps_file[MAX_FILENAME+1];  /* last wps */
    unsigned char sbs_file[MAX_FILENAME+1];  /* last statusbar skin */
#ifdef HAVE_REMOTE_LCD
    unsigned char rwps_file[MAX_FILENAME+1];  /* last remote-wps */
    unsigned char rsbs_file[MAX_FILENAME+1];  /* last remote statusbar skin */
#endif
    unsigned char lang_file[MAX_FILENAME+1]; /* last language */
    unsigned char playlist_catalog_dir[MAX_PATHNAME+1];
    int skip_length; /* skip length */
    int max_files_in_dir; /* Max entries in directory (file browser) */
    int max_files_in_playlist; /* Max entries in playlist */
    int volume_type;   /* how volume is displayed: 0=graphic, 1=percent */
    int battery_display; /* how battery is displayed: 0=graphic, 1=percent */
    bool show_icons;   /* 0=hide 1=show */
    int statusbar;    /* STATUSBAR_* enum values */
#ifdef HAVE_REMOTE_LCD
    int remote_statusbar;
#endif

    int scrollbar;    /* SCROLLBAR_* enum values */
    int scrollbar_width;
    int list_text_padding; /* pixels left of the text of list items */

#ifdef HAVE_TOUCHSCREEN
    int list_line_padding;
#endif
#if LCD_DEPTH > 1
    int list_separator_height; /* -1=auto (== 1 currently), 0=disabled, X=height in pixels */
    int list_separator_color;
#endif
    /* goto current song when exiting WPS */
    bool browse_current; /* 1=goto current song,
                            0=goto previous location */
    bool scroll_paginated; /* 0=dont 1=do */
    bool list_wraparound;  /* wrap around to opposite end of list when scrolling */
    int  list_order;       /* order for numeric lists (ascending or descending) */
    int  scroll_speed;     /* long texts scrolling speed: 1-30 */
    int  bidir_limit;      /* bidir scroll length limit */
    int  scroll_delay;     /* delay (in 1/10s) before starting scroll */
    int  scroll_step;      /* pixels to advance per update */

    /* auto bookmark settings */
    int autoloadbookmark;   /* auto load option: 0=off, 1=ask, 2=on */
    int autocreatebookmark; /* auto create option: 0=off, 1=ask, 2=on */
    bool autoupdatebookmark;/* auto update option */
    int usemrb;             /* use MRB list: 0=No, 1=Yes, 2=One per playlist,
                                             3=One per playlist and track */

#ifdef HAVE_DIRCACHE
    bool dircache;          /* enable directory cache */
#endif
#ifdef HAVE_TAGCACHE
#ifdef HAVE_TC_RAMCACHE
    int tagcache_ram;        /* load tagcache to ram: 1=on, 2=quick (ignore dircache) */
#endif
    bool tagcache_autoupdate; /* automatically keep tagcache in sync? */
    bool autoresume_enable;   /* enable auto-resume feature? */
    int autoresume_automatic; /* resume next track? 0=never, 1=always,
                                 2=custom */
    unsigned char autoresume_paths[MAX_PATHLIST+1]; /* colon-separated list */
    bool runtimedb;           /* runtime database active? */
    unsigned char tagcache_scan_paths[MAX_PATHLIST+1];
    unsigned char tagcache_db_path[MAX_PATHNAME+1];
#endif /* HAVE_TAGCACHE */

#if LCD_DEPTH > 1
    unsigned char backdrop_file[MAX_PATHNAME+1];  /* backdrop bitmap file */
#endif

#ifdef HAVE_LCD_COLOR
    int bg_color; /* background color native format */
    int fg_color; /* foreground color native format */
    int lss_color; /* background color for the selector or start color for the gradient */
    int lse_color; /* end color for the selector gradient */
    int lst_color; /* color of the text for the selector */
    /* the theme's edges on the gradient selector: Classic's top row of its
       dark end, or the look's bevel (line.c selection_gradient()) */
    bool list_selector_bevel;
    bool list_selector_chevron; /* chevron on a selected item that leads to more */
    unsigned char colors_file[MAX_FILENAME+1];
#endif

    /* playlist/playback settings */
    int  repeat_mode; /* 0=off 1=repeat all 2=repeat one 3=shuffle 4=ab */
    int  next_folder; /* move to next folder */
    bool constrain_next_folder; /* whether next_folder is constrained to
                                   directories within start_directory */
    int  recursive_dir_insert; /* should directories be inserted recursively */
    bool fade_on_stop; /* fade on pause/unpause/stop */
    int  playlist_shuffle; /* SHUFFLE_OFF, SHUFFLE_SONGS, SHUFFLE_ALBUMS */
    /* with Shuffle on, an album played from Music or Cover Flow plays in its
       order; songs, playlists and the rest still shuffle */
    bool albums_in_order;
    bool warnon_erase_dynplaylist; /* warn when erasing dynamic playlist */
    bool keep_current_track_on_replace_playlist;
    bool show_shuffled_adding_options; /* whether to display options for adding shuffled tracks to dynamic playlist */
    int show_queue_options; /* how and whether to display options to queue tracks */
#ifdef HAVE_ALBUMART
    int album_art; /* switch off album art display or choose preferred source */
#endif
    bool rewind_across_tracks;

    /* playlist viewer settings */
    bool playlist_viewer_icons; /* display icons on viewer */
    bool playlist_viewer_indices; /* display playlist indices on viewer */
    int playlist_viewer_track_display; /* how to display tracks in viewer */

    /* voice UI settings */
    bool talk_menu; /* enable voice UI */
    int talk_dir; /* voiced directories mode: 0=off 1=number 2=spell */
    bool talk_dir_clip; /* use directory .talk clips */
    int talk_file; /* voice file mode: 0=off, 1=number, 2=spell */
    bool talk_file_clip; /* use file .talk clips */
    bool talk_filetype; /* say file type */
    bool talk_battery_level;
    int  talk_mixer_amp; /* Relative volume of voices, MIX_AMP_MPUTE->MIX_AMP_UNITY */

    /* file browser sorting */
    bool sort_case; /* dir sort order: 0=case insensitive, 1=sensitive */
    int sort_dir;   /* 0=alpha, 1=date (old first), 2=date (new first) */
    int sort_file;  /* 0=alpha, 1=date, 2=date (new first), 3=type */
    int sort_playlists; /* in playlist catalog 0=alpha, 1=date, 2=date (new first) */
    int interpret_numbers; /* true=strnatcmp, false=strcmp */

    /* power settings */
    int poweroff;   /* idle power off timer */
#if BATTERY_CAPACITY_INC > 0
    int battery_capacity; /* in mAh */
#endif
#ifdef HAVE_SPDIF_POWER
    bool spdif_enable; /* S/PDIF power on/off */
#endif
#ifdef HAVE_USB_CHARGING_ENABLE
    int usb_charging;
#endif
    /* device settings */
#ifdef HAVE_LCD_CONTRAST
    int contrast;   /* lcd contrast */
#endif

#ifdef HAVE_LCD_INVERT
    bool invert;    /* invert display */
#endif
#ifdef HAVE_LCD_FLIP
    bool flip_display; /* turn display (and button layout) by 180 degrees */
#endif
    int  cursor_style; /* style of the selection cursor */
    int  screen_scroll_step;
    int  show_path_in_browser; /* 0=off, 1=current directory, 2=full path */
    bool offset_out_of_view;
    bool disable_mainmenu_scrolling;
    unsigned char icon_file[MAX_FILENAME+1];
    unsigned char viewers_icon_file[MAX_FILENAME+1];
    unsigned char font_file[MAX_FILENAME+1]; /* last font */
    int glyphs_to_cache; /* default font allocation size in glyphs */
#ifdef HAVE_REMOTE_LCD
    unsigned char remote_font_file[MAX_FILENAME+1]; /* last font */
#endif
    unsigned char kbd_file[MAX_FILENAME+1];  /* last keyboard */
    int  backlight_timeout;  /* backlight off timeout:  -1=never,
                                0=always, or time in seconds */
    bool caption_backlight; /* turn on backlight at end and start of track */
    bool bl_filter_first_keypress;   /* filter first keypress when dark? */
    int  wake_screen; /* with the screen dark: WAKE_STOCK, _ANY or _SELECT_MENU */
    int  return_to_wps; /* the screen gone dark during music opens Now Playing:
                           RETURN_WPS_* */
#if CONFIG_CHARGING
    /* on external power: not a row of its own but backlight_timeout, or 0
       (always on) with backlight_always_on_charging, set as either changes
       and by settings_apply() (settings_backlight_plugged()); plugins'
       helpers put it back */
    int backlight_timeout_plugged;
#endif
#ifndef HAS_BUTTON_HOLD
    bool bt_selective_softlock_actions;
    int bt_selective_softlock_actions_mask;
#endif
#ifdef HAVE_BACKLIGHT
    bool bl_selective_actions; /* backlight disable on some actions */
    int  bl_selective_actions_mask;/* mask of actions that will not enable backlight */
    int backlight_on_button_hold; /* what to do with backlight when hold
                                     switch is on; with a Hold switch,
                                     Settings > Dark on Hold: 0 Off, 1 On */
#ifdef HAVE_LCD_SLEEP_SETTING
    int lcd_sleep_after_backlight_off; /* Keep Picture: the seconds the LCD
                                          stays awake after the backlight has
                                          gone out, 0 none, -1 until the
                                          iPod's sleep */
#endif
#endif /* HAVE_BACKLIGHT */

#if defined(HAVE_BACKLIGHT_FADING_INT_SETTING)
    int backlight_fade_in;  /* backlight fade in timing: 0..3 */
    int backlight_fade_out; /* backlight fade in timing: 0..7 */
#elif defined(HAVE_BACKLIGHT_FADING_BOOL_SETTING)
    bool backlight_fade_in;
    bool backlight_fade_out;
#endif
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
    int brightness;
    int cover_colours; /* Now Playing takes colours from the cover: COVER_COLOURS_* */
    int status_icons; /* what of the status bar takes them: STATUS_ICONS_* */
    bool angled_cover; /* Now Playing's cover turned away, as on an iPod classic */

    bool dark_theme;
    bool night_mode;
    /* what it does */
    bool night_dark;
    bool night_silent;
    bool night_dim;
    int night_brightness;
    bool night_limit;
    int night_volume;
    bool night_schedule;
    int night_start, night_end; /* minutes of the day */
    /* where it stands: not shown */
    bool night_was_in;          /* in its hours when last looked at */
    int night_seen;             /* then, in minutes */
    int night_changed;          /* what it has changed, of which the old values: */
    int night_old_keyclick;
    bool night_old_keyclick_hw;
    int night_old_brightness;
    int night_old_limit;
    int night_old_volume;
#endif
#ifdef HAVE_COMPOSITE_VIDEO_OUT
    int composite_video_output;
#endif

#ifdef HAVE_REMOTE_LCD
    /* remote lcd */
    int  remote_contrast;          /* lcd contrast:       0-63 0=low 63=high */
    int  remote_backlight_timeout; /* backlight off timeout:  -1=never,
                                      0=always, or time in seconds */
    int  remote_backlight_timeout_plugged;
    int  remote_scroll_speed;      /* long texts scrolling speed: 1-30 */
    int  remote_scroll_delay;      /* delay (in 1/10s) before starting scroll */
    int  remote_scroll_step;       /* pixels to advance per update */
    int  remote_bidir_limit;       /* bidir scroll length limit */
    bool remote_invert;            /* invert display */
    bool remote_flip_display;      /* turn display (and button layout) by 180 degrees */
    bool remote_caption_backlight; /* turn on backlight at end and start of track */
    bool remote_bl_filter_first_keypress; /* filter first remote keypress when remote dark? */
    unsigned char remote_icon_file[MAX_FILENAME+1];
    unsigned char remote_viewers_icon_file[MAX_FILENAME+1];
#ifdef HAS_REMOTE_BUTTON_HOLD
    int remote_backlight_on_button_hold; /* what to do with remote backlight when hold
                                            switch is on */
#endif
#ifdef HAVE_REMOTE_LCD_TICKING
    bool remote_reduce_ticking; /* 0=normal operation,
                                   1=EMI reduce on with cost more CPU. */
#endif
#endif /* HAVE_REMOTE_LCD */

#ifdef HAVE_BUTTON_LIGHT
    int buttonlight_timeout;
#endif
#ifdef HAVE_BUTTONLIGHT_BRIGHTNESS
    int buttonlight_brightness;
#endif

#ifdef IPOD_ACCESSORY_PROTOCOL
    int serial_bitrate; /* 0=auto 1=9600 2=19200 3=38400 4=57600 */
#endif
#ifdef HAVE_ACCESSORY_SUPPLY
    bool accessory_supply; /* 0=off 1=on, accessory power supply for iPod */
#endif
#ifdef HAVE_LINEOUT_POWEROFF
    bool lineout_active;
#endif

#ifdef HAVE_SPEAKER
    int speaker_mode; /* 0: off, 1: on, 2: auto (only if headphone detection) */
#endif /* HAVE_SPEAKER */
    bool prevent_skip;

#ifdef HAVE_TOUCHSCREEN
    int touch_mode;
    bool touch_enable_flick_shortcuts;
    struct touchscreen_parameter ts_calibration_data;
    struct list_kinetic_scroll_settings kinetic_scroll_accel;
    struct list_kinetic_scroll_settings kinetic_scroll_brake;
    struct list_kinetic_scroll_settings kinetic_scroll_decel;
    struct list_kinetic_scroll_settings kinetic_scroll_press;
#endif

#ifdef HAVE_PITCHCONTROL
    /* pitch screen settings */
    bool pitch_mode_semitone;
    bool pitch_mode_timestretch;
#endif
    /* If values are just added to the end, no need to bump plugin API
       version. */
    /* new stuff to be added at the end */

#ifdef USB_ENABLE_HID
    bool usb_hid;
    int usb_keypad_mode;
#endif

#if defined(USB_ENABLE_AUDIO) || defined(HAVE_HOST_USB_AUDIO)
    int usb_audio;
#endif

#if defined(USB_ENABLE_STORAGE) && defined(HAVE_MULTIDRIVE)
    bool usb_skip_first_drive;
#endif

    unsigned char ui_vp_config[64]; /* viewport string for the lists */
#ifdef HAVE_REMOTE_LCD
    unsigned char remote_ui_vp_config[64]; /* viewport string for the remote lists */
#endif

    struct compressor_settings compressor_settings;

    int sleeptimer_duration; /* In minutes; 0=off */
    bool sleeptimer_on_startup;
    bool keypress_restarts_sleeptimer;

    bool show_shutdown_message; /* toggle whether display lights up and displays message
                                when shutting down */

#ifdef HAVE_MORSE_INPUT
    bool morse_input; /* text input method setting */
#endif

#ifdef HAVE_HOTKEY
    /* hotkey assignments - acceptable values are in
       hotkey_action enum in onplay.h */
    int hotkey_tree;
#endif
    /* WPS context assignments - acceptable values are in
       hotkey_action enum in onplay.h */
    int context_wps;
    /* When resuming playback (after a stop), rewind this number of seconds */
    int resume_rewind;
    bool coverflow_pause; /* Cover Flow pauses the music while it's open */
    bool instant_mix; /* a song from Songs or Search plays its Instant Mix */
    /* how a mix keeps to its first song's styles: MIXPICK_GENRE_OFF,
       _BALANCED or _STRICT (instant_mix_file.h), from a version 2 file */
    int instant_mix_genre;
    bool smart_search; /* Search greys the letters no name goes on with */
#ifdef HAVE_TAGCACHE
    /* Settings > Music Menu: the sections shown in Music, in its order
       (tagtree_section_lang) */
    bool music_menu_show[MUSIC_SECTIONS];
    /* Settings > Main Menu: what is in the main menu, as on a stock iPod */
    bool main_menu_show[MAIN_MENU_ROWS];
#endif
    /* Settings > Now Playing Menu: what the menu held Select opens there has */
    bool wps_menu_show[WPS_MENU_ROWS];
#ifdef HAVE_PITCHCONTROL
    int audiobook_speed; /* 0 is 0.75x, 1 normal, then by 0.25x */
#endif

#ifdef AUDIOHW_HAVE_DEPTH_3D
    int depth_3d;
#endif

#ifdef AUDIOHW_HAVE_FILTER_ROLL_OFF
    int roll_off;
#endif

#ifdef AUDIOHW_HAVE_POWER_MODE
    int power_mode;
#endif

#ifdef AUDIOHW_HAVE_EQ
    /** Hardware EQ tone controls **/
    struct hw_eq_band
    {
        /* Maintain the order of members or sound_menu has to be changed */
        int gain;
#ifdef AUDIOHW_HAVE_EQ_FREQUENCY
        int frequency;
#endif
#ifdef AUDIOHW_HAVE_EQ_WIDTH
        int width;
#endif
    } hw_eq_bands[AUDIOHW_EQ_BAND_NUM];
#endif /* AUDIOHW_HAVE_EQ */

#ifdef HAVE_HARDWARE_CLICK
    bool keyclick_hardware; /* hardware piezo keyclick */
#endif

    char start_directory[MAX_PATHNAME+1];
    /* Has the root been customized from the .cfg file? false = no, true = loaded from cfg */
    bool keep_directory;  /* this saves the last path visited in the file browser */
    bool root_menu_customized;
#ifdef HAVE_QUICKSCREEN
    bool shortcuts_replaces_qs;
#endif

#ifdef HAVE_PLAY_FREQ
    int play_frequency; /* core audio output frequency selection */
#endif
    int volume_limit; /* maximum volume limit */

#ifdef HAVE_PERCEPTUAL_VOLUME
    int volume_adjust_mode;
    int volume_adjust_norm_steps;
#endif

    int surround_enabled;
    int surround_balance;
    int surround_fx1;
    int surround_fx2;
    bool surround_method2;
    int surround_mix;

    int pbe;
    int pbe_precut;

    int afr_enabled;

#if defined(DX50) || defined(DX90)
    int governor;
#endif
#if (!defined(SIMULATOR) && !defined(USB_NONE) && (defined(HAVE_USB_ADB) || defined(HAVE_USB_POWER))) \
    || defined(HAVE_USB_ASK)
    /* Settings > USB, under General, with HAVE_USB_ASK: USB_MODE_MASS_STORAGE
       (Sync), USB_MODE_CHARGE (Charge Only) or USB_MODE_ASK (Ask Every
       Time), usb.h */
    int usb_mode;
#endif
#if defined(BUTTON_REC) || \
    (CONFIG_KEYPAD == GIGABEAT_PAD) || \
    (CONFIG_KEYPAD == IPOD_4G_PAD) || \
    (CONFIG_KEYPAD == IRIVER_H10_PAD)
    bool clear_settings_on_hold;
#endif
#if defined(HAVE_EROS_QN_CODEC)
    int hp_lo_select; /* indicates automatic, headphone-only, or lineout-only operation */
#endif
    bool playback_log; /* ROCKBOX_DIR/playback.log for tracks played */
#if defined(HAVE_GENERAL_PURPOSE_LED)
    bool use_led_indicators;
#endif
#ifdef HAVE_RECORDING
    /* last wrs, "-" for none: without one, or without the file for this
     * screen size, the recording screen draws itself. At the end, not with
     * the other skins, to keep the layout plugins see. */
    unsigned char wrs_file[MAX_FILENAME+1];
#ifdef HAVE_REMOTE_LCD
    unsigned char rwrs_file[MAX_FILENAME+1];  /* last remote-wrs */
#endif
#endif
    /* Music > Albums, as Sort By in the menu of a held Select there sorts it:
       0 by year, 1 by name, 2 by album artist. Last, to keep the layout
       plugins see */
    int albums_sort;
    /* Artists and a genre's artists by the albums' artists, as iOS's Group By
       Album Artist; off, by the songs' own. After the rest, as albums_sort */
    bool artists_by_album_artist;
    /* All Songs, as its Sort By sorts it: 0 by album, 1 by name. After the
       rest, as albums_sort */
    int all_songs_sort;
    /* Music > Albums: each album's year and album artist under its name, and
       the albums of a name of several album artists apart (Settings >
       Appearance > Artists in Albums). After the rest, as albums_sort */
    bool album_artists;
    /* the albums' covers beside them in Music's lists of albums (Covers in
       Lists) */
    bool list_covers;
    /* Settings > Appearance: a long list's scrollbar, where the theme's
       scrollbar puts it (Scrollbar); and the wheel by Quick Scroll's letters
       as one shows (Jump by Letter) */
    bool list_scrollbar;
    bool jump_by_letter;
    /* Settings > Appearance: the cover beside the menus pans slowly from side
       to side (Moving Cover) */
    bool moving_cover;
    /* Music > Songs, as its Sort By sorts it: 0 by name, 1 by artist, 2 by
       album, 3 by year */
    int songs_sort;
#ifdef HAVE_PITCHCONTROL
    int podcast_speed; /* 0 normal, then by 0.25x */
#endif
    /* Settings > Music Menu: Recently Added */
    bool music_menu_recently_added;
    /* Settings > Main Menu: Shuffle Albums, after Shuffle Songs; off at first */
    bool main_menu_shuffle_albums;
    /* Settings > Appearance > Theme: UI_THEME_* (gui/ui_theme.h) */
    int ui_theme;
    /* Settings > Appearance > Colour, in a theme that has a tone: one of
       enum ui_tone_colour (gui/ui_theme.h), Multicolor first */
    int theme_colour;
    /* Settings > Appearance, Now Playing: a song's stars there, 0 always,
       1 only once it has a rating, 2 never (Rating); and its format and
       bitrate (Format and Bitrate). The skins read them, by their names in
       the settings (%St) */
    int np_rating;
    bool np_format;
    /* Playlists, its top and each of its folders, as its Sort By sorts them:
       0 by name from A to Z, 1 from Z to A */
    int playlists_sort;
    /* Settings > Appearance > Tinted Background, in a theme that has a tone:
       the colour tints the surfaces and small text too, not only the
       selection and the marks */
    bool tinted_background;
    /* Settings > Appearance > Colour in Classic: one of enum ui_accent_colour
       (gui/ui_theme.h), Multicolor first, its own blue the default */
    int classic_colour;
    /* Settings > Playback > Last.fm: the plays in /.scrobbler.log
       (scrobbler.h); on at first */
    bool scrobbler;
#ifdef HAVE_IDLE_SLEEP
    /* Settings > General > Turn Off After Sleep: Auto, 2, 6, 12 or 24 hours,
       2 days or Never (sleep_poweroff_apply()). On the iPod photo too since
       it sleeps, in the middle there: PLUGIN_API_REVISION was raised for it,
       on both iPods, and sizeof(struct user_settings) is in
       PLUGIN_API_VERSION */
    int sleep_poweroff;
#endif
    /* Settings > Appearance > Missing Covers Caution: a song whose picture
       isn't shown says why in the cover's place (cover_caution.h) */
    bool cover_caution;
#ifdef UI_MAIN_MENU_PANE
    /* Settings > Appearance > Cover Beside Menu: the iPod photo's main menu
       with its pane; off, it takes the screen's width (menu_theme_wide()) */
    bool menu_pane;
#endif
    /* Settings > Appearance > Colour in Dieter: one of enum
       ui_signal_colour (gui/ui_theme.h), Orange the default. The skins read
       it by its name (%St) */
    int dieter_colour;
    /* Settings > Appearance > Battery Percentage: the level beside the
       battery in the status lines (the skins' %St) */
    bool battery_percentage;
    /* Settings > General > Wheel Sensitivity: WHEEL_SENSITIVITY_LOW, MEDIUM
       or HIGH (wheel_policy.h) */
    int wheel_sensitivity;
    /* The EQ's Custom, an EQ of its own (eq_menu.c): its bands, kept whatever
       preset is chosen, and their precut in tenths of a dB, worked out from
       them as they change (eq_curve_precut()). With eq_preset EQ_ID_CUSTOM
       they are the EQ's */
    struct eq_band_setting eq_custom[EQ_NUM_BANDS];
    int eq_custom_precut;
    /* the user's preset the EQ is set to with eq_preset EQ_ID_FILE, by its
       file's path from /.rockbox/eqs, as "AutoEq/HD 650 ParametricEQ.txt" */
    char eq_preset_file[EQ_PATH_MAX];
    /* An artist's, album artist's or composer's albums, as their Sort By
       sorts them: 0 by year, 1 by name. One for all of them, apart from
       Music > Albums' albums_sort */
    int artist_albums_sort;
    /* Music > Podcasts, as its Sort By sorts the shows: 0 by name from A to
       Z, 1 the show with the newest episode first */
    int podcasts_sort;
    /* Settings > Appearance > Volume Number: Now Playing's level under its
       volume bar, "Volume: 62%" (the skins' %nv); on at first */
    bool volume_number;
    /* Settings > Appearance > Artist Covers and Playlist Covers, under Covers
       in Lists and only with it: Music > Artists' rows (a genre's artists'
       too) with a cover and "5 albums · 61 songs" under the name, and
       Playlists' with each playlist's collage and its songs and length; on
       at first. Off, those lists are of names alone, as before */
    bool artist_covers;
    bool playlist_covers;
    /* the hint "Sort By is in the hold-Select menu", shown as one of the lists
       with an order to choose is entered (tree.c): how many times so far, up
       to SORT_BY_HINTS, which the first menu with Sort By sets too */
    int sort_by_hints;
#ifdef HAVE_CAR_SETTING
    /* Settings > Car, under General: CAR_MODE_IAP (Standard), CAR_MODE_IAP2
       (iPhone Mode, iAP2, its memory taken as it is chosen) or
       CAR_MODE_USB_DRIVE (iAP's configuration offered but not answering, a
       car given the plain drive): usb_iap2.h */
    int car_mode;
#endif
#ifdef HAVE_LCD_TINT
    /* Night Mode's Night Shift: while the mode is on, the screen warmer,
       less blue (lcd_set_tint()), by this strength in percent, 10 to 100 by
       NIGHT_SHIFT_STEP; NIGHT_SHIFT_OFF (0) at first, Settings > Display's
       night_shift then in effect (night_mode.h) */
    int night_night_shift;
#endif
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
    /* Settings > Brightness Shortcut: Select and Menu pressed together open
       the brightness strip over the screen (brightness_strip.h); off at
       first */
    bool brightness_shortcut;
#endif
#ifdef HAVE_PITCHCONTROL
    /* Settings > Playback > Pitch, and Now Playing's view of it: how fast
       and how high music plays, speed and pitch together as on a turntable,
       in per cent, MUSIC_PITCH_MIN to MUSIC_PITCH_MAX (misc.h); 100, Normal,
       at first. Music only: podcasts and audiobooks play at their speeds
       (playback.c set_kind_rate()) */
    int music_pitch;
#endif
    /* Volume Limit's step of the volume bar, as chosen: 1 to 99, or
       VOLUME_LIMIT_NONE (misc.h) for none. volume_limit is its volume, which
       steps near the top share; a limit whose volume isn't its step's, as
       Night Mode's, is at the table's step nearest that volume
       (volume_limit_step()) */
    int volume_limit_step;
#ifdef HAVE_BACKLIGHT_BRIGHTNESS
    /* the step of the limit Night Mode puts back, with night_old_limit */
    int night_old_limit_step;
#endif
#ifdef HAVE_LCD_TINT
    /* Settings > Display > Night Shift: the screen warmer all the time, in
       night_night_shift's values; NIGHT_SHIFT_OFF at first. Night Mode's
       night_night_shift is in effect instead while the mode is on and it
       isn't Off (night_mode.c) */
    int night_shift;
#endif
    /* Settings > Appearance > Half Stars: Now Playing's rating view steps by
       half stars; off at first, by whole ones. Either way a half from the
       Mac is shown as it is (wps.c display_mode_turn()) */
    bool half_stars;
#ifdef HAVE_PITCHCONTROL
    /* Settings > Playback > Pitch in Now Playing: music's Pitch a view of
       Now Playing's cycle by Select too, after the scrubber, as a podcast's
       or an audiobook's speed is (wps.c); Off at first, its view then only
       from Now Playing's menu */
    bool music_pitch_view;
#endif
#if defined(HAVE_BACKLIGHT) && CONFIG_CHARGING
    /* Settings > Always On When Charging, under Backlight: the screen lit
       all the time on external power, a charger, a computer, a dock or a
       car; Off at first, Backlight's timer then on power too, as a stock
       iPod's single timer (backlight_timeout_plugged) */
    bool backlight_always_on_charging;
#endif
};

/* the times the hint of where Sort By is shows at most (sort_by_hints) */
#define SORT_BY_HINTS 3

/* global settings */
extern struct user_settings global_settings;
/* global status */
extern struct system_status global_status;

#endif /* __SETTINGS_H__ */
