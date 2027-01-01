# Playing Case West Recomp Forward

## Controls

- **PlayStation, Xbox and Nintendo Switch Pro controllers**, each with its own button icons in the
  game's prompts. The game recognizes the one you connect, or you can choose the layout in the
  settings menu. Buttons work by position, so on a Nintendo controller B confirms and A goes back.
  The How to Play picture still shows an Xbox 360 controller.
- **Other controllers** that SDL recognizes work too, and vibration is supported.
- **Keyboard and mouse**, with the Dead Rising 2 PC scheme: WASD to move, mouse to look,
  left-click attack, right-click aim, Space jump, E to use or pick up, Tab for the map, 1/3 to
  cycle items, arrow keys for the d-pad. Prompts follow whichever you touched last.
- **The photo camera on a keyboard**: hold right-click, press 2 or 3 to raise the camera, left-click
  to take the picture, and use 1/3 or the mouse wheel to zoom.

You can also change the keys with a `kbmap.txt` file beside the `assets` folder.
[The default map](../runtime/cpu/kbm_default_map.h) shows the format.

## Settings worth knowing

In the game, the settings menu is under **Help & Options**, then **Visuals**.

- **On a 21:9 ultrawide screen**, raise Field of View: the original view was made for 16:9.
- **Zombie Detail** can show zombies in full detail from further away than the Xbox did, and
  **Shadow Bias** keeps thin shadows that the original lost.
- **Subtitles** can be in English, French, Italian, Spanish, Japanese or Korean.
- **F6** shows the frame rate. Press it again to add the frame graph, again for the full performance
  panel, and once more to turn it off.

## If something goes wrong

The `README.md` in the download has a troubleshooting section. To report a bug, open an
[issue](https://github.com/pmarcus93/CaseWestRecompForward/issues) and attach `cw_runtime.log`,
which is beside the `assets` folder. For a picture problem, press **F9** when you see it and attach the files it saves. The log says where
they are, on its last `[bugreport]` line.

### Known issues

None of these stop you playing.

- Some spots are shaded slightly differently than on the Xbox.
- On some AMD GPUs, a black square can appear in the middle of the screen during loading screens
  and cutscenes. Switch to another window and back to clear it.

## Debug menu (optional)

The game still carries its developers' own menu. Start the game with `--debug-menu`, then press
**F4** for the menu, or **F2** at the title screen to jump to any case or mission. In the menu,
Up/Down moves, Enter uses, Left/Right changes a value and F4 closes.

- **Linux:** run `./cw_runtime --debug-menu` in a terminal.
- **Mac:** in Terminal, from the game folder, run
  `./CaseWestRecompForward.app/Contents/MacOS/cw_runtime --debug-menu`.

Some entries do nothing, and a few can leave the game in a strange state. Back up a save you care
about first.
