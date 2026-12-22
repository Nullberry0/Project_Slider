#pragma once // just good to have so it doesnt get coplied multiple times 

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h> // Text render engine
#include <nlohmann/json.hpp>
#include <utility>

#include "UI.h"
#include "Menu.h"
#include "Types.h"

using std::unordered_map;
using std::string;
using std::vector;

using json = nlohmann::json;

void RenderFile(const vector<Slide> slideshow, int openPageIndex, SDL_Renderer* renderer, RenderVars renderVars, unordered_map<string, unordered_map<int, TTF_Font*>> &fonts, unordered_map<string, SDL_Texture*> &images);

void RenderViewRect(SDL_Renderer* renderer, RenderVars renderVars, Color bgColor);

void Clamp(int& value, int min, int max);
float Min(float value1, float value2);
float Max(float value1, float value2);
float square(float n);

int GetPageCount(const nlohmann::json jsonFile);

vector<Vector2> CalcSecDerivs(vector<Vector2> positions);

void RenderOutline(SDL_Renderer* renderer, int openPageIndex, vector<Slide> slideshow, RenderVars renderVars);
void ConvertCanvasToScreen(Size2D &size, Vector2 &pos, const RenderVars renderVars, const bool changeSize);

SDL_Texture* GetImage(string src, unordered_map<string, SDL_Texture*> &images, SDL_Renderer* renderer);
bool IsPointInBox(Vector2 pos1, Vector2 pos2, Vector2 point);

MenuState RenderMenu(SDL_Renderer* renderer, RenderVars renderVars, MenuState menuState, unordered_map<string, SDL_Texture*> &images, Uint32 ticks);

void RenderRoundedRect(SDL_Renderer* renderer, SDL_FRect rect, float roundness);
vector<SDL_Vertex> GetCircle(SDL_Renderer* renderer, Vector2 pos, Color drawColor, int radius, bool doRender);

void RenderShatterSquares(SDL_Texture* oldSlide, vector<ShatterSquare> shatterSquares, SDL_Renderer* renderer, RenderVars renderVars);

void RenderUIButtons(SDL_Renderer* renderer, RenderVars renderVars, vector<UIElement> UIElements, unordered_map<string, unordered_map<int, TTF_Font*>> &fonts);
void ConvertUIToScreen(UIAnchor anchor, Vector2 pixelOffset, Vector2 relativeSize, Size2D pixelSize, RenderVars renderVars, Vector2 &pos, Size2D &size);

void RenderText(SDL_Renderer* renderer, string content, string src, int fontSize, unordered_map<string, unordered_map<int, TTF_Font*>> &fonts, Color color, Vector2 pos);

TTF_Font* GetFont(string src, int fontSize, unordered_map<string, unordered_map<int, TTF_Font*>> &fonts);

void RenderLaser(SDL_Renderer* renderer, vector<Vector2> &positions, RenderVars renderVars);