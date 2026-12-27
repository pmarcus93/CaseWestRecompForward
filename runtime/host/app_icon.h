#pragma once
// The app's own icon in Finder (macOS): the game's tile, once the player has installed the game.
//
// SDL_SetWindowIcon sets the Dock's icon, and only while the game runs. Finder shows what is
// stored with the .app, and the tile is Capcom's art, so it cannot ship there (png_icon.h).
// The app therefore gives itself the icon from the player's own copy, the way "Get Info" does.
#include <filesystem>

namespace AppIcon
{
// Gives the running .app this picture as its Finder icon. Does nothing outside an .app, or when
// it already has an icon of its own: a player may have chosen one.
void SetOnce(const std::filesystem::path& png);
} // namespace AppIcon
