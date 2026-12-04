#pragma once

#include <cstdint>

union SDL_Event;
struct SDL_Window;

namespace Libs::CrossCreaseChat {
void Initialize(SDL_Window* window);
void Shutdown();
bool ProcessInput(const SDL_Event& event);
bool Typing();
void Suspend();
void Tick();
bool Visible();
uint64_t Revision();
void Draw(float width, float height);
}
