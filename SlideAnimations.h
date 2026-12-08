#pragma once

#include <iostream> 
#include <cmath> 
#include <random> 

#include "Types.h"

using std::vector;
using std::decay_t;
using std::is_same_v;

void StartTransitions(const vector<Slide> slideshow, Color &currentBgColor, Color &targetBgColor, float &bgColorInterpolateSpeed, Vector2 &additionalViewportOffset, ScreenShakeVars &screenShake, int pageIndex, vector<ShatterSquare> &shatterSquares, RenderVars renderVars);

void UpdateScreenShake(float deltaTime, ScreenShakeVars &screenShake, Vector2 &additionalViewportOffset);

void HandleObjectAnimations(InputState input, vector<Slide> &slideshow, int pageIndex, int &latestObjAnimInQueue, float &objAnimDelayTimer, float deltaTime);
float PickRandom(float a, float b);

void UpdateShatterSquares(vector<ShatterSquare> &shatterSquares, float deltaTime, RenderVars renderVars);