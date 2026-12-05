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
#ifndef _DAILY_MIXES_H_
#define _DAILY_MIXES_H_

/* Daily Mixes (daily_mixes.c): made if today's aren't yet, or the Instant
   Mix file changed since; at a start and as Playlists opens */
void daily_mixes_due(void);
/* Settings › Refresh Daily Mixes: made again now, a new draw; for a menu */
int daily_mixes_refresh(void);

#endif /* _DAILY_MIXES_H_ */
