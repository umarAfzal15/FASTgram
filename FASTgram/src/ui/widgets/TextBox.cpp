#include "TextBox.h"
#include <string>
#include "../src/core/Theme.h"

TextBox::TextBox(Rectangle bounds, const std::string& placeholder, bool isPassword, int maxLength, int fontSize)
    : Widget(bounds) {
    this->text = "";
    this->placeholder = placeholder;
    this->focused = false;
    this->isPassword = isPassword;
    this->maxLength = maxLength;
    this->fontSize = fontSize;
}

void TextBox::update() {
    if (!visible || !enabled) {
        hovered = false;
        focused = false;
        return;
    }

    updateHover();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        focused = hovered;
    }

    if (focused) {
        bool ctrlHeld = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        if (!ctrlHeld) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32 && key <= 126) && (int)text.length() < maxLength) {
                    text += static_cast<char>(key);
                }
                key = GetCharPressed();
            }
        }

        if (ctrlHeld && IsKeyPressed(KEY_V)) {
            const char* clip = GetClipboardText();
            if (clip != nullptr) {
                for (int i = 0; clip[i] != '\0' && (int)text.length() < maxLength; i++) {
                    unsigned char c = static_cast<unsigned char>(clip[i]);
                    if (c >= 32 && c != 127) {
                        text += static_cast<char>(c);
                    }
                }
            }
        }

        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !text.empty()) {
            text.pop_back();
        }
    }
}

void TextBox::draw() const {
    if (!visible) return;

    // 1. Background and border colors
    Color bgColor = Theme::surface();
    Color borderColor = focused ? Theme::accent() : Theme::border();

    if (!enabled) {
        bgColor = Fade(bgColor, 0.5f);
        borderColor = Fade(borderColor, 0.5f);
    }

    DrawRectangleRounded(bounds, 0.2f, 8, bgColor);
    DrawRectangleRoundedLinesEx(bounds, 0.2f, 8, focused ? 2.0f : 1.5f, borderColor);

    // 2. Decide whether to show placeholder or typed/masked text
    int padding = 12;
    int textX = static_cast<int>(bounds.x) + padding;
    int textY = static_cast<int>(bounds.y + (bounds.height - fontSize) / 2);

    std::string displayStr;
    Color textColor;

    if (text.empty() && !focused) {
        displayStr = placeholder;
        textColor = Theme::secondaryText();
    }
    else {
        displayStr = isPassword ? std::string(text.length(), '*') : text;
        textColor = enabled ? Theme::primaryText() : Fade(Theme::primaryText(), 0.5f);
    }

    float spacing = 1.0f;
    DrawTextEx(Theme::appFont, displayStr.c_str(), { 
        static_cast<float>(textX), static_cast<float>(textY) 
        }, static_cast<float>(fontSize), spacing, textColor);

    // 3. Draw blinking cursor when focused
    if (focused && enabled) {
        int blink = static_cast<int>(GetTime() * 2.0) % 2;
        if (blink == 0) {
            Vector2 textSize = MeasureTextEx(Theme::appFont, displayStr.c_str(), static_cast<float>(fontSize), spacing);
            int cursorX = textX + static_cast<int>(textSize.x) + 2;
            int cursorTop = static_cast<int>(bounds.y) + 8;
            int cursorBottom = static_cast<int>(bounds.y + bounds.height) - 8;
            DrawLine(cursorX, cursorTop, cursorX, cursorBottom, Theme::primaryText());
        }
    }
}

// Text accessors
std::string TextBox::getText() const {
    return text;
}

void TextBox::setText(const std::string& text) {
    this->text = text.substr(0, maxLength);
}

void TextBox::clear() {
    text.clear();
}

// Focus & configuration
bool TextBox::isFocused() const {
    return focused;
}

void TextBox::setFocused(bool focused) {
    this->focused = focused;
}

void TextBox::setPlaceholder(const std::string& placeholder) {
    this->placeholder = placeholder;
}

void TextBox::setPasswordMode(bool isPassword) {
    this->isPassword = isPassword;
}