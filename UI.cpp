#include <SDL3/SDL.h>
#include <iostream> 

#include "Types.h"
#include "UI.h"
#include "Editor.h"
#include "Renderer.h"

using std::string;
using std::vector;
using std::visit;
using std::holds_alternative;
using std::is_same_v;
using std::decay_t;
using std::cout;
using std::endl;

void HandleUIElements(RenderVars renderVars, vector<UIElement> &UIElements, InputState inputState, ButtonModifiableValues &vars){
    for(auto &element: UIElements){
        visit([&](auto &ui) {
            if(ButtonVisibility(element, vars.menuState) == true){

                ui.properties.isVisible = true;
                Vector2 pos;
                Size2D size;
                ConvertUIToScreen(ui.properties.anchor, ui.properties.pixelOffset, ui.properties.relativeSize, ui.properties.pixelSize, renderVars, pos, size);

                if constexpr (is_same_v<decay_t<decltype(ui)>, Dropdown>){
                    if(ui.isOpen){
                        Vector2 checkPos = pos;
                        checkPos.x += size.width/2;
                        checkPos.y += size.height/2; // finds the bottom
                        for(size_t i = 0; i < ui.options.size(); i++){ // loops through each option to draw it
                            DropdownOption &option = ui.options.at(i);
                            
                            checkPos.y += ui.distBetweenOptions; // now at the top of the option we want to draw             
                            checkPos.y += option.size.height /2;

                            checkPos.x -= option.size.width/2;

                            if(IsPointInBox(checkPos, checkPos + option.size, inputState.mousePos)){
                                if(inputState.leftMouse == MouseState::Pressed || inputState.leftMouse == MouseState::Holding){
                                    if(inputState.leftMouse == MouseState::Pressed){
                                        option.isBeingPressed = true;
                                    }
                                }
                                else option.isBeingPressed = false;
                                if(inputState.leftMouse == MouseState::Released){
                                    if(option.func == ButtonFunc::InsertRect){
                                        vars.slideshow[vars.pageIndex].fileElements.push_back({
                                            RectElement{
                                                .basics = ElementBasics{
                                                    .id = 10, // temporary, will need to be real ID
                                                    .pos = Vector2{
                                                        400, 400
                                                    },
                                                    .size = Size2D{
                                                        200, 
                                                        200
                                                    },
                                                    .color = Color{
                                                        255, 255, 255, 255
                                                    }
                                                },
                                                .editorState = ElementEditorState{},
                                                .roundness = 0
                                            }
                                        });
                                    }
                                }
                            }
                            else{
                                if(inputState.leftMouse == MouseState::Released){
                                    option.isBeingPressed = false;
                                }
                            }

                            checkPos.x += option.size.width/2;
                            checkPos.y += option.size.height /2; // if you do the math you will see that this is needed
                        }
                    }
                }
                if(IsPointInBox(pos, pos + size, inputState.mousePos)){
                    if((inputState.leftMouse == MouseState::Pressed || inputState.leftMouse == MouseState::Holding)){
                        if(inputState.leftMouse == MouseState::Pressed){
                            ui.isBeingPressed = true;
                        }
                    }
                    else{
                        ui.isBeingPressed = false;
                    }
                    
                    if(inputState.leftMouse == MouseState::Released){
                        if constexpr (is_same_v<decay_t<decltype(ui)>, Button>) { // only compile if, decay_t removes the & so button& becomes button
                            if(ui.func == ButtonFunc::StartEditing){
                                vars.menuState = MenuState::Editing;
                            }
                        }
                        else if constexpr (is_same_v<decay_t<decltype(ui)>, Dropdown>){
                            ui.isOpen = !ui.isOpen;
                        }
                    }
                    
                }
                else{
                    if(inputState.leftMouse == MouseState::Released){
                        ui.isBeingPressed = false;
                    }
                }
            }
            else{
                ui.properties.isVisible = false;
            }
        }, element);
    }
}

void UpdateLaser(Vector2 mousePos, vector<Vector2> &mousePositions, vector<Vector2> &laserPositions){
    mousePositions.push_back(mousePos);

    laserPositions = {};

    if(mousePositions.size() > 20){
        for(size_t i = 0; i < mousePositions.size()-20; i++){
            mousePositions.erase(mousePositions.begin());
        }
    }

    int pointCount = mousePositions.size();
    if(pointCount < 2) return;

    vector<Vector2> secondDerivs = CalcSecDerivs(mousePositions);
    for(int seg = 0; seg < pointCount-2; seg++){

        Vector2 diff = mousePositions[seg+1] - mousePositions[seg];
        float segDist = sqrt(square(diff.x) + square(diff.y));
        int subCount = Max(1, ceil(segDist));

        for(int sub = 1; sub < subCount+1; sub++){
            // cout << seg << ", " << sub << endl;

            float progress = static_cast<float>(sub) / subCount;
            Vector2 interpolated = LaserInterpolate(mousePositions, secondDerivs, seg, progress);
            laserPositions.push_back(interpolated);
            // cout << laserPositions.size() << endl;
        }
    }
}

Vector2 LaserInterpolate(vector<Vector2> positions, vector<Vector2> derivatives, int segIndex, float progress){

    Vector2 startPoint = positions[segIndex];
    Vector2 endPoint = positions[segIndex + 1];

    Vector2 startDerivative = derivatives[segIndex];
    Vector2 endDerivative = derivatives[segIndex + 1];

    Vector2 constCoefficient = startPoint;

    Vector2 linearCoefficient = endPoint - startPoint- (startDerivative * 2 + endDerivative) / 6.0;

    Vector2 quadraticCoefficient = startDerivative / 2.0;

    Vector2 cubicCoefficient = (endDerivative - startDerivative) / 6.0;

    Vector2 answer = constCoefficient + linearCoefficient * progress + quadraticCoefficient * square(progress) + cubicCoefficient * pow(progress, 3);

    cout << answer.x << ", " << answer.y << endl;

    return(constCoefficient + linearCoefficient * progress + quadraticCoefficient * square(progress) + cubicCoefficient * pow(progress, 3));
}

vector<Vector2> CalcSecDerivs(vector<Vector2> positions){

    // translated from pseudocode but made very visually appealing I got to say

    vector<float> upperCoefficients;
    vector<Vector2> modResults;
    vector<Vector2> secDerivs;

    for(size_t i = 0; i < positions.size(); i++){
        upperCoefficients.push_back(0);
        modResults.push_back(Vector2(0, 0)); 
        secDerivs.push_back(Vector2(0, 0));
    }

    for(size_t i = 1; i < positions.size()-2; i++){

        Vector2 coordDiff = (positions[i + 1]- positions[i] * 2 + positions[i - 1]) * 6;
        float denominator = 4 - upperCoefficients[i - 1];

        upperCoefficients[i] = 1.0 / denominator;

        modResults[i] = (coordDiff - modResults[i - 1]) / denominator;
    }

    for(size_t i = positions.size() -2; i >= 1; i--){
        secDerivs[i] = modResults[i] - secDerivs[i + 1] * upperCoefficients[i];
    }

    return secDerivs;
}

bool ButtonVisibility(UIElement element, MenuState menuState){
    bool answer = false;

    visit([&](auto& ui) {
        if (ui.group == ButtonGroup::StartPage) {
            if(menuState == MenuState::StartMenu){
                answer = true;
                return;
            }
            else{
                answer = false;
                return;
            }
        }
        if(ui.group == ButtonGroup::MainEditing){
            if(menuState == MenuState::Editing){
                answer = true;
                return;
            }
            else {
                answer = false;
                return;
            }
        }
        else{
            answer = true;
            return;
        }
    }, element);
    return answer;
}