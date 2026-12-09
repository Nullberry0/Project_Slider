#include <iostream> 
#include <cmath> 
#include <random> 

#include "Types.h"
#include "SlideAnimations.h"
#include "Editor.h"

using std::vector;
using std::cout;
using std::endl;
using std::visit;
using std::decay_t;
using std::is_same_v;

std::mt19937 generator(std::random_device{}()); // Initialize random seed gen

void StartTransitions(const vector<Slide> slideshow, Color &currentBgColor, Color &targetBgColor, float &bgColorInterpolateSpeed, Vector2 &additionalViewportOffset, 
    ScreenShakeVars &screenShake, int pageIndex, vector<ShatterSquare> &shatterSquares, RenderVars renderVars){

    vector<SlideTransition> slideTransitions = slideshow[pageIndex].slideTransitions;

    if(slideTransitions.size() == 0){
        currentBgColor = slideshow[pageIndex].bgColor;
        targetBgColor = currentBgColor;
        bgColorInterpolateSpeed = -1.0f;
    }

    bool interpolateColorFlag = false;

    for (const auto& slideTransition : slideTransitions)
    {
        visit([&](auto transition){
            using type = decay_t<decltype(transition)>;

            if constexpr (is_same_v<type, SlideTransition_InterpolateBgColor>)
            {
                interpolateColorFlag = true;
                targetBgColor = slideshow[pageIndex].bgColor;
                bgColorInterpolateSpeed = transition.speed;
            }

            if constexpr (is_same_v<type, SlideTransition_ScreenShake>){
                screenShake.frequency = transition.frequency * 6.28318; // 2pi, to make it per second

                screenShake.timer = transition.duration;
                screenShake.duration = screenShake.timer;

                additionalViewportOffset.x = std::uniform_real_distribution<float>(-transition.intensity /100, transition.intensity  / 100)(generator); // random number gen
                additionalViewportOffset.y = (transition.intensity/100) - abs(additionalViewportOffset.x);
    
                if(std::bernoulli_distribution(0.5)(generator) == true){
                    additionalViewportOffset.y *= -1;
                }

                screenShake.originalIntensity = additionalViewportOffset;
            }
            if constexpr (is_same_v<type, SlideTransition_Shatter>){
                shatterSquares = {};
                for(int i = 0; i < renderVars.viewportSize.width / transition.squareSize + 1; i++){
                    for(int j = 0; j < renderVars.viewportSize.height / transition.squareSize + 1; j++){
                        Vector2 pos = Size2D(i,j) * transition.squareSize + renderVars.appliedViewportOffset + (renderVars.windowSize - renderVars.viewportSize) /2;
                        shatterSquares.push_back({
                            ShatterSquare{
                                .size = transition.squareSize - 5,
                                .sizeDecreaseSpeed = static_cast<int>(PickRandom(0.7, 1.3)*100),
                                .pos = pos,
                                .vel = Vector2{0, 0},
                                .crop = {pos.x, pos.y, static_cast<float>(transition.squareSize), static_cast<float>(transition.squareSize)}
                            }
                        });
                    }
                }
            }
        }, slideTransition);
        

    }
    
    if(!interpolateColorFlag){
        currentBgColor = slideshow[pageIndex].bgColor;
        targetBgColor = currentBgColor;
        bgColorInterpolateSpeed = -1.0f;
    }
}

void UpdateShatterSquares(vector<ShatterSquare> &shatterSquares, float deltaTime, RenderVars renderVars){
    for(auto& square : shatterSquares){
        square.size -= square.sizeDecreaseSpeed * (deltaTime * 1.5) + (square.vel.y*0.9); 
        square.vel = square.vel * std::pow(0.9f, deltaTime * 60);
        float amplif = 2;
        if(square.vel.x == 0 && square.vel.y == 0){
            square.vel = Vector2(PickRandom(-16, 16) * amplif, PickRandom(-16, 16) * amplif);
        }
        square.vel.y += 100 * deltaTime;
        square.pos += square.vel;
    }
}

void UpdateScreenShake(float deltaTime, ScreenShakeVars &screenShake, Vector2 &additionalViewportOffset){
    if(screenShake.timer > 0){
        screenShake.timer -= deltaTime;
        float t = screenShake.timer / screenShake.duration;
        float elapsed = screenShake.duration - screenShake.timer;
        t = t * t * t;
        additionalViewportOffset = {screenShake.originalIntensity.x * t * sin(elapsed * screenShake.frequency), 
            screenShake.originalIntensity.y * t * cos(elapsed * screenShake.frequency)};
    }
    else{
        additionalViewportOffset = {0, 0};
    }
}

void HandleObjectAnimations(InputState input, vector<Slide> &slideshow, int pageIndex, int &latestObjAnimInQueue, float &objAnimDelayTimer, float deltaTime){  
    if(latestObjAnimInQueue < static_cast<int>(slideshow[pageIndex].objectAnimations.size()))
    {
        visit([&](auto &animation){
            auto targetElement = std::find_if(slideshow[pageIndex].fileElements.begin(),slideshow[pageIndex].fileElements.end(), [&](const auto element) {return(visit([&](const auto& elementNonVariant){return elementNonVariant.basics.id ==animation.basics.target;}, element));});
            using type = decay_t<decltype(animation)>;
            visit([&](auto& element){
                bool activate = false;
                if(animation.basics.needsPress == true && input.leftMouse == MouseState::Pressed){
                    activate = true;
                }
                if(animation.basics.needsPress == false){
                    activate = true;
                }
                if(objAnimDelayTimer > -998){
                    objAnimDelayTimer -= deltaTime * 1000; 
                    if(objAnimDelayTimer < 0){
                        if(animation.basics.delayms > 0){
                            if constexpr(is_same_v<type, ColorChange>){
                                element.basics.color = animation.newColor;
                            }
                            latestObjAnimInQueue++;
                            objAnimDelayTimer = -999;    
                            return;
                        }
                    }
                }
                if(activate){
                    if(objAnimDelayTimer <= -998){
                        if(animation.basics.delayms > 0){
                            objAnimDelayTimer = animation.basics.delayms;
                        }
                        else{
                            if constexpr(is_same_v<type, ColorChange>){
                                element.basics.color = animation.newColor;
                            }
                            latestObjAnimInQueue++;
                            objAnimDelayTimer = -999;
                        }
                    }
                }
            }, *targetElement);

        }, slideshow[pageIndex].objectAnimations[latestObjAnimInQueue]);
    }
} 

float PickRandom(float a, float b){
    return(std::uniform_real_distribution<float>(a, b)(generator));
}