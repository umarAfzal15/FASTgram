#include "Toast.h"
#include "../src/core/Theme.h"

Toast::Toast()
    : Widget({ 0.0f, 0.0f, 0.0f, 0.0f }),
    message(""),
    type(ToastType::Info),
    duration(3.0f),
    timer(0.0f),
    visible(false)
{
}

void Toast::show(const std::string& msg, ToastType toastType, float seconds) {
    message = msg;
    type = toastType;
    duration = seconds;
    timer = 0.0f;
    visible = true;
}

void Toast::update() {
    if (!visible) return;

    timer += GetFrameTime();
    if (timer >= duration) {
        hide();
    }
}

bool Toast::isVisible() const {
    return visible;
}

void Toast::draw() const {
    if (!visible) return;

    float windowW = static_cast<float>(GetScreenWidth());
    float windowH = static_cast<float>(GetScreenHeight());
    float appWidth = (windowW < 480.0f) ? windowW : 480.0f;
    float appX = (windowW - appWidth) * 0.5f;

    float fontSize = 14.0f;
    float spacing = 1.0f;
    Vector2 textSize = MeasureTextEx(Theme::appFont, message.c_str(), fontSize, spacing);

    float paddingX = 18.0f;
    float paddingY = 10.0f;
    float maxBoxWidth = appWidth - 32.0f;

    float boxWidth = textSize.x + (paddingX * 2.0f);
    if (boxWidth > maxBoxWidth) {
        boxWidth = maxBoxWidth;
    }

    float boxHeight = textSize.y + (paddingY * 2.0f);
    float boxX = appX + (appWidth - boxWidth) * 0.5f;
    float boxY = windowH - boxHeight - 72.0f;

    Rectangle box = { boxX, boxY, boxWidth, boxHeight };

    Color bgColor = Theme::accent();
    if (type == ToastType::Success) {
        bgColor = Theme::success();
    }
    else if (type == ToastType::Error) {
        bgColor = Theme::danger();
    }

    Color textColor = Theme::isDark() ? Theme::background() : WHITE;

    DrawRectangleRounded(box, 0.3f, 8, bgColor);
    DrawRectangleRoundedLinesEx(box, 0.3f, 8, 1.5f, Theme::border());

    float textX = boxX + (boxWidth - textSize.x) * 0.5f;
    if (textX < boxX + 10.0f) {
        textX = boxX + 10.0f;
    }
    float textY = boxY + paddingY;

    DrawTextEx(Theme::appFont, message.c_str(), { textX, textY }, fontSize, spacing, textColor);
}

void Toast::hide() {
    visible = false;
    timer = 0.0f;
}