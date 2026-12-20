# Chameleon Screen

Part of [Chameleon Tweaks](https://github.com/nhaas11/chameleon-tweaks): everyday system settings for openSUSE.

Screen savers for KDE Plasma 6. Plasma can dim, lock and turn off the screen, but it has no screen
savers; Chameleon Screen adds them. After the minutes you choose without keyboard or mouse use, a
screen saver fills every monitor. Any key, click or mouse movement ends it.

## Screen savers

- **Aurora**: soft glows and translucent ribbons of colour that drift and slowly change hue.
- **Gecko**: the screen goes dark, two green eyes blink open and a little gecko comes out of the
  dark. Each visit is different: it climbs the wall, chases a firefly, hangs upside down or just sits
  and stares back, then slips off an edge until the eyes open somewhere else. Its size can be Small,
  Normal, Large or Extra Large.
- **Drifting Clock**: a large clock and date that glide around the screen, so nothing stays in one place.
- **Message**: your own text (at first "Chameleon") gliding across the screen at a new height on
  every pass, in the text and background colours you choose.
- **Photo Frame**: pictures from a folder you choose (your Pictures folder at first), in random order,
  each zooming in slowly and cross-fading to the next. JPEG, PNG, WebP, AVIF and HEIC.

## Install

With Chameleon Tweaks: open it and click Install next to Chameleon Screen. Or:

```
sudo zypper install chameleon-screen
```

(after adding the Chameleon Tweaks repository; see its README).

On **Kalpa** (also Aeon and MicroOS), the system is read-only and changes only through
`transactional-update`. Add the repository and install in the same new snapshot, then restart:

```
sudo transactional-update run zypper addrepo --refresh https://download.opensuse.org/repositories/home:/nhaas1234:/ChameleonTweaks/openSUSE_Tumbleweed/home:nhaas1234:ChameleonTweaks.repo
sudo transactional-update --continue pkg install chameleon-screen
sudo reboot
```

Answer **a** (always trust) to the signing-key question. Updates come with the system's own
automatic updates. (The Chameleon Tweaks app can't install apps on read-only systems yet.)

Chameleon Screen keeps its settings and its login entry in your home folder, so nothing else changes
on Kalpa.

## Use

Open **Chameleon Screen** from the application menu. Pick a screen saver to see it in the preview,
or press **Preview Full Screen**. Turn on **Start the screen saver**, choose the minutes and press
**Apply**. It starts at once and after every login. Closing the window with changes not applied asks
whether to apply them.

- It doesn't start while something keeps the screen on, such as a video playing in a browser or a
  game, and it closes when the screen locks.
- Plasma's lock screen and screen turn-off still come at the times set in System Settings. If Plasma
  locks the screen before the screen saver would start, the window says so.
- From a terminal: `chameleon-screen --preview aurora` (or `clock`, `photos`) shows one at once.

## How it works

`chameleon-screen --watch` runs from `~/.config/autostart/chameleon-screen-watcher.desktop` (Apply
writes or removes it). It uses KDE's idle detection (KIdleTime), asks Plasma's power management
whether anything keeps the screen on, and asks the lock screen whether it is active. The screen savers
are Qt Quick (QML) scenes, one full-screen window per monitor. The settings window is Kirigami and
Kirigami Addons (`qml/Settings.qml`), in the style of the other Chameleon Tweaks apps. Settings are in
`~/.config/chameleon-screen/settings.ini`.

## Build

```sh
sudo zypper install cmake gcc-c++ kf6-extra-cmake-modules kf6-kconfig-devel kf6-kidletime-devel qt6-base-devel qt6-declarative-devel
# to run the settings window: kf6-kirigami-imports kf6-qqc2-desktop-style kirigami-addons6
cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build && (cd build && ctest)
```

Not an official openSUSE or KDE product. MIT License.
