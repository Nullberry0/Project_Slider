#include <SDL3/SDL.h> // Imports the library that is used to draw everything
#include <SDL3/SDL_main.h> // For flexibilty on startup
#include <iostream> // Printing
#include <fstream> // Reading files
#include <nlohmann/json.hpp> // Run json files
#include <array> // For arrays
#include <SDL3_ttf/SDL_ttf.h> // Text render engine
#include <cmath> // For absolute value
#include <random> // I mean I think even I can understand what this one does; it is used for screenshake
#include <stdexcept> // For different error messages like out of range

#include "Types.h"
#include "Editor.h" // The editor header file
#include "UI.h"
#include "Menu.h"
#include "Renderer.h"
#include "SlideAnimations.h"

using std::cout;
using std::cerr;
using std::string;
using std::endl;
using std::ifstream;
using std::array;
using std::vector;
using std::sin;
using std::cos;
using std::variant;
using std::unordered_map;
using std::visit;
using std::holds_alternative;
using std::is_same_v;
using std::decay_t;

using json = nlohmann::json;

// FUNCTION PROTOTYPES
//      Otherwise the functions are not declared yet, and yes this can also be fixed by placing the functions in front

bool StartSDL();
bool StartSDLTTF();
bool InitializeRoot(SDL_Window*& root, Size2D& windowSize);
bool InitializeRenderer(SDL_Renderer*& renderer, SDL_Window* window);
void InitializeUIButtons(vector<UIElement> &UIElements);
void InitializeSlideshow(vector<Slide> &slideshow, json jsonFile, int pageCount);


void UpdateRenderVars(RenderVars &renderVars, const Vector2 editingViewportOffset, const MenuState menuState, Vector2 &additionalViewportOffset, float editingViewportSizeModificationPx ,SDL_Window* root);

Size2D GetCanvasSize(const json memoryJson);



    // FILE DECLARATION

    string openFile = "Slideshow1.slider";
    
    ifstream file(openFile);
    json memoryJson = json::parse(file);


    // VARIABLE DECLARATION

    Size2D windowSize{1280, 720}; 

    Size2D canvasSize = GetCanvasSize(memoryJson);

    float canvasScaleFactor = Min(windowSize.width / canvasSize.width, windowSize.height / canvasSize.height);
  
    Size2D viewportSize{static_cast<int>(canvasSize.width * canvasScaleFactor), static_cast<int>(canvasSize.height * canvasScaleFactor)};

    Vector2 appliedViewportOffset{0, 0}; // in px

    RenderVars renderVars{
        windowSize,
        canvasSize,
        viewportSize,
        appliedViewportOffset,
        canvasScaleFactor
    };

    unordered_map<string, unordered_map<int, TTF_Font*>> fonts; // font are cashed so that you don't have to remake the font every time you want to use it. This is better for preformance
    unordered_map<string, SDL_Texture*> images; 

    vector<UIElement> UIElements; // the type is defined in UI.h
    vector<Slide> slideshow; // the type is defined in Types.h
    vector<Slide> slideshowCopy; // used when entering view mode so that animations don't interfere with underlying data

    float objAnimDelayTimer = -999;

    int pageIndex = 0;
    
    bool enableLaser = false;

    int lastPageIndex = pageIndex;

    vector<Vector2> mousePositions; // for the laser, points get deleted depending on length and deltatime of laser

    int latestObjAnimInQueue = 0;

    SDL_Texture* previousSlideFrame;

    vector<ShatterSquare> shatterSquares = {}; // defined in types.h

    MenuState menuState = MenuState::BootCredits;

    //        the applied offset is in the renderVars scruct

    const Vector2 editingViewportOffset{0, 100}; // in Pixels
    Vector2 additionalViewportOffset{0, 0}; // This is for screen shake effects, is in percentage for consistancy across window sizes
    float editingViewportSizeModificationPx = -200;

    ScreenShakeVars screenShakeVars;

    int pageCount = GetPageCount(memoryJson);

    vector<Vector2> laserPositions;

    float deltaTime = 0;

    Color currentBgColor{0, 0, 0, 255};
    Color targetBgColor{};
    float bgColorInterpolateSpeed; // This will be set to a different value pased on the transition parameters

    InputState editorInput{};


int main() // Runs once on startup
{
    float lastTime = SDL_GetTicks();

    // SDL STARTUP

    SDL_Window* root;
    SDL_Renderer* renderer;

    if( !StartSDL() ) return 1;
    if( !StartSDLTTF() ) return 1;
    
    if( !InitializeRoot(root, renderVars.windowSize) ) return 1;
    if( !InitializeRenderer(renderer, root) ) return 1;

    InitializeUIButtons(UIElements);
    InitializeSlideshow(slideshow, memoryJson, pageCount);

    // MAIN LOOP

    bool running = true;
    SDL_Event event;

    StartTransitions(slideshow, currentBgColor, targetBgColor, bgColorInterpolateSpeed, additionalViewportOffset, screenShakeVars, pageIndex, shatterSquares, renderVars); 

    while (running)
    {
        pageCount = slideshow.size();
        lastPageIndex = pageIndex;

        deltaTime = (SDL_GetTicks() - lastTime) / 1000.0f;
        lastTime = SDL_GetTicks();

        if(menuState != MenuState::Viewing){
            slideshowCopy = slideshow;
        }

        editorInput.leftMouse = MouseState::None;

        while (SDL_PollEvent(&event))
        {
            InputState newInput = RecordEditorInput(event);

            if (newInput.leftMouse == MouseState::Pressed || newInput.leftMouse == MouseState::Released) {
                editorInput.leftMouse = newInput.leftMouse;
            }

            editorInput.mousePos = newInput.mousePos;

            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {

                if(event.key.key == SDLK_RIGHT){
                    pageIndex++;
                    latestObjAnimInQueue = 0;
                    Clamp(pageIndex, 0, pageCount -1);
                }
                if(event.key.key == SDLK_LEFT){
                    pageIndex--;
                    latestObjAnimInQueue = 0;
                    Clamp(pageIndex, 0, pageCount -1);
                }
                if(event.key.key == SDLK_L){
                    enableLaser = !enableLaser;
                }
                if(event.key.key == SDLK_ESCAPE){
                    if(menuState == MenuState::Viewing || menuState == MenuState::Editing){
                        if(menuState == MenuState::Viewing) slideshow = slideshowCopy;
                        menuState = menuState == MenuState::Editing ? MenuState::Viewing : MenuState::Editing;
                    }
                    else if(menuState == MenuState::StartMenu){
                        menuState = MenuState::Editing; // TEMPORARY
                    }
                }
            }
        }

        if (editorInput.leftMouse == MouseState::None) {
            Uint32 buttons = SDL_GetMouseState(nullptr, nullptr);
            if (buttons & SDL_BUTTON_LMASK) {  // If the left mouse button isnt masked out, it is being held
                editorInput.leftMouse = MouseState::Holding;
            }
        }

        if(menuState == MenuState::Viewing && enableLaser) UpdateLaser(editorInput.mousePos, mousePositions, laserPositions); 
            if(menuState == MenuState::Editing) mousePositions = {};

        if(bgColorInterpolateSpeed > -0.5f){ // the interpolate speed is -1 when target == current
            int sameColorsCounter = 0;
            for(int i = 0; i < 3; i++){ // Cycle through the R G and B values of current color
                currentBgColor[i] += (bgColorInterpolateSpeed/100) * (targetBgColor[i] - currentBgColor[i]);
                if(abs(currentBgColor[i] - targetBgColor[i]) < 1){
                    currentBgColor[i] = targetBgColor[i];
                    sameColorsCounter++;
                }
            }
            if(sameColorsCounter == 3){
                bgColorInterpolateSpeed = -1;   
                currentBgColor = targetBgColor;    
            } 
        }

        UpdateScreenShake(deltaTime, screenShakeVars, additionalViewportOffset);
        
        UpdateRenderVars(renderVars, editingViewportOffset, menuState, additionalViewportOffset,editingViewportSizeModificationPx, root);

        if(menuState == MenuState::Editing) UpdateEditor(slideshow, pageIndex, editorInput, renderVars, fonts);


        if(lastPageIndex != pageIndex){
            SDL_DestroyTexture(previousSlideFrame);
            SDL_Surface* surface = SDL_RenderReadPixels(renderer, nullptr);
            previousSlideFrame = surface ? SDL_CreateTextureFromSurface(renderer, surface) : nullptr;
            SDL_DestroySurface(surface);
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        ButtonModifiableValues vars{
            menuState,
            slideshow,
            pageIndex
        };

        HandleUIElements(renderVars, UIElements, editorInput, vars);

        if(menuState == MenuState::Viewing) HandleObjectAnimations(editorInput, slideshow, pageIndex, latestObjAnimInQueue, objAnimDelayTimer, deltaTime); 

        if(menuState == MenuState::Viewing || menuState == MenuState::Editing) RenderViewRect(renderer, renderVars, currentBgColor);

        if(menuState == MenuState::Editing) RenderOutline(renderer, pageIndex, slideshow, renderVars);

        if(menuState == MenuState::Viewing || menuState == MenuState::Editing) RenderFile(slideshow, pageIndex, renderer, renderVars, fonts, images);

        if(lastPageIndex != pageIndex){
            StartTransitions(slideshow, currentBgColor, targetBgColor, bgColorInterpolateSpeed, additionalViewportOffset, screenShakeVars, pageIndex, shatterSquares, renderVars); 
            objAnimDelayTimer = -999;
        } 

        if(shatterSquares.size() != 0) {
            UpdateShatterSquares(shatterSquares, deltaTime, renderVars);
            RenderShatterSquares(previousSlideFrame, shatterSquares, renderer, renderVars);
        }
        HandleMenu(renderer, renderVars, menuState, images, SDL_GetTicks());
        if(enableLaser) RenderLaser(renderer, laserPositions, renderVars);
        RenderUIButtons(renderer, renderVars, UIElements, fonts);

        SDL_RenderPresent(renderer);

        SDL_Delay(16);
    }

    for (auto& [fontSrc, sizes] : fonts) {
        for (auto& [fontSize, font] : sizes) {
            TTF_CloseFont(font);
        }
    }
    for (auto& [imageSrc, image]: images) {
        SDL_DestroyTexture(image);
    }

    fonts.clear();
    images.clear();

    SDL_DestroyWindow(root);
    TTF_Quit();
    SDL_Quit();

    return 0;
}



void UpdateRenderVars(RenderVars &renderVars, const Vector2 editingViewportOffset, const MenuState menuState, Vector2 &additionalViewportOffset, float editingViewportSizeModificationPx ,SDL_Window* root){

    SDL_GetWindowSize(root, &renderVars.windowSize.width, &renderVars.windowSize.height);
    
    renderVars.canvasScaleFactor = Min(static_cast<float>(renderVars.windowSize.width) / renderVars.canvasSize.width, static_cast<float>(renderVars.windowSize.height) / renderVars.canvasSize.height);

    if(menuState == MenuState::Editing){
        renderVars.canvasScaleFactor = Min((renderVars.windowSize.width + editingViewportSizeModificationPx) / renderVars.canvasSize.width, (renderVars.windowSize.height + editingViewportSizeModificationPx) / renderVars.canvasSize.height);

        renderVars.appliedViewportOffset = editingViewportOffset; 
    }
    else{
        renderVars.appliedViewportOffset = {0, 0};
    }

    renderVars.viewportSize = renderVars.canvasSize * renderVars.canvasScaleFactor;

    renderVars.appliedViewportOffset += (additionalViewportOffset * renderVars.windowSize); // because additional is in percentage
}

bool StartSDL(){

    if (!SDL_Init(SDL_INIT_VIDEO)) // Video is responsible for all the rendering
    {
        cerr << "SDL is having a bad day!" << SDL_GetError() << endl; 
        return false;
    }
    else return true;

}

bool StartSDLTTF(){

    if (!TTF_Init()) {
        cerr << "The text engine lost his words!" << SDL_GetError() << endl; 
        return false;
    }
    else return true;

}

bool InitializeRenderer(SDL_Renderer*& renderer, SDL_Window* window){

    renderer = SDL_CreateRenderer(window, nullptr);

    if(!renderer)
    {
        cerr << "The renderer lost its colors and can't be started!" << SDL_GetError() << endl;
        SDL_Quit(); // Call This because SDL is already innitialized
        return false;
    }
    else return true;
}

bool InitializeRoot(SDL_Window*& root, Size2D& windowSize){ // The *& by sdl window is because the * means a pointer and & means I want to edit the original i think

    root = SDL_CreateWindow(
        "SlideshowMaker",
        windowSize.width,
        windowSize.height,
        SDL_WINDOW_RESIZABLE
    );

    if (!root)
    {
        cerr << "The window refuses to be created!" << SDL_GetError() << endl;
        SDL_Quit(); // Call This because SDL is already innitialized
        return false;
    }
    else return true;

}

Size2D GetCanvasSize(const json memoryJson){

    auto canvas = memoryJson["canvas"];

    return Size2D{canvas["width"], canvas["height"]};
}

void InitializeSlideshow(vector<Slide> &slideshow, json jsonFile, int pageCount){
    slideshow = {};

    for(int i = 0; i < pageCount ; i++){
        Slide currentSlide;
        currentSlide.bgColor = Color{
            jsonFile["pages"][i]["bgColor"][0].get<uint8_t>(), 
            jsonFile["pages"][i]["bgColor"][1].get<uint8_t>(), 
            jsonFile["pages"][i]["bgColor"][2].get<uint8_t>(), 
            255
        };
        

        if( ! jsonFile["pages"][i].contains("slideTransitions")){
            currentSlide.slideTransitions = {};
        }
        else{
            auto transitions = jsonFile["pages"][i]["slideTransitions"];
            for (const auto& transition : transitions){

                string transitionType = transition["type"].get<string>();

                if(transitionType == "InterpolateBgColor"){
                    currentSlide.slideTransitions.push_back({
                        SlideTransition_InterpolateBgColor{
                            transition["speed"].get<float>()
                        }
                    });
                }
                if(transitionType == "ScreenShake"){
                    currentSlide.slideTransitions.push_back({
                        SlideTransition_ScreenShake{
                            transition["intensity"].get<float>(),
                            transition["duration"].get<float>(),
                            transition["frequency"].get<int>()
                        }
                    });
                }
                if(transitionType == "Shatter"){
                    currentSlide.slideTransitions.push_back({
                        SlideTransition_Shatter{
                            .squareSize = 100
                        }
                    });
                }

            }
        }
        if( ! jsonFile["pages"][i].contains("objectAnimations")){
            currentSlide.objectAnimations = {};
        }
        else{
            auto animations = jsonFile["pages"][i]["objectAnimations"];
            for( auto& animation : animations){
                string type = animation["type"].get<string>();

                AnimationBasics basics{
                    .target = animation["target"].get<int>(),
                    .needsPress = animation["needsPress"].get<bool>(),
                    .delayms = animation["delayms"].get<int>()
                };

                if(type == "ColorChange"){
                    currentSlide.objectAnimations.push_back({
                        ColorChange{
                            .basics = basics,
                            .newColor = Color{
                                .r = animation["newColor"][0].get<uint8_t>(),
                                .g = animation["newColor"][1].get<uint8_t>(),
                                .b = animation["newColor"][2].get<uint8_t>(),
                                .a = animation["newColor"][3].get<uint8_t>()
                            }
                        }
                    });
                }
            }
        }

        auto elements = jsonFile["pages"][i]["elements"];
        for (const auto& element : elements)
        {
            string elementType = element["type"].get<string>();

            ElementBasics basics{
                .id = element["id"].get<int>(),
                .pos = Vector2{element["x"].get<float>(), element["y"].get<float>()},
                .size = Size2D{element["width"].get<int>(), element["height"].get<int>()},
                .color = Color{
                    .r = element["color"][0].get<uint8_t>(), 
                    .g = element["color"][1].get<uint8_t>(), 
                    .b = element["color"][2].get<uint8_t>(), 
                    .a = element["color"][3].get<uint8_t>()
                }
            };
            ElementEditorState editorState{
                false,
                Vector2{0, 0}
            };

            if(elementType == "rect"){
                currentSlide.fileElements.push_back({
                    RectElement{
                        basics,
                        editorState,
                        0// this will eventually be the roundess of the corners
                    }
                });
            }

            if(elementType == "text"){
                currentSlide.fileElements.push_back({
                    TextElement{
                        basics,
                        editorState,
                        element["content"].get<string>(),
                        element["fontSrc"].get<string>(),
                        element["fontSize"].get<int>()
                    }
                });
            }
            if(elementType == "image"){
                currentSlide.fileElements.push_back({
                    ImageElement{
                        basics,
                        editorState,
                        element["imageSrc"].get<string>()
                    }
                });
            }

        }

        slideshow.push_back(currentSlide);

    }
}

void InitializeUIButtons(vector<UIElement> &UIElements){
    UIElements.push_back({ // START BUTTON
        Button{
            .func = ButtonFunc::StartEditing,
            .group = ButtonGroup::StartPage,
            .properties = UIProperties{
                .anchor = UIAnchor::Center,
                .pixelOffset = Vector2{0, 0}, 
                .pixelSize = Size2D{-1, -1}, 
                .relativeSize = Vector2{0.3, 0.3}, 
                .color = Color{70, 130, 220, 255}
            },
            .text = "Start",
            .fontSize = 48,
        }
    });
    UIElements.push_back({ // MAIN INSERT SHAPE DROPDOWN
        Dropdown{
            .options = {
                DropdownOption{
                    .func = ButtonFunc::InsertRect,
                    .text = "Rectangle",
                    .textColor = Color{
                        0, 200, 80, 255
                    },
                    .size = Size2D{
                        170, 50
                    },
                    .fontSize = 24,
                    .color = Color{
                        150, 200, 50, 255
                    },
                },
                DropdownOption{
                    .func = ButtonFunc::InsertHelloWorldText,
                    .text = "'Hello World'",
                    .textColor = Color{
                        0, 200, 80, 255 
                    },
                    .size = Size2D{
                        200, 50
                    },
                    .fontSize = 24,
                    .color = Color{
                        250, 50, 25, 255
                    },
                }
            },
            .group = ButtonGroup::MainEditing,
            .properties = UIProperties{
                .anchor = UIAnchor::TopLeft,
                .pixelOffset = Vector2{300, 50}, 
                .pixelSize = Size2D{100, 50},  
                .color = Color{255, 255, 255, 255}
            },
            .distBetweenOptions = 20, 
            .text = "Insert",
            .fontSize = 24, 
        }
    });
    UIElements.push_back({
        Button{
            .func = ButtonFunc::NewSlide,
            .group = ButtonGroup::MainEditing,
            .properties = UIProperties{
                .anchor = UIAnchor::TopRight,
                .pixelOffset = Vector2{-50, 50}, 
                .pixelSize = Size2D{50, 50},  
                .color = Color{70, 130, 220, 255}
            },
            .text = "+",
            .fontSize = 48,
        }
    });
}