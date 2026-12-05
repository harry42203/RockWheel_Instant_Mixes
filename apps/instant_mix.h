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
#ifndef _INSTANT_MIX_H_
#define _INSTANT_MIX_H_

#include <stdbool.h>

/* Instant Mix: a song chosen, then songs that sound like it, one after
   another without end, as a radio of the song. Which songs sound alike is
   worked out on a computer, from the analysis of a harmonie server
   (tools/instant_mix.py), into INSTANT_MIX_FILE; the iPod only reads it.

   A mix is a playlist like any: the songs come ten at a time, more added as
   it nears its end, so that Up Next shows what's coming and Play Next and
   Play Last go in it as anywhere. It ends when other music is started, or
   Instant Mix is turned off. A song that isn't in the file, or a file that's
   missing, cut short or damaged, is no mix: the song plays as it always has. */

#define INSTANT_MIX_FILE    ROCKBOX_DIR "/instant_mix.dat"

/* the song is in the file, to start a mix from: for the menus' rows */
bool instant_mix_has(const char *path);
/* Plays the song and its mix, whatever the setting: true if it does; false,
   with nothing changed, if the song or the file can't make one */
bool instant_mix_start(const char *path);
/* the same from a place in the song, as it plays over Now Playing: going on
   from there, paused if it was */
bool instant_mix_start_at(const char *path, unsigned long elapsed,
                          unsigned long offset);
/* instant_mix_start() if the setting is on: a song chosen in Songs or found
   by Search. False plays it as it always has. */
bool instant_mix_chosen(const char *path);
/* a mix is playing (Now Playing's Save Mix as Playlist) */
bool instant_mix_playing(void);
/* the setting changed: off ends a mix playing */
void instant_mix_setting(bool on);

/* playback's: a new song plays (the audio thread). More songs are added, if
   the mix nears its end, by the UI thread on SYS_INSTANT_MIX. */
void instant_mix_track_change(void);
void instant_mix_event(void);

#endif /* _INSTANT_MIX_H_ */
