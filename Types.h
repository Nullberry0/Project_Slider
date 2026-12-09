#pragma once

#include <array>
#include <stdexcept>
#include <utility>
#include <SDL3/SDL.h> 
#include <SDL3_ttf/SDL_ttf.h> // Text render engine
#include <SDL3_image/SDL_image.h>

using std::uint8_t;
using std::string;
using std::vector;
using std::variant;

struct Size2D; 

struct Vector2 {
    float x;
    float y;

    Vector2 operator*(float multiplier) const {
        return {x * multiplier, y * multiplier};
    }

    Vector2& operator+=(float value) {
        x += value;
        y += value;
        return *this;
    }

    Vector2& operator+=(const Vector2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    // overloads that need size2D the prototypes are here
    Vector2 operator/(const Size2D& other) const;
    Vector2 operator-(const Size2D& other) const;
    Vector2 operator*(const Size2D& other) const;
    Vector2 operator+(const Size2D& other) const;
    Vector2& operator-=(const Size2D& other);
    Vector2& operator=(const Size2D& other);

    Vector2 operator/(float divider) const {
        return {x / divider, y / divider};
    }

    Vector2 operator+(const Vector2& other) const {
        return {x + other.x, y + other.y};
    }
    Vector2& operator-=(const Vector2& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    Vector2 operator-(const Vector2& other) const {
        return {x - other.x, y - other.y};
    }
};


struct Size2D {
    int width;
    int height;

    Size2D operator*(float multiplier) const {
        return {
            static_cast<int>(width * multiplier),
            static_cast<int>(height * multiplier)
        };
    }

    Size2D operator*(const Size2D& other) const {
        return {
            width * other.width,
            height * other.height
        };
    }

    Vector2 operator*(const Vector2& other) const {
        return {
            width * other.x,
            height * other.y
        };
    }

    Size2D& operator*=(float multiplier) {
        width = static_cast<int>(width * multiplier);
        height = static_cast<int>(height * multiplier);
        return *this;
    }

    Size2D operator-(const Size2D& other) const {
        return {
            width - other.width,
            height - other.height
        };
    }

    Size2D operator/(int divider) const {
        return {
            width / divider,
            height / divider
        };
    }

    Size2D operator+(int adder) const {
        return {
            width + adder,
            height + adder
        };
    }

    Vector2 operator+(const Vector2& other) const {
        return {
            width + other.x,
            height + other.y
        };
    }

    Vector2 operator-(const Vector2& other) const {
        return {
            width - other.x,
            height - other.y
        };
    }
    Vector2 operator-(const float& other) const {
        return {
            width - other,
            height - other
        };
    }

    Vector2 operator/(const Size2D& other) const {
        return {
            static_cast<float>(width) / other.width,
            static_cast<float>(height) / other.height
        };
    }
    Vector2 operator/(const Vector2& other) const {
        return {
            width / other.x,
            height / other.y
        };
    }

    operator Vector2() const {
        return {static_cast<float>(width), static_cast<float>(height)};
    }

    Size2D& operator+=(int adder) {
        width += adder;
        height += adder;
        return *this;
    }


    Size2D& operator=(const Vector2& other) {
        width = static_cast<int>(other.x);
        height = static_cast<int>(other.y);
        return *this;
    }
    Size2D& operator-=(const Size2D& other) {
        width -= other.width;
        height -= other.height;
        return *this;
    }
    Size2D& operator-=(const float& other) {
        width -= other;
        height -= other;
        return *this;
    }
    Size2D& operator/=(const Size2D& other) {
        width /= other.width;
        height /= other.height;
        return *this;
    }
    bool operator==(const Size2D&) const = default;
};

inline Size2D operator-(int value, const Size2D& size) {
    return {value - size.width, value - size.height};
}


// Now Size2D is defined, so these operators can be implemented.

inline Vector2 Vector2::operator/(const Size2D& other) const {
    return {
        x / other.width,
        y / other.height
    };
}

inline Vector2 Vector2::operator-(const Size2D& other) const {
    return {
        x - other.width,
        y - other.height
    };
}

inline Vector2 Vector2::operator*(const Size2D& other) const {
    return {
        x * other.width,
        y * other.height
    };
}
inline Vector2 Vector2::operator+(const Size2D& other) const {
    return {
        x + other.width,
        y + other.height
    };
}

inline Vector2& Vector2::operator-=(const Size2D& other) {
    x -= other.width;
    y -= other.height;
    return *this;
}

inline Vector2& Vector2::operator=(const Size2D& other) {
    x = other.width;
    y = other.height;
    return *this;
}


struct Color {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 255;

    uint8_t& operator[](int index) {
        switch (index) {
            case 0: return r;
            case 1: return g;
            case 2: return b;
            case 3: return a;
            default: throw std::out_of_range("Invalid color index");
        }
    }
};

enum class Keystroke {
    Delete, 
    None
};

enum class MouseState {
    Pressed, 
    Released, 
    Holding,
    None
};

struct InputState {
    Vector2 mousePos{};
    MouseState leftMouse = MouseState::None;
    Keystroke keyStroke;
};

struct RenderVars
{
    Size2D windowSize{};
    Size2D canvasSize{};
    Size2D viewportSize{};
    Vector2 appliedViewportOffset{};
    float canvasScaleFactor;
};

struct ElementBasics{
    int id = -1; 
    Vector2 pos;
    Size2D size;
    Color color; // add rotation later
};

struct ElementEditorState{
    bool isSelected = false;
    Vector2 selectedOffset = {};
};

struct RectElement{
    ElementBasics basics;
    ElementEditorState editorState;
    float roundness;
};

struct TextElement{
    ElementBasics basics; // the width and height of text are stretching, so 1 1 is original 2 1 is horizontal stretch etc.
    ElementEditorState editorState;
    string content = "";
    string fontSrc = "";
    int fontSize = 10;
};

struct ImageElement{
    ElementBasics basics;
    ElementEditorState editorState;
    string imageSrc = "";
};

struct SlideTransition_InterpolateBgColor{
    float speed;
};

struct SlideTransition_ScreenShake{
    float intensity =5;
    float duration = 0.3f;
    int frequency = 80;
};
struct SlideTransition_Shatter{
    int squareSize = 100;
};

struct ShatterSquare{
    int size; // same for both axis
    int sizeDecreaseSpeed = 10;
    Vector2 pos;
    Vector2 vel;
    SDL_FRect crop;
};

struct AnimationBasics{
    int target = -1;
    bool needsPress = true;
    int delayms = 0;
};

struct ColorChange{
    AnimationBasics basics;
    Color newColor;
};

struct PositionChange{
    AnimationBasics basics;
    Vector2 newPos = {};
};

struct ScreenShakeVars{
    Vector2 originalIntensity{0, 0};

    float frequency = 0; // determines how many times the shake ossolates in a given period of time

    float timer = 0;
    float duration = 0;
};

using FileElement = variant<RectElement, ImageElement, TextElement>; 
using SlideTransition = variant<SlideTransition_InterpolateBgColor, SlideTransition_ScreenShake, SlideTransition_Shatter>;
using ObjectAnimation = variant<ColorChange, PositionChange>;

struct Slide{
    vector<FileElement> fileElements = {};
    vector<SlideTransition> slideTransitions = {};
    vector<ObjectAnimation> objectAnimations = {};
    Color bgColor;
};



