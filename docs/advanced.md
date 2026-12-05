# RockWheel: the advanced guide

This page has everything the [README](../README.md) leaves out: installing from a terminal on a Mac, Linux or Windows, installing by hand, the files in a release, how covers, sync, cars and Last.fm work in detail, the exact limits, diagnostics, performance and building from source. To install RockWheel the simple way, use the app as the README describes.

- [Tested setups](#tested-setups)
- [Install from Terminal on a Mac](#install-from-terminal-on-a-mac)
- [Install from a terminal on Linux](#install-from-a-terminal-on-linux)
- [Install from PowerShell on Windows](#install-from-powershell-on-windows)
- [Script options](#script-options)
- [Manual installation](#manual-installation)
- [Updating](#updating)
- [Removing RockWheel](#removing-rockwheel)
- [Release files and bootloaders](#release-files-and-bootloaders)
- [The app in detail](#the-app-in-detail)
- [Sync on Linux](#sync-on-linux)
- [Music in detail](#music-in-detail)
- [Settings in detail](#settings-in-detail)
- [Cars, docks and the Radio Remote in detail](#cars-docks-and-the-radio-remote-in-detail)
- [Last.fm in detail](#lastfm-in-detail)
- [Limits](#limits)
- [Diagnostics and troubleshooting](#diagnostics-and-troubleshooting)
- [Performance](#performance)
- [Build from source](#build-from-source)

## Tested setups

**iPod Video.** I test on one: a 5.5th generation 30 GB model with 32 MB of RAM, an iFlash card of about 256 GB, about 13,000 songs and macOS 26. All performance figures here come from that iPod. The 60 and 80 GB models have 64 MB of RAM. RockWheel adapts to the larger memory as it starts, but no 64 MB iPod has run it here yet.

A user has reported running it on a 5.5G 30 GB with its original hard drive, installed with the script. RockWheel was tuned on flash storage, so on a hard drive expect:

- slower Cover Flow and album art loading, especially when the drive has to spin up;
- shorter battery life, because reading artwork keeps the drive awake;
- longer library updates after syncing.

If you use it on a hard drive, please open an issue and describe how it runs.

**iPod Photo (Beta).** I've tested one: a 30 GB iPod Photo (M9829) on Apple's software 1.2.1, synced with Finder on macOS 26, first with its original hard drive and since 2.1 with a 256 GB SD card in an adapter in its place. The app also recognizes the 20, 40 and 60 GB iPod Photo and iPod color, and the color U2 and Harry Potter editions, but none of them has been tried. iPod Photos were made with several kinds of screen. On the kind in the test iPod, and one other, RockWheel writes each change so that it never shows in pieces. Only the test iPod's kind is switched off while the iPod sleeps: the others stay on, dark. RockWheel hasn't run on the other kinds of screen yet. The iPod Photo with iTunes on Windows hasn't been tried either.

**The scripts.** Both scripts changed in 2.0 for the iPod Photo, and the changes also run when you update an iPod Video. On a Mac and on Windows, they were checked with the real release files and stand-ins for the iPod, but not yet on a real iPod. The Linux part of `install.sh` is new in 2.2.0. On a Steam Deck with SteamOS 3.9.5, it ran on my iPod Photo: a dry run, an update from a folder, removing the bootloader and a first install with the bootloader. In a Linux virtual machine (Ubuntu 22.04 on ARM), it also ran on disk images of both iPods. There it used the real `ipodpatcher` for Linux, downloaded with curl and with wget, and unpacked with unzip, bsdtar and Python. Fedora and Arch haven't been tried, and neither has an iPod Video on Linux. On a Mac, `install.sh` works as in 2.1.1.

**The app.** On a Mac (macOS 26), it has:

- installed RockWheel on an iPod Photo from scratch: after a Restore in Finder, it converted the photo to FAT32, wrote the bootloader and installed, and RockWheel started;
- updated an iPod Video, both from a download and from a folder;
- made covers for sideloaded songs on both iPods;
- sent plays to Last.fm.

On Windows, it has installed itself, found and checked an iPod Video, updated it from a download and from a folder, brought playlist folders over from iTunes and ejected the iPod. A first install with the bootloader, Last.fm sending and making covers haven't run on Windows yet.

On Linux, the AppImage of version 1.1.0 ran on a Steam Deck with SteamOS 3.9.5. It checked my iPod Photo and installed RockWheel on it from a folder as a first install: it wrote the bootloader through udisks2, copied the firmware and ejected the iPod, and RockWheel started. The app also opened on clean Ubuntu 22.04 and 24.04, with no iPod connected. The app hasn't updated itself on Linux yet.

**Cars, docks and the Radio Remote.** I haven't run RockWheel in a car. David Codesido tested cars over USB in their own car with their own version of the code. I tested RockWheel's version and iPhone Mode with a simulated car on the Mac. Since then, two users have played music from RockWheel 2.2.0 in their cars, one in iPhone Mode and one in Standard. On the iPod Video, I changed Car while the iPod was connected to a Mac. Finder also synced that iPod with Car set to USB Drive. USB Drive's switch to a plain drive ran with a Steam Deck set up to refuse the iPod. There the drive mounted and a song was read from it. A car that chooses the iPod's car connection in USB Drive hasn't been tried on any device. I tested the Radio Remote and the radio on the iPod Video. On the iPod Photo, the radio's screens were checked in the simulator.

## Install from Terminal on a Mac

Connect the iPod, open Terminal and paste this:

```sh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.sh)"
```

The script works on the iPod Video and the iPod Photo:

1. It finds the iPod and reads its model, then downloads and verifies the files for that model.
2. It checks Apple's software on the iPod: 1.3 on the Video, 1.2.1 on the photo.
3. If the iPod is Mac-formatted, it converts it to FAT32, but only after you type `ERASE`.
4. It checks the free space and installs the bootloader: Rockbox's own on the Video, RockWheel's on the photo.
5. It copies the firmware and ejects the iPod.

On an iPod Photo with Rockbox's bootloader v4.0, RockWheel's bootloader takes its place. Any other bootloader stays, and only the firmware files are updated. macOS asks for your password, because reading the iPod's model and installing the bootloader need direct disk access. The script's iPod Photo support on a Mac hasn't run on a real iPod Photo yet; the app's has.

The script also asks whether to add eight extra games to Extras. Press Return to skip them. Your choice is saved for future updates. To add the games later, run the same command with `--games` at the end.

Apple's latest software is checked only before a bootloader is written. Updating the files of an iPod that already starts RockWheel doesn't need it.

## Install from a terminal on Linux

The same `install.sh` runs on Linux. It's made for 64-bit systems such as Ubuntu, Fedora, Arch and SteamOS, on Intel and AMD (x86_64) or ARM (aarch64) processors. Connect the iPod, open a terminal and paste this:

```sh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.sh)"
```

A new Ubuntu desktop has no curl. There, use wget:

```sh
/bin/bash -c "$(wget -qO- https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.sh)"
```

The script does what it does on a Mac, with Linux's own tools:

1. It finds the iPod among the USB disks and reads its model. It downloads the files for that model and checks them against `SHA256SUMS-linux`. They include `ipodpatcher-linux-x86_64` or `ipodpatcher-linux-aarch64`, for your processor.
2. It checks Apple's software on the iPod: 1.3 on the Video, 1.2.1 on the photo. Apple's software can't be updated from Linux. If it's older, the script stops and asks you to update it. Use Update, not Restore, in Finder on a Mac or iTunes on Windows.
3. Before it changes anything, it refuses an iPod that's Mac-formatted or whose music partition isn't FAT32. Convert a Mac-formatted iPod with the RockWheel app on a Mac, or restore it in iTunes on Windows.
4. It checks the free space and installs the bootloader if needed. Before writing, it unmounts the iPod's music partition through udisks2. Afterwards, it waits for the partition to come back and mounts it again.
5. It copies the firmware and ejects the iPod. With udisks2, the script unmounts the iPod and powers it off, and the iPod shows that it's safe to unplug. Without udisks2, the script uses `umount` and `eject`, or asks you to eject the iPod in your file manager.

The script uses `sudo` and asks for your password, because reading the iPod's model and writing the bootloader need direct disk access. You can also run it as root. That works even where sudo isn't installed, as on Arch's base system. On a Steam Deck, the `deck` account has no password until you set one. Switch to Desktop Mode, open Konsole and type `passwd`. Then run the script.

To unpack the firmware, the script uses `unzip`. If unzip is missing, it uses `bsdtar` or Python 3. If none of them is there, it asks you to install unzip. It downloads with curl, or with wget if curl is missing. A release from before 2.2.0 has no Linux files, and the script says so.

After a first install, unplug the iPod, restart it if it doesn't restart by itself, and connect it again. Then copy your music to it in your file manager, or try an app that syncs iPods (see [Sync on Linux](#sync-on-linux)).

## Install from PowerShell on Windows

The PowerShell script installs on the iPod Video and the iPod Photo. Its iPod Photo support is new and hasn't run on Windows or a real iPod Photo yet.

Connect the iPod, open PowerShell without administrator privileges and paste this:

```powershell
irm https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.ps1 | iex
```

The script downloads and verifies the files, finds the iPod and checks its free space. It installs the bootloader if needed, copies the firmware, asks about the extra games and ejects the iPod. It doesn't convert Mac-formatted iPods: restore those in iTunes on Windows first. On an iPod Photo with Rockbox's bootloader v4.0, RockWheel's bootloader takes its place. Any other bootloader stays, and only the firmware files are updated. Before it writes a bootloader, the script checks for Apple's latest software: 1.3 on the Video, 1.2.1 on the photo. If the iPod has an older version, update it in iTunes with Update, not Restore, then run the script again.

Windows asks for administrator permission to access the iPod's disk directly. On a first install, it asks again to install the bootloader. On an iPod Photo with Rockbox's bootloader v4.0, it asks once more, to read that bootloader before replacing it.

If an installation fails, please open an issue with the script's output, or with the output of a dry run (see [script options](#script-options)).

## Script options

Add options at the end of the install command. On a Mac or on Linux:

```sh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.sh)" --games
```

The wget form takes options the same way. On Windows, `irm … | iex` can't take options. Use this form instead:

```powershell
& ([scriptblock]::Create((irm https://raw.githubusercontent.com/ssarkisy/RockWheel/main/install.ps1))) -Games
```

You can also download a script and run it locally: [`install.sh`](../install.sh) as `bash install.sh --dry-run`, or [`install.ps1`](../install.ps1) as `powershell -ExecutionPolicy Bypass -File .\install.ps1 -DryRun`.

| Option | Mac and Linux | Windows |
|---|---|---|
| Preview the installation without making changes | `--dry-run` | `-DryRun` |
| Import playlist folders for the next sync | `--folders` (Mac only) | `-Folders` |
| Add or remove the extra games | `--games`, `--no-games` | `-Games`, `-NoGames` |
| Take the files from a folder instead of downloading them | `--from DIR` | `-From DIR` |
| Choose an iPod when more than one is connected | | `-Drive E:` |
| Remove the bootloader | `--uninstall` | `-Uninstall` |

Playlist folders are imported from Music on a Mac or iTunes on Windows. On the Mac, you're asked to let Terminal read them. On Windows, this needs iTunes from Apple's website: the Microsoft Store version doesn't support this kind of import. On Linux, `--folders` is refused, because there's no Music or iTunes to read them from.

With `--from DIR` on Linux, the folder needs `ipodpatcher-linux-x86_64` or `ipodpatcher-linux-aarch64` beside the zips.

## Manual installation

The app and the scripts do these steps for you. Use `--dry-run` to preview them without making changes.

### On a Mac

Build `ipodpatcher` from `utils/ipodpatcher` in this repository. Let it detect the iPod rather than guessing a disk number: it only detects iPods, not your Mac's internal disks.

1. **Update Apple's software** to 1.3 on the Video or 1.2.1 on the photo, with Update in Finder, not Restore. On older versions the iPod can hang at its logo once the bootloader is in place.
2. **Check the format.** `sudo ipodpatcher --scan` shows the iPod's disk, such as `/dev/disk4`, and reports `macpod` if it's Mac-formatted. To convert it, run `sudo ipodpatcher /dev/disk4 --convert`, with the disk shown by the scan. This erases the iPod. For iPods with 2048-byte sectors, which the official `ipodpatcher` refuses, the tool prints a command to format the music partition. Run that command as printed: it includes the correct disk.
3. **Install the bootloader.** Download `bootloader-ipodvideo.ipod` (for the iPod Photo, `bootloader-ipodcolor.ipod`) from [Releases](https://github.com/ssarkisy/RockWheel/releases). Run `sudo ipodpatcher --add-bootloader bootloader-ipodvideo.ipod`, with the file you downloaded. Without a disk argument, it detects the iPod automatically and stops if it finds none or more than one. On the iPod Video, the official [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility), run as root, works too. On the iPod Photo, use RockWheel's bootloader: Rockbox's can't start RockWheel's firmware file when the file is stored in pieces on the disk.
4. **Copy the firmware.** Download `rockbox.zip` (for the iPod Photo, `rockbox-ipodcolor.zip`) from [Releases](https://github.com/ssarkisy/RockWheel/releases) and unzip it at the root of the iPod. Allow about 160 MB of free space on the Video, or about 100 MB on the photo. If extraction stops because the disk is full, free some space and unzip it again. For the extra games, unzip `rockbox-games.zip` (for the photo, `rockbox-games-ipodcolor.zip`) there too. If you previously used plain Rockbox, move its old `.rockbox` folder out of the way first.
5. **Restart and sync.** Eject the iPod, restart it with Menu and Select, reconnect it and sync from Finder. The library updates after you unplug it.

### On Linux

From [Releases](https://github.com/ssarkisy/RockWheel/releases), download `ipodpatcher-linux-x86_64` (on ARM, `ipodpatcher-linux-aarch64`), the bootloader and the firmware zip for your iPod. Make ipodpatcher executable with `chmod +x ipodpatcher-linux-x86_64`. The steps below use `/dev/sdb` for the iPod: use the disk your system shows.

1. **Update Apple's software** to 1.3 on the Video or 1.2.1 on the photo, with Update in Finder on a Mac or iTunes on Windows, not Restore. Linux can't do this step.
2. **Find the iPod and check its format.** `lsblk -o NAME,TRAN,MODEL,SIZE` lists it as a USB disk with iPod in its model. `sudo ./ipodpatcher-linux-x86_64 --scan` reports `macpod` if it's Mac-formatted.
3. **Convert a Mac-formatted iPod.** `sudo ./ipodpatcher-linux-x86_64 /dev/sdb --convert` erases the iPod. It writes a new partition table and formats the music partition as FAT32. It can format only iPods with 512-byte sectors, which `cat /sys/block/sdb/queue/logical_block_size` shows. On an iPod with 2048-byte sectors, it writes the table but doesn't format the partition. On Linux, unlike on a Mac, it prints no command to finish the job. Convert such an iPod with the RockWheel app on a Mac, or restore it in iTunes on Windows. After a conversion, unplug the iPod and connect it again, so Linux reads the new partition table.
4. **Install the bootloader.** On Linux, ipodpatcher doesn't unmount the iPod itself. Unmount the music partition with `udisksctl unmount -b /dev/sdb2`, then run `sudo ./ipodpatcher-linux-x86_64 /dev/sdb --add-bootloader bootloader-ipodvideo.ipod`, with the file you downloaded. On the iPod Photo, use RockWheel's `bootloader-ipodcolor.ipod`.
5. **Copy the firmware.** Mount the partition again with `udisksctl mount -b /dev/sdb2`, or by clicking it in your file manager. Unzip `rockbox.zip` (for the photo, `rockbox-ipodcolor.zip`) at its root. For example, run `unzip -o rockbox.zip -d /run/media/$USER/IPOD`, with the mount point your system shows in place of `/run/media/$USER/IPOD`. Free space and the games are as on a Mac.
6. **Eject and restart.** Run `udisksctl unmount -b /dev/sdb2`, then `udisksctl power-off -b /dev/sdb`. Unplug the iPod and restart it with Menu and Select.

### On Windows (iPod Video)

Users have installed RockWheel this way. If these steps don't work for you, please open an issue.

1. **Update Apple's software** to 1.3 with Update in iTunes, not Restore.
2. **Check the format.** An iPod set up by iTunes on Windows is already FAT32. To convert a Mac-formatted iPod, restore it in iTunes on Windows. This erases everything on it.
3. **Install the Rockbox bootloader.** Run the official [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility) as administrator. Choose the iPod Video and install only the bootloader. Skip this step if the iPod already starts Rockbox.
4. **Copy the firmware.** Download `rockbox.zip` from [Releases](https://github.com/ssarkisy/RockWheel/releases) and extract it to the iPod's drive, with `.rockbox` at the root. Allow about 160 MB of free space. If extraction stops because the disk is full, free some space and try again. Extract `rockbox-games.zip` the same way if you want the extra games. If you previously used plain Rockbox, rename its `.rockbox` folder first.
5. **Restart and sync.** Eject and unplug the iPod, then hold Menu and Select until it restarts. The first start reads your library. After that, sync from iTunes as usual.

## Updating

**With the app:** connect the iPod and click Update. **With a script:** run the install command again. Either way your settings, library, play counts and games are kept. A script asks for your password or administrator permission. If you haven't chosen whether to install the extra games before, it asks once and saves your choice.

**By hand:** extract the firmware zip for your iPod onto it, replacing the existing files. If you installed the extra games, extract the games zip too. Update both each time: games from an older version don't run with newer firmware. Saved games and high scores are kept.

**From 2.2.0:** see "Before you update" in the [2.2.1 release notes](https://github.com/ssarkisy/RockWheel/releases/tag/v2.2.1).

**From 2.1.1:** see "Before you update" in the [2.2.0 release notes](https://github.com/ssarkisy/RockWheel/releases/tag/v2.2.0).

**From 2.1.0:** see "Before you update" in the [2.1.1 release notes](https://github.com/ssarkisy/RockWheel/releases/tag/v2.1.1).

**From 2.0 or 2.0.1:** see "Before you update" in the [2.1 release notes](https://github.com/ssarkisy/RockWheel/releases/tag/v2.1.0).

**From 1.4.1:** see "Before you update" in the [2.0 release notes](https://github.com/ssarkisy/RockWheel/releases/tag/v2.0.0).

**From 1.3 or earlier:** the first start rebuilds the library, keeping play counts, ratings and playback positions. See [Updating to 1.4](updating-to-1.4.md) for the other changes.

## Removing RockWheel

The app doesn't remove RockWheel. Use a script:

- **Mac or Linux, either iPod:** run the install command with `--uninstall` at the end.
- **Windows, either iPod:** run the second form under [script options](#script-options), with `-Uninstall`.

This removes the bootloader, so the iPod starts its stock firmware every time. Your library is kept. You can then delete the remaining `.rockbox` folder in Finder, File Explorer or your file manager.

On a real iPod Photo, removing RockWheel has been tried only with `install.sh` on Linux, not yet on a Mac or Windows.

To start the stock firmware just once, turn the Hold switch on while the iPod starts.

## Release files and bootloaders

| File | What it is |
|---|---|
| RockWheel app for Mac (`.dmg`), Windows (setup `.exe`) and Linux (`RockWheel-linux-x86_64.AppImage`) | The installer app |
| `rockbox.zip` | The firmware for the iPod Video |
| `rockbox-ipodcolor.zip` | The firmware for the iPod Photo |
| `rockbox-games.zip`, `rockbox-games-ipodcolor.zip` | The eight extra games, for each iPod |
| `bootloader-ipodvideo.ipod` | Rockbox's bootloader for the iPod Video, unchanged since 1.2.0 |
| `bootloader-ipodcolor.ipod` | RockWheel's bootloader for the iPod Photo |
| `ipodpatcher` (macOS), `ipodpatcher.exe` (Windows) | Used by the scripts |
| `ipodpatcher-linux-x86_64`, `ipodpatcher-linux-aarch64` | Used by `install.sh` on Linux. Static builds that run on any 64-bit Linux system |
| `SHA256SUMS`, `SHA256SUMS-games`, `SHA256SUMS-windows`, `SHA256SUMS-linux` | Checksums. `SHA256SUMS-linux` covers the two Linux ipodpatchers |

**The bootloader** is the small program the iPod starts first. It starts RockWheel, or Apple's firmware when Hold is on. It sits in the iPod's firmware partition beside Apple's software, which stays installed.

- **iPod Video:** Rockbox's own bootloader v4.0, the one Rockbox Utility installs. An iPod that already has a bootloader keeps it.
- **iPod Photo:** RockWheel's own. Rockbox's v4.0 for the photo can't start `rockbox.ipod` when the file is stored in pieces on the disk, so the app and the scripts replace v4.0 with it. Any other bootloader is kept. Right after Apple's disk mode, the photo's disk sometimes fails its first read, so RockWheel's bootloader tries up to five times, for at most 60 seconds, before it shows an error. Hold ⏭ while it starts to see what it's doing. It loads `.rockbox/rockbox.ipod`, or `rockbox.ipod` at the root if that's missing.

Apple's latest software (1.3 on the Video, 1.2.1 on the photo) is required before a bootloader is first written. On older versions the iPod can hang at its logo: the photo did on Apple's 1.0.

## The app in detail

**What it reads.** The iPod's model, its name, the version of RockWheel or Rockbox on it, its format, and which bootloader it starts, identified by its checksum. On a Mac it reads the disk through macOS's `authopen` after asking for your password. It needs Full Disk Access only if macOS refuses that, and then the window says how to allow it.

**What it writes.**

- **The firmware files.** Each file goes under a temporary name and is then renamed, with `rockbox.ipod` last. The app then reads the copy back from the iPod, past the computer's cache, and rewrites any file that doesn't match. If a copy is cut short, the iPod keeps starting its previous version, and the app offers Finish the Update the next time.
- **The bootloader, on a first install.** First it saves a backup on your computer of every byte it will change. It checks that it's still the same iPod, writes, reads the result back, and puts the old bytes back on a mismatch. On the iPod Photo, writing the bootloader moves Apple's update image along, as `ipodpatcher` does, and the moved bytes are backed up too. If the cable comes out mid-write, reconnect the iPod and press Continue: the app finishes or undoes the change.
- **The conversion, on a Mac.** For a Mac-formatted iPod, after you type ERASE, the app writes the partition table that `ipodpatcher --convert` writes. It then formats a FAT32 volume exactly as macOS's own `newfs_msdos` would with the script's settings. Apple's firmware partition is never written. If writing the table fails, the old one is put back and the iPod stays as it was.

**Network.** When the window opens, it asks GitHub for the latest RockWheel release and keeps the answer for an hour. That request carries nothing that identifies you, your computer or your iPod. An update downloads that release's files by their exact tag and checks them against the release's checksums.

**Install from a Folder…** installs from a release folder or a build folder with `rockbox.zip` in it, without downloading.

**The Covers card,** in Options, reads the iPod's library and cover files when you connect it, but not the songs. It then shows one line about your covers:

- "Covers haven't synced yet. Sync your iPod." after Rebuild Synced Covers, before a sync;
- "5,677 covers haven't synced yet. Sync again." when a sync brought only some of them;
- "2 covers can't be shown on the iPod. Make Covers fixes them." for sideloaded PNG or progressive JPEG pictures;
- "212 songs have no artwork in Music. Add it in Music, then sync." On Windows, the line names iTunes instead of Music;
- "Some covers look blurry in the main menu. Choose Rebuild Synced Covers on the iPod, then sync." on an iPod Video with covers synced before 1.4;
- "All covers are on the iPod."

The app and the iPod count the covers that haven't synced in the same way. Under the line, a button makes covers for sideloaded songs only. It reads **Make Covers for 120 Sideloaded Songs**, with your own number. Synced songs get their covers from your computer. When the iPod has no sideloaded songs, the button isn't there.

**Permissions on a Mac.**

- Your password, to reach the iPod's disk.
- Removable Volumes, to read the iPod's files.
- Automation for Music, the first time you bring playlist folders over.
- The app has to be in Applications before Last.fm can be turned on: the Last.fm helper starts at login from where the app is. The app offers to move itself there.

**Permissions on Windows.** The setup installs for all users, which needs administrator permission. The app asks again each time it reaches the iPod's disk. On Windows 10 the setup downloads Microsoft's WebView2 if it's missing, so it needs an internet connection then.

**On Linux.** The app is an AppImage for x86_64. Download it. Allow it to run as a program in the file's properties, or run `chmod +x RockWheel-linux-x86_64.AppImage`. Then open it.

- **What it needs.** A system at least as new as Ubuntu 22.04, with udisks2, a polkit agent, `fusermount3` and OpenSSL 3, as desktop systems have. The AppImage carries its own WebKitGTK, so it runs as it is on SteamOS, whose system can't be changed.
- **The disk.** The app finds the iPod through udisks2, which is the system's disk service. To read its disk, the app asks udisks2 to open it, and polkit asks for an administrator's password. Before that, the window says "The system asks for your password to open the iPod's disk." The password dialog itself is the system's. For a few minutes, polkit remembers the password for the app, so you usually type it only once during a first install. The app needs no helper with administrator rights and no ipodpatcher.
- **The bootloader.** For a first install, the app unmounts the music partition through udisks2, opens the disk for writing with no one else using it, writes and reads back as on a Mac, and mounts the partition again.
- **The check and the eject.** The copy is read back past the computer's cache. To eject, the app unmounts the iPod's volumes and powers the iPod off. If a program keeps the volume busy, the app names it.
- **Not yet on Linux:** the Last.fm helper and the conversion of a Mac-formatted iPod. The app refuses such an iPod and tells you to convert it on a Mac or restore it in iTunes on Windows. Playlist folders need Music or iTunes, so they aren't on Linux.
- **Updates.** The app updates itself by replacing the AppImage file it runs from. This hasn't been tried on Linux yet.
- **NVIDIA graphics.** The app turns on WebKitGTK's own workaround for NVIDIA drivers by itself.

**Permissions on Linux.** The app needs the password of an account that may administer the system. On a Steam Deck, the `deck` account has none until you set one: open Konsole in Desktop Mode and type `passwd`. If you cancel the password dialog or have no password, the app tells you how to set one.

The app's source is in [RockWheel-Installer](https://github.com/ssarkisy/RockWheel-Installer), whose README is for developers.

## Sync on Linux

There's no Finder or iTunes on Linux. You can sideload music, or sync with a Linux app that writes an iPod's database.

- **Sideloading.** Copy your files to the iPod in your file manager, eject it and unplug it. RockWheel reads them while Updating Library runs, as it does for files sideloaded from a Mac. It leaves out of the library the trash folder that Linux makes on the iPod, such as `.Trash-1000`. That folder takes space until you empty the trash. The Linux app has the Covers card and Make Covers for Sideloaded Songs too.
- **Apps that sync iPods.** Rhythmbox with its iPod plugin, Strawberry when it's built with libgpod, and gtkpod write an iTunesDB in the layout RockWheel imports from Finder. So does iOpenPod, which RockWheel already handles. RockWheel writes play counts and ratings to `iPod_Control/iTunes/Play Counts`, which these apps read. Whether the counts and ratings reach the app's own library depends on the app. None of these apps has been tried with RockWheel yet. If you use one, please open an issue and describe how it went.
- **Not on Linux:** playlist folders, which come from Music or iTunes.

## Music in detail

### Synced and sideloaded music

| | Synced music | Sideloaded music |
|---|---|---|
| How to add it | Sync from Finder, iTunes or [iOpenPod](https://github.com/TheRealSavi/iOpenPod) | Copy files into any folder outside `iPod_Control`, then unplug |
| Library preparation | Your computer prepares track details and covers, and the iPod imports them | The iPod reads tags and prepares album art after you unplug |
| Update time | Fast | Longer, depending on the number of new files |
| Where it appears | Artists, Albums, Compilations, Search, Cover Flow and Shuffle Songs | The same library as synced music; files in Audiobooks or Podcasts folders go to those sections |
| Play counts and ratings | Sync back to your computer | Stay on the iPod |
| Formats | What your sync app supports | Also FLAC and the other formats Rockbox plays |

Deleted files leave the library after the next connection and unplug. Moved or renamed files keep their play counts and ratings. Sideloaded music is included in smart playlists too.

**Checking Songs.** At startup and after each connection to a computer, RockWheel compares the names, sizes and dates of the files it checks with those it saw at the last full check. It reads them from memory, not from the disk. When nothing has changed, it skips the check, and Checking Songs doesn't appear. It runs the full check whenever it can't be sure, such as after a firmware update or when the last check couldn't read every file. A song file whose tags can't be read is left out of the library. RockWheel remembers up to eight such files if together they're no larger than 16 MB. It checks the library again when one of them changes. `health.log` names the first one.

**Finder and play counts.** Finder on macOS 26 normally ignores play counts and ratings when podcasts are synced to an iPod, even one running Apple's firmware. RockWheel works around this. If a sync doesn't import the counts and ratings, they stay on the iPod for the next connection and aren't counted twice.

**Changed song details.** When a sync changes a song's title, artist, album, genre, composer, comment, album artist, grouping, or track or disc number, Updating Library takes the new values. The song keeps its play count (with plays not yet synced), its rating, its last-played date, its place in a podcast or book, and its date added. Finder writes a retagged song as a new file, which RockWheel takes as a moved song. Tools that change only the iPod's database, such as iOpenPod, are handled too. That path has been tested in the simulator, not yet on an iPod.

### Covers

**Synced music.** The cover can be any size or format that iTunes or Music accepts, PNG included: your computer converts it during the sync. On the iPod Photo, Finder writes the covers next to the main menu at their full size. Covers Finder wrote before you installed RockWheel don't have that size yet. For those songs, Updating Library makes the picture from the cover inside the song's own file, as long as it's the same picture Finder synced.

**An album's cover.** Cover Flow, the lists and the album's header take an album's cover from one of its songs. If that song has no artwork, RockWheel looks through the album's first eight songs, in disc and track order, and takes the first cover it finds. Updating Library makes that choice, so nothing more is read while you browse or play. Now Playing shows a song's own cover, or the album's for a song without one. A car and the cover beside the main menu do the same.

**Damaged covers.** Finder keeps the covers in artwork files on the iPod. If part of such a file holds data that isn't a picture, RockWheel passes over that copy and takes the next one it has. Cover Flow, the lists, Now Playing, the album's header, the cover beside the main menu and a car's cover all work this way. With no good copy left, they show the usual placeholder. RockWheel tells a picture from other data in three ways. It looks at how the color changes from pixel to pixel. It recognizes the records of the iPod's database files. It also catches a cover made of another artwork file's pixels, as some covers on the test iPod Photo were. Cover Flow covers made by an earlier version are checked once, at the first Updating Library after the update. The damaged ones are made again. On the test iPod Video, that took 58.6 seconds for 1,743 covers. If you connect the iPod or switch it off meanwhile, the check continues at the next Updating Library. `health.log` names the first album it found. The tests can miss some kinds of damage. If a cover still looks wrong, choose Rebuild Synced Covers, then sync.

**Rebuild Synced Covers.** If synced covers are missing, or look blurry in the main menu, choose Settings › Rebuild Synced Covers, then sync. On the iPod Video, covers synced before 1.4 look blurry there.

1. The iPod says "Covers will be hidden until the next sync." When you confirm, it sets the synced covers aside and says "Now sync your iPod." An empty Artwork folder stays in their place, since iTunes for Windows may not write covers without one. If you choose the row again before you sync, it offers to put the old covers back.
2. At the next sync, Finder writes every cover again while it shows "Determining tracks to sync." A large library can take more than one sync. The test iPod Photo has about 14,000 songs. There, the first sync after Rebuild brought about 8,300 covers, and the second brought the rest.
3. While covers are still to come, the iPod doesn't make them itself. Updating Library ends with a message such as "5,677 covers haven't synced yet. Sync again." Sync again until the message no longer appears.
4. If you'd rather not wait, choose Rebuild Synced Covers again. The row shows how many covers are missing and asks "Make them on this iPod instead?" The iPod then makes each one from the picture inside the song's file, which is slower: about half a second a song on the iPod Photo. Menu stops it, and the rest are made at the next Updating Library.
5. If a sync brings none of the missing covers, the iPod makes them itself at that Updating Library. So even if your computer never writes them, your songs still get covers.

Songs that have no artwork in Music or iTunes show the note. Add the artwork on your computer, then sync. Waiting for covers and the empty Artwork folder have been tried only with Finder on macOS 26, not with iTunes on Windows.

**Sideloaded music.** Updating Library prepares each song's cover once, in every size the screens use. It takes the picture embedded in the song, or else an image in its folder. It looks for a folder's image once for all the songs in that folder. It tries a picture it can't decode, such as a progressive JPEG, only once per album. Nothing is read from the song's file while you browse or play. A song changed on the iPod shows the note until the next Updating Library. The iPod decodes standard (baseline) JPEG; 400×400 or 600×600 is enough, and larger pictures only take longer. The iPod can't decode PNG or progressive JPEG pictures. Convert them to standard JPEG, or let the app make the covers: open the Covers card in Options and choose Make Covers for Sideloaded Songs. With thousands of sideloaded songs, Make Covers for Sideloaded Songs also saves the iPod the work of making their covers during Updating Library. The app takes pictures from the songs or from a `cover.jpg` or `folder.jpg` beside them. Updating Library takes each cover the app made only if the song hasn't changed since. An app older than the firmware may make the list covers at another size. The iPod then makes those covers itself from Cover Flow's covers.

**Missing Covers Caution**, under Covers in Lists in Settings › Appearance, is on by default. When a song's picture can't be shown, it says why: a PNG, a progressive JPEG or an unreadable picture. On the iPod Video, Now Playing gives the problem and the fix in the cover's place, and the lists, the main menu's pane and Cover Flow show a "?". On the iPod Photo, Now Playing shows the note and the lists show the "?". Turned off, these songs show the note, as before.

### Playlists

**Order.** A synced playlist keeps its songs in the order your computer stored in the iPod's database, which is the order Music or iTunes showed when you synced. Up to 2.1.1, RockWheel sorted a playlist again on the iPod when the playlist had a sort column, such as Artist. The first Updating Library after you install 2.2.0 rewrites those playlists from the database once.

**Live smart playlists.** A song can join a live smart playlist on the iPod, for example when you rate it five stars. The songs already there keep their order, and the new song goes in by the playlist's sort column. The iPod's database doesn't say whether a column was sorted in descending order, so a playlist sorted that way on the Mac gets its new songs at the top.

**Playlist files.** RockWheel reads `.m3u` and `.m3u8` files you copy into `/Playlists`. A line can be a whole path, a path from the playlist's own folder, or a path from the iPod's root without the first slash, such as `iPod_Control/Music/F00/ABCD.m4a`. Lines naming a Mac's `._` files are skipped. On-The-Go gets the same songs when you add such a playlist to it.

### Ratings

Ratings go from half a star to five stars. A half-star rating from your library shows its half in Now Playing whatever **Half Stars** is set to. Half Stars is in Settings › Appearance, under Rating. With it on, the wheel rates in half stars. With it off, the wheel rates in whole stars: from 4½, it goes up to 5 or down to 4. In Classic, Modern and Neo, the rating view draws the half star. In Dieter, a half star is a lit lamp that now and then goes out for a moment and flickers back. It does this every 20 to 60 seconds, and only while Now Playing shows it with the screen on.

A half star you give on the iPod reaches Music at the next sync. Music on a Mac shows whole stars until you turn half stars on. To do that, quit Music, run `defaults write com.apple.Music allow-half-stars -bool TRUE` in Terminal, and open Music again.

### Lyrics, podcasts, audiobooks and chapters

Live Lyrics uses timed lyrics embedded in the file. For sideloaded music, you can also put an `.lrc` file with the same name beside the song.

Sideloaded books and podcasts work like synced ones. RockWheel recognizes them by the `.m4b` extension, the Audiobook or Podcast genre (as a name or as ID3's genre number), or a folder named Audiobooks or Podcasts.

Podcasts, audiobooks and recordings of ten minutes or longer have chapters, read from MP3, M4A and M4B files. That works for mixes and concerts stored as one file too. Next skips to the next chapter; Previous returns to the start of the current one. Hold Select in Now Playing and choose Chapters for the full list.

### Compilations

A song synced by Finder takes iTunes' "Part of a compilation" setting. A sideloaded song takes its file's own mark:

- `TCMP` or `TCP` in ID3v2;
- `cpil` in MP4;
- `COMPILATION` in Vorbis comments and APE tags.

An album counts as a compilation when any of its music is marked. An album by various artists without an album artist is one album in the lists, in Search and in Cover Flow, whether Compilations is on or off. Compilations with the same name are one album too. Under its name, it shows Various Artists when its songs have several album artists, as iTunes does. Otherwise it shows the album artist they share. Its year is the latest year among its songs. On an artist's own page, a compilation's row and header name that artist. While Music shows Compilations, Go to Artist isn't offered for a compilation or its songs. In that mode, Artists leaves out artists whose songs are all on compilations. With Group by Album Artist on, it also leaves out album artists who have only compilations, such as Various Artists. Compilations is on in Settings › Music Menu at first (a stock iPod classic has it off), and its row in Settings › Main Menu is off at first. The section is hidden while the library has no compilations.

### Formats

Now Playing's Format and Bitrate line, in Settings › Appearance, starts with the format's mark: MP3, AAC, AAC+ for HE-AAC, ALAC, FLAC, OPUS and the others. For lossless files it then shows the bit depth and sample rate read from the file: FLAC, ALAC, WAV and Wave64, AIFF, WavPack, APE, TTA and AU. Bitrates of 1000 kbps or more are shown in Mbps. Where a lossless track's line doesn't fit, as on the iPod Photo, its bitrate is left out first.

The iPod decodes nearly every format on its second processor core, leaving the first to the menus and the rest of playback. MP3 has its own thread there, and a few chiptune formats (SPC, KSS and VGM) work as before. A track that fails on the second core before any sound plays on the first instead.

- **HE-AAC** plays at the right speed, without its added high frequencies (SBR), so it sounds duller than its encoder intended.
- **FLAC** with large blocks plays, up to the 16,384 samples the FLAC standard's subset allows. This covers files that ffmpeg encodes at 88.2–192 kHz.
- **High-resolution files** play, but not at their own resolution: the iPod Video's audio chip plays at up to 48 kHz and the iPod photo's at 44.1 kHz, both at 16 bits, so RockWheel converts 24-bit/96 kHz and higher files as it plays them. Now Playing still shows the file's own bit depth and sample rate.
- **Too demanding for the iPod:** 24-bit/96 kHz WavPack in its highest modes, APE at Extra High and some SID tunes need more than the iPod's processor has, and stutter. APE at Normal and 16-bit WavPack play.
- **Known issues:**
  - seeking in Opus lands up to about 1.3 seconds before the point chosen;
  - 5.1-channel Vorbis and WAV files play silently;
  - some WMA Pro files are refused;
  - MOD files don't end by themselves;
  - the elapsed time of some chiptune formats is wrong.

### Sound

**Equalizer presets.** My Presets lists the files in `.rockbox/eqs` on the iPod, in up to four levels of folders and up to 256 presets and folders in all. Files you copy there appear after you unplug the iPod. It reads RockWheel's and Rockbox's `.cfg` presets and the `ParametricEQ.txt` files that AutoEq and Equalizer APO write, so you can copy AutoEq's folder for your headphones as it is. A folder that holds a single preset, as AutoEq makes one for each model, is listed as that preset.

The presets for some headphones are files there too: a folder 7Hz Zero 2 with its four presets, and the Koss KPH30i and Sony WH-1000XM4C presets beside your own. RockWheel writes them once, at the first start after you install or update it. A preset you delete doesn't come back with an update or a settings reset. A file of yours with the same name is never replaced. If the disk is full or can't be written, RockWheel tries again at the next start.

A `ParametricEQ.txt` file can have up to ten filters, each a peak (PK), a low shelf (LSC) or a high shelf (HSC). A file with more filters, another kind of filter or settings for one channel isn't used, as the iPod couldn't play it the way its curve shows. RockWheel ignores the file's Preamp and lowers the level by as much as the curve's highest point needs, as it does for every preset. Presets you save in the editor are written at the top of `.rockbox/eqs` in RockWheel's format.

**Sound Check › Albums** uses the album gain that ReplayGain tags store in the files. A song without one gets its track gain, as with On, so a library whose files have no album gain sounds the same with Albums as with On.

The Sony WH-1000XM4C preset is for a wired connection in Active Mode, with the headphones switched on.

**Pitch.** Settings › Playback › Pitch changes the music's speed and pitch together, as a turntable does. It goes from 50 to 200% in 1% steps, and 100% is shown as Normal. The value stays from song to song and after a restart. Reset Settings brings it back to Normal at once. It applies to music only: podcasts and audiobooks play at their own speed and normal pitch, and the music after them gets Pitch again. Gapless albums and crossfades still work when Pitch isn't Normal. When Pitch isn't Normal, Now Playing shows its value beside the song's place. While music plays, the menu you open by holding Select in Now Playing has a Pitch row. **Pitch in Now Playing** is in Settings › Playback too. With it on, Select in Now Playing also stops at a Pitch view after the scrubber. There, the wheel changes Pitch on a bar like the theme's volume bar, with a tortoise and a hare at its ends and a mark at Normal. In Dieter, Pitch is a knob. Podcasts and audiobooks show their speed in the same view.

**Volume Limit.** Settings › Sound › Volume Limit shows Now Playing's volume bar, with a triangle under it at the limit and the limit's percent above it. The triangle opens at your current volume. Each click of the wheel moves it 1%. At the right end, there's no limit.

- After your first turn, the music plays at the triangle's volume, so you hear the limit you're choosing. The volume you're hearing is never saved.
- Select sets the limit where the triangle is, and your volume comes back, no higher than the limit. Menu, the screen going dark and anything else that leaves the screen put the limit and the volume back as they were.
- Play plays or pauses the music. The remote's volume buttons move the triangle.
- In Now Playing, a lock takes the speaker's place while the volume is at the limit.

Unlike a stock iPod's, it has no combination lock. A limit saved by an earlier version opens at the nearest 1% step. Night Mode's own volume limit keeps its list in 5% steps. If you go back to a version before 2.2.0, a limit set in 1% steps may play up to one decibel louder there.

**The audio chip's supply.** On the iPod Video, the audio chip runs at 3.0 V, as on a stock iPod. Rockbox has used 2.5 V there since 2008 to save battery. The change comes from [ProkBox](https://github.com/prokbox/prokbox5g). Its battery cost hasn't been measured yet. The iPod Photo already ran its audio chip at 3.0 V.

## Settings in detail

**Backlight.** Settings › Backlight goes from Off through 2, 5, 10, 15, 20 and 30 seconds to Always. It's 10 seconds at first, and it applies on battery and on power alike. Right under it, **Always On When Charging** keeps the screen lit while the iPod has power from a charger, a computer, a dock or a car. Under that, **Dark on Hold** turns the screen off as soon as you slide Hold on. Both are off at first. With Dark on Hold off, the screen stays lit under Hold until the Backlight time runs out, as on a stock iPod. Sliding Hold off lights the screen either way. The light comes on and goes out at once, with no fade. It stays on while RockWheel starts and while Updating Library runs, and the Backlight time counts from the screen that comes next.

**Night Shift.** Settings › Night Shift makes the screen warmer and less blue. It goes from Off through 10 to 100% in steps of 10, and 100% is the warmest. RockWheel tints every pixel on its way to the screen, so covers, photos and Cover Flow are tinted too. As you move through the list, the screen takes on each value. Menu goes back to the old one, and Select keeps the new one. Night Mode has a Night Shift of its own. While Night Mode is on, its own value replaces the one in Settings. If Night Mode's value is Off, the one in Settings stays.

**Night Mode.** Its first row is Off, On or Automatic. With Automatic, it turns on by itself at the time in Starts and off at the time in Ends. Both rows are under Night Hours. Its menu then shows your hours, such as "On from 22:00 to 07:00 each night." On and Off stop the schedule. A schedule set in an earlier version is on Automatic with the same hours.

**Brightness.** Settings › Brightness shows a bar with a sun at each end, under "Choose a brightness and press Select to continue." The screen changes as you turn the wheel. The value shows as a percentage, from 3% to 100%. **Brightness Shortcut** is off at first. With it on, press Select and Menu together to open a brightness bar. It works in lists, Now Playing, Cover Flow, Photos and Search, but not in games, on the on-screen keyboard or in Extras' clock. The bar takes the foot of the screen. Each click of the wheel is one step: 32 on the Video, 31 on the photo. It closes 2 seconds after your last turn, or when you press any button. That press does nothing else. In Now Playing's menu, Brightness opens the same bar over Now Playing.

**USB.** Settings › USB has three values. Each shows a hint while you choose.

- **Sync** is the default. It gives the computer the iPod's disk, as before.
- **Charge Only** gives the computer no disk. The iPod charges and shows "Charge Only: not syncing." To sync once, hold any button as you connect it.
- **Ask Every Time** asks "Sync with this computer?" when you connect. If you choose Sync, the iPod shows "Do not disconnect." and gives the computer the disk. If you choose Charge Only or press Menu, it shows the charging screen. Until you answer, the iPod only charges. If you hold a button as you connect, it syncs at once.

After you eject the iPod in Finder with the cable still in, the iPod takes its disk back and shows the charging screen at once. As after any sync, the iPod updates the library behind that screen. Updating Library appears over the charging screen when the library has changed. If the computer doesn't let go of the disk within 3 seconds, the iPod shows "OK to Disconnect" instead. A wall charger works as before. After you unplug the iPod, the screen you left comes back complete first. The library is then updated behind it in the same way.

**The battery percentage.** RockWheel measures the battery by its voltage, which dips under load and rises again. The percentage shown follows a slow average:

- on battery power it never goes up, and short dips don't move it;
- it falls one step at a time, never faster than a battery of the capacity set in Settings › General › Battery Capacity can run down;
- below 10%, it follows the measurement at once;
- after a finished charge, it stays at 100% for up to an hour while the battery settles, then follows the measurement;
- if you unplug before the charge finishes, it comes down to the measurement within about two minutes;
- after a restart on battery power, it starts where it was, unless the measurement differs by more than 20%.

The iPod still turns itself off at the same battery voltage as before. Set Battery Capacity to your battery's capacity, especially after you've put in a new or bigger battery. RockWheel uses it to pace the percentage and to time the hour at 100% after a charge.

**The clock.** When you sync with Finder, it sets the iPod's clock, as it does on a stock iPod. Otherwise, set it in Settings › Date & Time.

**About.** About has three cards. Press Select or ⏭ to go to the next one, ⏮ to go back, and Menu to leave. After the last card comes the first again. The wheel does nothing there. The ⏮ and ⏭ buttons on a remote or a dock change the song, as in a list.

- The first shows the iPod's name over a bar of how its disk is used: Audio, Photos, Other and Free.
- The second has your library's numbers, the battery and the last sync.
- The third has the version of RockWheel and Rockbox, the serial number, the format and the capacity. A Model row appears when Apple's flash has the model number.

RockWheel counts what fills the disk at the end of Updating Library after each connection to a computer, and at the first start of 2.2.0. Audio is every file with a music extension outside hidden folders, and Photos is everything in `/Photos`. Until the count is done, the bar shows Used and Free. The time the count takes is in `health.log`.

## Cars, docks and the Radio Remote in detail

**Settings › Car** has three modes, each with a hint. Finder sees the iPod the same way in all three. A change takes effect at once while a car or a computer is connected. The iPod leaves the USB connection for half a second and comes back in the new mode. A car sees this as an unplug and a plug-in, so its music pauses and resumes. With only a charger connected, the change waits for the next connection. So does a change made by Reset Settings or by loading a settings file.

- **Standard (iAP)** is the default. It's for cars, docks and speakers made for the iPod. Over USB, the iPod offers a computer its disk and offers a car the iPod's accessory protocol (iAP), as before.
- **iPhone Mode (iAP 2)** is for newer cars that only take an iPhone. It's experimental and built on PodBox's iAP2 code. While it's on, RockWheel reserves memory for it from the music buffer: a block for the connection and the car's cover, and 12 bytes for each song in the library. It takes this memory when you turn iPhone Mode on and at Updating Library, never while a car connects. A car in iPhone Mode never gets the iPod's disk.
- **USB Drive** is for cars that play music from USB sticks. The iPod first connects as an iPod, so a computer sees an ordinary iPod and Finder syncs as usual. If the car hasn't chosen how to use the iPod 3 seconds after its first request, the iPod leaves the connection and comes back half a second later as a plain USB drive. A car made for the iPod that chooses the iPod's car connection gets the plain drive at once. A charger never starts the switch, since it asks nothing. The plain drive acts like an ordinary USB flash drive, with the names "RockWheel" and "USB Drive". It keeps the iPod's serial number and disk. It stays a plain drive until you unplug the cable or change Car. While the car holds the disk, the iPod shows its USB screen. When the car lets go of it, Updating Library runs, as after any USB session.

A car can use iAP in Standard or iPhone Mode even while Settings › USB is on Charge Only or the iPod is asking whether to sync. Your answer to the question only affects the disk. In USB Drive mode, Charge Only gives the car no disk.

**What a car can do in Standard.** It can browse by genre, artist, album, composer, song and playlist, start what you choose, show the song's details and its cover, and skip songs, albums and playlists. The music goes to the car as digital audio over USB. When an audio packet is lost on the cable, RockWheel sends it again up to three times, so the sound doesn't crackle. If a car changes repeat or shuffle, your own settings come back when you unplug. A car's requests are answered on a thread of their own, so a request that waits for the library doesn't hold up USB.

**Covers in iPhone Mode.** The car gets the picture stored in the song file, as an iPhone sends it. The picture has to be a standard JPEG of up to 512 KB. Otherwise RockWheel makes a JPEG from the largest copy of the cover on the iPod: Finder's large cover, then its 200-pixel cover, then the picture Now Playing uses. While a plugin such as Cover Flow is open, it makes the car's cover from the picture Now Playing uses, without reading the disk. When the song changes, the new cover goes with the song if the cover is ready within a second. Otherwise the cover follows shortly after. On an iPod with a hard drive, RockWheel wakes the drive 3 seconds before a song ends when another song follows by itself, so the next cover can be read in time. It reads nothing ahead, and the drive goes to sleep as before.

**The car's song list in iPhone Mode.** RockWheel saves the list of songs it gives a car in `.rockbox/iap2_table.dat`, with a stamp of the library it was made from. When you choose iPhone Mode, RockWheel reads the file if the stamp matches. Otherwise RockWheel makes the list again under the Updating Library screen and saves it. Updating Library keeps the file up to date while iPhone Mode is on. It also does so after you switch to another mode, as long as the file is there. For that step it takes memory from the music buffer while the music is stopped. Delete the file if you don't plan to use iPhone Mode again.

**The accessory log.** Whatever an accessory and the iPod say to each other over the dock connector or USB is kept in an 8 KB buffer in memory. It's written to `.rockbox/accessory.log` when you connect the iPod to a computer and at a clean power-off. Nothing is written while you use the accessory. The file moves to `accessory.old.log` once it reaches 64 KB. It can include the song details your car asked for. It also notes what a car asks over USB before it starts talking to the iPod: the connection it chooses, its other requests and those the iPod refuses. USB Drive's switch to a plain drive is noted there too. The iPod notes nothing for a computer's ordinary connection, so a computer alone leaves no file. If a car, a dock or the Radio Remote doesn't work, please attach the log to an issue.

**The Radio Remote.** When Apple's Radio Remote is plugged in, Radio appears in the main menu after Extras, and Radio Region appears in Settings. They go away when you unplug it.

- **The screen** follows the stock iPod's. The frequency sits above a dial, with your favorites marked on it. The wheel tunes in the region's steps and speeds up as you turn faster.
- **Favorites.** Hold Select to add or remove one. ⏮ and ⏭ go through them, and with no favorites they search for a station. Held, they always search. Favorites are kept in `.rockbox/fmpresets/Favorites.fmr`.
- **RDS.** Select switches between the dial and the station's name and song. On that view, the wheel sets the volume.
- **Standby.** Play puts the radio on standby and turns the tuner off. Press Play again to go back to the same station. Holding Play turns the radio off. In standby, the iPod sleeps after 2 minutes.
- **Leaving it.** Menu leaves the radio playing. Its frequency then shows beside the main menu, and the Now Playing row takes you back to the radio.
- **Regions.** Americas, Asia, Australia, Europe and Japan. Asia tunes in 100 kHz steps.
- **The tuner** is on only while you use the radio. With the remote plugged in and music playing, it stays off.
- **The remote's buttons** work in every list and while the screen is dark, also with Hold on. The remote's Play only plays and pauses. With the radio on, it pauses and resumes the radio without leaving the screen you're on. ⏮ and ⏭ on the remote change songs when you let go. Its volume buttons set the volume everywhere.
- **Memory.** Opening the radio stops the music. The first time you open it, the radio's screen and fonts take memory from the music buffer. They keep it after you leave the radio, so the music buffer is that much smaller.

## Last.fm in detail

Settings › Playback › Last.fm is on by default. The iPod then keeps `/.scrobbler.log` at its root, in the Audioscrobbler format that Last.fm uploaders read.

- **What counts.** A song longer than 30 seconds counts once what you actually heard reaches half its length or four minutes. Seeking and pausing add nothing. Repeat One counts each loop. Podcasts and audiobooks are left out.
- **The clock.** A play heard while the iPod's clock isn't set, for example after the battery ran flat, isn't logged: Last.fm would refuse its date. A sync with Finder sets the clock. Without Finder, set it in Settings › Date & Time.
- **Stopped part-way.** A song you stopped part-way, with its place kept, waits. If you resume it within seven days, it counts as the same play, even across a restart.
- **When it's written.** The log waits in memory. It reaches the disk at USB connection, at power-off, when the iPod goes to sleep, or when the disk is idle anyway after the music stops. It never wakes the disk for this. With the battery at 15% or less, it's written at every idle moment.

**The app's Last.fm helper** runs on a Mac or Windows. Turn on Send my plays to Last.fm in the app's options and sign in once in your browser. A small helper then runs in the menu bar or the notification area. Whenever a RockWheel iPod is connected, it sends the plays in the log in batches, and keeps a record so that no play is sent twice. Once Last.fm has answered for every play, it empties the log. The log has no time zone, so the helper uses your computer's. Your Last.fm session is kept in the Keychain or the Credential Manager. The helper talks only to Last.fm, and sends each play's artist, title, album, length and time. Last.fm only takes plays from the last two weeks, so connect the iPod at least that often. The Linux app has no Last.fm helper yet.

You can use any other uploader that reads `.scrobbler.log` instead, or turn Last.fm off on the iPod.

## Instant Mix in detail

Instant Mix reads `.rockbox/instant_mix.dat`, a list of each song's closest matches. [Music Sync](https://github.com/harry42203/music-sync) writes it at each sync from a running [harmonie](https://github.com/mxschll/harmonie), with each song's styles, tempo and danceability (version 2 of the file). Without Music Sync, `tools/instant_mix.py` makes it from a copy of harmonie's database, without the styles (version 1); the steps are below. harmonie's database stays where it is: it holds about 5 KB for each song, too much for the iPod's memory. The iPod's file holds 40 matches for each song, about 6 MB for 20,000 songs.

1. Let harmonie finish scanning your library.
2. Copy `harmonie.db` from harmonie's data folder while harmonie is idle, with `harmonie.db-wal` if there is one, or take a copy with `sqlite3 harmonie.db ".backup copy.db"`.
3. Connect the iPod and run, with Python 3, numpy and mutagen installed:

```
python3 tools/instant_mix.py --db harmonie.db --ipod /path/to/the/mounted/iPod
```

On Windows, give the iPod's drive letter: `py tools\instant_mix.py --db harmonie.db --ipod F:`.

The script matches each song on the iPod to harmonie's by its folders and file name without the extension. A library converted to MP3 in the same folders still matches: `Artist/Album/01 Song.flac` on the server is `Music/Artist/Album/01 Song.mp3` on the iPod. Songs that don't match that way are matched by their artist, album and title. For songs synced with Finder or iTunes these come from the iPod's own iTunesDB, so matching a whole synced library takes seconds; other songs' tags are read from the files, which takes a few minutes for thousands over USB. It tells you how many matched, writes the file, and only offers matches that are on the iPod. Run it again after adding music, or after harmonie has analysed more. `--dry-run` shows what it would write.

A mix starts with the song you chose, then picks each next song from those closest to the last few songs and to the first one, so it moves along without losing the sound you started from. It doesn't play a song twice while there are others nearby, doesn't play two versions of one song close together, and avoids playing the same artist twice in a row when another song fits about as well. Songs are added ten at a time as the list nears its end. Start other music, or turn Instant Mix off, and the mix stops adding songs.

With a version 2 file, **Instant Mix Genre** weighs each candidate by how much of its style it shares with the song the mix started from. Balanced counts the seed's own styles in full and its genre's other styles by half ("Rock---Post-Punk" for a "Rock---Shoegaze" seed), and never lets a song fall below 40% of its weight by sound. Strict counts only the seed's own styles and lets the rest fall to 2%, so the mix stays in them while any are near. Off, and any version 1 file, goes by sound alone.

**Save Mix as Playlist** saves the mix as it stands, songs played and to come, as one of the iPod's own playlists, in Playlists › Unsynced. The suggested name is "Style Mix" when one style makes up more than half of the songs' style likelihoods, "Style & Style Mix" when two do, and otherwise "Mix from" the first song's title. A name already taken gets the day ("Shoegaze Mix · 5 Dec"), then a number.

**Daily Mixes** are made from the file and the iPod's own plays, ratings and last-played times. A play counts half after 120 days and less after that, and a rating of four stars or more counts as four plays. Each style with at least 6% of that listening gets a mix, six at most, most played first. A mix has up to 50 songs: about 40% are songs you've played in that style, those played more and more recently likelier, and the rest are songs of the style you haven't played, like your most played, the closest likelier. Short of unplayed songs, it takes more played ones. No artist appears more than three times, and two versions of one song don't both appear. A style needs at least ten songs for a mix.

They're written to `Playlists/Daily Mixes`, a folder that is theirs alone: its playlists are replaced each time, so save one under another name to keep it. They're made at the first start of a day, when Playlists opens on a new day, and when a sync brings a new file; Refresh Daily Mixes makes a new draw at once. Nothing is made without the clock set, before Updating Library has finished, or from a version 1 file.

If the file is missing, cut short, damaged, or from another version, or the song isn't in it, songs play exactly as they would without Instant Mix and **Start Instant Mix** isn't offered. The iPod checks the whole file the first time it uses it after the file changes, which takes about a second for a large library. Songs deleted since the file was made are skipped.

## Limits

- The playback queue holds the whole library, up to 65,000 songs, if the iPod has the memory for it when it starts. Otherwise it holds at most 32,000.
- With more than 65,534 songs, or without the memory for it, the Songs list can only be sorted by name.
- On a 32 MB iPod Video, the library holds about 58,000 songs when it's first built and about 54,000 when a sync adds songs to it. These figures come from an emulator, with names of average length; longer names lower both. If a sync brings more songs than fit, the iPod says so and leaves the new songs out, but your removals, play counts and ratings still go through, and the new songs are tried again at the next sync. Songs you sideloaded past that point are left out too, and the iPod tries them again at every start.
- Libraries much larger than 25,000 songs haven't been tested on an iPod. In the simulator with 32 MB of RAM (tested with 1.4), the theme may not load if the iPod restarts straight into Updating Library.
- Music purchased from iTunes plays unless it has copy protection. Protected songs and audiobooks appear in the library, but RockWheel reports that it can't play them. Apple Music subscription tracks aren't supported.
- RockWheel doesn't play video. To watch videos on the iPod Video, start the stock firmware, which shares the same library, by turning the Hold switch on while the iPod starts.
- Podcast playback positions and completion don't sync back to Podcasts on the Mac.
- The high-resolution covers that Finder prepares have only been tested with Finder on macOS 26, not with iTunes on Windows or iOpenPod.
- Hindi and Thai song titles are displayed, but their combining marks can be misplaced. Neither language is available for the menus.
- Search can't enter Chinese characters or Japanese kanji. Names written in them appear in the library, but Search can't find them. The letter ring has the alphabets used in your library: Latin, Russian, Greek, Hebrew, Arabic, Thai, Korean and Japanese kana.
- Playlists created on the iPod, On-The-Go included, stay on the iPod. Finder and iTunes don't import them into your computer's library. That includes playlists you copy into `/Playlists`.
- A line in a playlist file that names no song in the library shows as "(ERR)" in Up Next, and Now Playing counts it among the playlist's songs.
- In a car's lists, two albums with the same name by different artists appear as one album.
- Two users have played music from RockWheel 2.2.0 in their cars, one in iPhone Mode and one in Standard. The car changes in 2.2.1 haven't been tried in a car yet. Syncing with iTunes on Windows hasn't been tried in iPhone Mode or USB Drive.
- In USB Drive, a car made for the iPod that chooses the iPod's car connection hasn't been tried on any device. It's also unknown whether a stereo that has already shown "USB not supported" looks at the iPod again when it comes back as a plain drive.
- Waking a hard drive before a song ends, for a car's next cover, has been checked only in tests, not on a hard drive.
- If more than eight song files have tags that can't be read, or together they're larger than 16 MB, the library is checked in full at every startup and after every connection.
- On the iPod Photo, Various Artists is cut short in German, Bulgarian and Japanese album rows, as long album artist names are.
- If Finder synced an audio-only `.mp4` file, About counts it as Other, not Audio.
- On Linux, the app runs only on x86_64. `install.sh` runs on x86_64 and ARM.

## Diagnostics and troubleshooting

**Files to attach to an issue,** all in `.rockbox` on the iPod:

- `health.log` records errors and when they happened. It also records how long the processor ran at each speed, and which formats played on which core. It's written at USB connection and at power-off. It has nothing that identifies your iPod. Two of its lines can name a song or an album: a song file the iPod couldn't read, and the first album the check for damaged covers found.
- `drive.txt` describes the drive without its serial number.
- `crash.log`: after a crash or a freeze, the next start writes what happened there, with RockWheel's version. The crash screen and the freeze screen ask you to send this file. Older records move to `crash.old.log` once the file reaches 16 KB.
- `accessory.log`, for a car, a dock or the Radio Remote: see [the accessory log](#cars-docks-and-the-radio-remote-in-detail).

**The app** has Copy Report on every error screen, and Check iPod shows what it found. Neither contains the serial number, the computer's name or your home folder's paths. On Linux, the report names the kernel and the system with its version, such as "SteamOS 3.9.5."

**The iPod doesn't appear.** On the stock firmware, it has to be set for disk use in Finder or iTunes before the app can see it. On RockWheel, check that Settings › USB isn't on Charge Only, or hold a button as you connect it.

**The iPod doesn't start.** Its disk mode still works. Hold Menu and Select until it restarts, then hold Select and Play. In disk mode, the app can finish or undo an interrupted change, or you can restore the iPod in Finder or iTunes.

**A conversion that stopped half-way.** If the app says the disk has neither format whole, restore the iPod in Finder. That gives it Apple's software and the Mac format again. Then run the app again.

**macOS doesn't let the app reach the iPod.** Allow it in System Settings › Privacy & Security › Files and Folders › Removable Volumes. If the app asks for Full Disk Access, turn it on in System Settings › Privacy & Security › Full Disk Access. You can turn it off again afterwards.

**Linux doesn't let the app or the script reach the iPod.** The account needs a password, and it has to be allowed to administer the system. On a Steam Deck, set the password with `passwd` in Konsole. If the app says udisks2 is missing, install your system's `udisks2` package.

**Settings files.** A damaged or hand-edited `config.cfg` with a number out of range is brought back into range as it's read.

## Performance

[Performance measurements](performance.md) compares RockWheel with Rockbox, with earlier RockWheel builds and with the stock firmware, and describes the changes behind the numbers. Those figures are for RockWheel 1.4 on the test iPod Video, with about 13,000 songs and 32 MB of RAM. There, Songs opened in 0.21 seconds, and album art appeared 0.07–0.25 seconds after a track change.

Measured on the test iPod Video for 2.0:

- **Sleep.** Awake, idle and with the screen dark, the iPod draws 21.9 mA. Asleep, it draws 11.8 mA, as the audio chip is put in standby and the processor slows to 24 MHz. 1.4.1 had no sleep: it turned off. The iPod Photo's sleep hasn't been measured.
- **Updating Library.** After three songs were added, the Songs step took 2.54 seconds instead of 2.83.

No user-facing speed figures are claimed for the move of decoding to the second core, for the covers of sideloaded songs, for 2.2.0's changes to Updating Library and the eject, or for the iPod Photo.

## Build from source

Build the Rockbox ARM toolchain with `tools/rockboxdev.sh --target=a`, then build the firmware:

```sh
mkdir build && cd build
../tools/configure --target=ipodvideo --type=n
make -j8 && make zip     # gives rockbox.zip
make gameszip            # gives rockbox-games.zip, the extra games
```

For the iPod Photo, use `--target=ipodcolor`. For a bootloader, use `--type=b`. For the simulator, use `--type=s`, then run `make -j8 && make install && ./rockboxui`. The screenshots in the README were made with the simulator.

`make -C tests check` builds parts of the firmware for the Mac: the sort keys, the iTunesDB and ArtworkDB readers, the codecs, the wheel and others. It checks them under AddressSanitizer and UBSan. `tools/crash_symbols.py` names the addresses in a `crash.log`, using the build its record names.

**ipodpatcher for Linux.** `make` in `utils/ipodpatcher` builds it for the system you're on. The release's files are static builds with musl, which run on any 64-bit Linux system. To build them, run `make CC=musl-gcc LDFLAGS=-static` there. Ubuntu's `musl-gcc` also needs the kernel's headers (`linux`, `asm` and `asm-generic`) on its include path. The code needs no changes for Linux.

The app is built from [RockWheel-Installer](https://github.com/ssarkisy/RockWheel-Installer); its README describes how, for Linux too.
