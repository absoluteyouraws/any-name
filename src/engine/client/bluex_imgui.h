#ifndef ENGINE_CLIENT_BLUEX_IMGUI_H
#define ENGINE_CLIENT_BLUEX_IMGUI_H

#include <SDL.h>

class BlueXImGui
{
};

bool BlueXImGui_HandleEvent(const SDL_Event &Event);
void BlueXImGui_Render(SDL_Window *pWindow);
void BlueXImGui_Shutdown();

#endif
