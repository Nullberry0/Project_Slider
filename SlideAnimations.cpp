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

void StartTransitions(const vector<Slide> slideshow, Color &currentBgColor, Color &targetBgColor, float &bgColorInterpolateSpeed, Vector2 &additionalViewportOffset, ScreenShakeVars &screenShake, int pageIndex){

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
        }, slideTransition);
        

    }
    
    if(!interpolateColorFlag){
        currentBgColor = slideshow[pageIndex].bgColor;
        targetBgColor = currentBgColor;
        bgColorInterpolateSpeed = -1.0f;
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

void HandleObjectAnimations(InputState input, vector<Slide> &slideshow, int pageIndex, int &latestObjAnimInQueue){  
    visit([&](auto &animation){
        auto targetElement = std::find_if(slideshow[pageIndex].fileElements.begin(),slideshow[pageIndex].fileElements.end(), [&](const auto element) {return(visit([&](const auto& elementNonVariant){return elementNonVariant.basics.id ==animation.basics.target;}, element));});
        if(animation.basics.needsPress == true && input.leftMouse == MouseState::Pressed){
            if constexpr(is_same_v<decay_t<decltype(animation)>, ColorChange>){
                visit([&](auto& element){
                    element.basics.color = animation.newColor;
                }, *targetElement);
            }
        }
    }, slideshow[pageIndex].objectAnimations[latestObjAnimInQueue]);
} 