# Changelog

Releases of **Case West Recomp Forward**, newest first. It continues from the
[original port](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp), which ended at v1.1.2.

## [Unreleased]

## [1.7.2] - 2027-01-02

For Windows, macOS, Linux and the Steam Deck. The number follows Case Zero Recomp Forward 1.7.2.

- Fixed: on ultrawide screens, the title screen was zoomed in and lost a quarter of its height. It now shows the
  whole picture, with more of the scene at the sides. On 16:10 screens it no longer loses its sides.
- Fixed: in cutscenes on ultrawide and 16:10 screens, objects and even heads popped in and out near the
  edges of the picture. The game left out what a 16:9 screen would not show.

## [1.7.1] - 2027-01-01

For Windows, macOS, Linux and the Steam Deck. The number follows Case Zero Recomp Forward 1.7.1.

- Short stalls, for example on a PC that is low on memory, no longer cut the sound. The game now keeps
  a tenth of a second of sound ready, so sounds play that much later than before.
- Fixed: in long sessions, the sound could slowly fall behind until small pieces of it were skipped.
- Fixed: a fault in one sound could silence others for the rest of the session. It was found in the
  code, and no player has reported it.
- The log now says when sound dropped out, and is much shorter, so a bug report holds more of it.
- The performance panel can now show only the frame rate, or the frame rate and its graph. Each press
  of F6 goes one step further: frame rate, with the graph, the full panel, off. The same choice is in
  the settings menu.

## [1.7.0] - 2026-12-31

A pre-release for Windows, macOS, Linux and the Steam Deck. The number follows Case Zero Recomp Forward 1.7.0.

- With more than one screen, the launcher opens on the one under the mouse pointer, and the game opens on
  the one the launcher was on. Both always opened on the main screen.
- Fixed on Mac: the game's window jumped down when its title bar was clicked.
- A frame cap now keeps exact step with the screen. It was a tiny bit fast, so the delay grew slowly and
  then dropped back, about every two minutes at 72 fps on a 144 Hz screen. On Mac the cap also follows the
  screen's real refresh rate, which is never quite the one the system reports.
- On Mac, with a frame cap on, the game prepares two frames ahead instead of three, so it reacts sooner. A
  Mac that cannot hold its cap may run slightly slower.
- On Mac, MetalFX upscaling is off by default again. On a 5K screen with an M4 Pro it takes about 3 ms of
  every frame, enough to make a crowd uneven at 72 fps and 2560x1440. If your settings were already saved,
  yours stays as it is: turn it off if crowds stutter, or keep it and choose a lower resolution.
- The downloads now work with [RecompLauncher](https://recomplauncher.com): it can check your game
  package, set the game up, change its settings and start it. Started from there, the game keeps
  its saves and settings in that launcher's folder, so saves you already have must be
  [copied by hand](https://github.com/pmarcus93/CaseWestRecompForward/blob/master/docs/install.md#saves-and-settings).
  A new setup there starts full screen at 1080p and 60 fps with VSync, or at 1280x800 on a Steam
  Deck. This has not been tried in RecompLauncher itself yet.
- Started from RecompLauncher, the game reports its achievements to it as you earn them. Of the 12, Double the Fun
  needs online co-op, which this version does not have. Nothing changes if you do not use RecompLauncher.
- Fixed on Mac: X (Square) on a controller could do nothing after a click on PLAY in the launcher, or after a
  click back into the game from another app. The game still counted that mouse click as held, and the left
  mouse button is X. It lasted until the next click.
- New icon on Windows, Mac and Linux: two people on a cliff at dusk. The Mac app has it from the first start,
  instead of taking the picture of the installed game.

## [1.6.1] - 2026-12-30

A pre-release for Windows, macOS, Linux and the Steam Deck. It is this project's first Windows version. Nobody has
played the Windows version yet, and the Linux and Steam Deck versions are still untested too. The number follows Case
Zero Recomp Forward 1.6.1.

- With a frame cap on, the game reads the controller, mouse and keyboard later in each frame, so it should react sooner.
  The gain has not been measured in this game.
- Moving a stick takes effect on the frame that reads it, instead of waiting for the game's next controller poll.
- New setting: quick camera, off by default. The original camera follows the stick more slowly at lower frame rates.
  With this on, below 60 fps it follows as quickly as at 60.
- Zombie detail now starts at 1.0, the original game's level, on every system. It was 2.0 except on
  the Steam Deck. If the game has already saved your settings, yours stays as it is.
- On Mac, the performance panel (F6) now shows when each frame really reached the screen. Before, it
  could miss a dropped frame. A new line says whether late frames were the game, the graphics chip or
  the screen.
- The performance panel (F6) has a new look.
- New setting on Mac: Metal overlay, off by default. It shows Apple's own performance graph while you play, without
  restarting the game.
- On Mac, a new setting, MetalFX Upscaling, makes the picture sharper when the window is larger than the
  resolution you picked. It is on at first, and you can turn it off at any time under Display, without a restart. While
  it is on, picking a resolution no longer changes the size of the window.
- On ultrawide screens, the world is no longer stretched sideways, in play and in cutscenes.
- On ultrawide screens, cutscenes fill the screen with the whole height of every shot, and show more at the
  sides.
- On ultrawide screens, a fix from Case Zero for the view stretching for a moment when the camera is pushed close to
  Chuck in a tight space. Nobody has seen it at work in this game yet.
- On ultrawide screens, the face of Chuck's watch is no longer squeezed.
- On 16:10 screens, such as the Steam Deck's, the world and the face of Chuck's watch now have the right shape. The world was
  too tall. Cutscenes show a little more above and below.
- On Windows, the game's program file now has an icon, a name and a version number, and the download includes
  `msvcp140_2.dll`, a Visual C++ runtime file the program needs.
- The translated game code does less work each time one part of it calls another. The effect on speed has not been measured.
- Fixed: some objects flickered, such as the binder boxes on the top shelf of the first maintenance room. The
  game drew the inside of an object over its outside.
- Fixed: a rare memory error that could crash the game while the menu loads, and could stop it from starting again
  afterwards. It crashed that way in Case Zero; nobody has reported it here. The first start after updating may be
  slower, because the game rebuilds a file that the error could have damaged.

## [1.5.0-alpha.1] - 2026-12-27

For macOS, and untested for Linux and the Steam Deck.

The changes since the original v1.1.2. Most come from
[Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward), whose version numbers this
project now follows. Everything here was measured on one Mac with an M4 Pro. The Linux and Steam Deck versions pass
automated checks without a graphics card, and nobody has played them yet. Windows follows in a later version.

The project is now called Case West Recomp Forward, and its page is
[pmarcus93/CaseWestRecompForward](https://github.com/pmarcus93/CaseWestRecompForward), so it is not mistaken
for the original project's. Old links still work.

### Freezes and crashes

- Apple Silicon Macs: the game no longer freezes in crowds. In a test level v1.1.2 froze or crashed in 9 of 15
  runs, and the fixed game in none of 10.
- There is 8 MB more for loading the world around you. Two of three levels tested left only 0.9 MB free, and the
  game crashes when that runs out.
- Mods that add zombie types used memory that is no longer set aside. They can now crash the game unless you set
  `CW_ZOMBIE_HEAP_GROWTH_MB=16`.
- Parts of the game's code that the translation had cut short now run in full.
- Closing the game could fail before it saved its prepared graphics data, which made the next start slower.

### Performance

- The game's two main threads need 15% and 17% less processor time in a zombie fight.
- The scene is drawn once per frame. The Xbox 360 had to draw it in two halves. In three test runs the graphics
  chip's time went from about 3.7 to 3.0 ms a frame.
- Macs: sending a frame to the graphics chip takes about half the processor time it did.
- Shorter hitches when the game sets up or removes many objects with sounds. Leaving a level for the main menu
  spent 307 ms waiting for the audio thread, and now 2 ms.
- New textures are prepared on other processor cores.

### Display and frame pacing

- With VSync on and a frame cap below the screen's refresh rate, each frame stays on screen for the same time. At
  60 fps on a 120 Hz screen, 0.8% of frames did before, and all of them do now.
- The frame cap offers only rates your screen can show evenly. A saved cap that does not fit runs at the nearest
  one that does.
- Macs: the picture is sharp on high-density screens. 1280x720 was drawn at 1058x596 and stretched.
- Macs: the display modes are Window and Fullscreen, and switching between them rebuilds the picture fewer times.

### Picture

- Objects should no longer show another object's picture or a mix of two.
- Textures from places you have left no longer pile up in graphics memory. Past 512 MB, the game frees those it has
  not used for longest.

### Menus and launcher

- One settings menu in the launcher and in the game, with three tabs, help for each setting and a reset to its
  default. It works with a mouse, keyboard or controller. In the game it is under **Help & Options**, then
  **Visuals**.
- The launcher takes only Case West's own package, as a file or a folder, and says why it refuses another one.
- The launcher is sharp on high-density screens, and choosing **Play** before installing the game no longer closes
  it.
- Join Co-op Game, Friends, Leaderboards and Achievements are gone from the main and pause menus. This project has
  no online play.
- The prompts to change the storage device are gone, because saves have only one place here.

### Controllers

- PlayStation and Nintendo controllers are recognized, and the menus and the game's prompts show their buttons. You
  can also choose the layout yourself. Buttons work by position, so on a Nintendo controller B confirms and A goes
  back.
- Pressing a button on another connected controller, or unplugging the one in use, switches controllers.
- PlayStation controllers should vibrate over Bluetooth, not only over USB. No controller has been tried yet.
- Windows: connecting a DualSense or DualShock 4 with a USB cable should no longer silence the game. This has not
  been tried yet.
- The launcher no longer responds up to half a second late with a DualSense connected.

### Performance panel

- F6 or a row in the settings menu's Game tab shows the time between frames, with processor, graphics, memory and
  heat readings. You can change its corner, layout and opacity.

### Mac app

- It needs macOS 15 or later. v1.1.2 needed macOS 13.
- It uses only the graphics driver it carries, so nothing else on your Mac can take its place.
- It shows the game's own icon in Finder and the Dock once the game is installed.
