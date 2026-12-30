/*
 * Copyright 2025 Martin Brentnall
 *
 * This file is part of IsoRealms.
 *
 * IsoRealms is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * IsoRealms is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with IsoRealms.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "VirtualKeyboard.h"

namespace IsoRealms::UI {
  VirtualKeyboard::VirtualKeyboard(UI& ui, IComponentData& data) :
            cHatHandler(data.getProject().getApplication().getHatHandler()),
            cDefConfirmAction(data.getDummyActionContext()),
            cDefSelectionColour(data, 1.0f, 0.0f, 1.0f),
            cDefFont(data),
            cLuaBinding(data.getProject().getLuaState(), this) {
  }

  void VirtualKeyboard::define(IComponentDefiner& definer) {
    // Nothing to do.
  }

  void VirtualKeyboard::publish(ResourcePublisher& publisher) {
    publisher.publish<IInputHandler>(this, "", "Presentation");
    publisher.publish<IScreen>(this, "", "Presentation");
    publisher.publish<IString>(this, "", "Presentation");
    publisher.publish<IBinding>(&cLuaBinding, "", "Virtual Keyboards");
  }

  void VirtualKeyboard::updateRuntime(unsigned int milliseconds) {
    cRuntimeCaretBlinkDelay -= milliseconds;
    if (cRuntimeCaretBlinkDelay <= 0) {
      cRuntimeCaretBlinkDelay += CARET_BLINK_DELAY;
      cRuntimeCaretVisible = !cRuntimeCaretVisible;
    }
  }

  void VirtualKeyboard::reset() {
    cRuntimeSelected = 0;
    cRuntimeValue = "";
    cRuntimeCaretVisible = true;
    cRuntimeCaretBlinkDelay = CARET_BLINK_DELAY;
  }
  
  bool VirtualKeyboard::input(sf::Event& event) {
    if (event.is<sf::Event::JoystickMoved>()) {
      if (cHatHandler.leftPressed())  {left();}
      if (cHatHandler.rightPressed()) {right();}
      if (cHatHandler.upPressed())    {up();}
      if (cHatHandler.downPressed())  {down();}
      return true;
    }

    if (const auto* button = event.getIf<sf::Event::JoystickButtonPressed>()) {
      if      (button->button == GameControllerButton::CROSS) {confirm();                                        return true;}
      else if (button->button == GameControllerButton::L2)    {cRuntimeControllerCaps = !cRuntimeControllerCaps; return true;}
    }

    if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
      if ((text->unicode >= 'a' && text->unicode <= 'z') ||
          (text->unicode >= 'A' && text->unicode <= 'Z') ||
          (text->unicode == ' ')                         ||
          (text->unicode == '!')) {
        append(text->unicode);
      }
      return true;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
      switch (key->code) {
        case sf::Keyboard::Key::Left:     left();       return true;
        case sf::Keyboard::Key::Right:    right();      return true;
        case sf::Keyboard::Key::Up:       up();         return true;
        case sf::Keyboard::Key::Down:     down();       return true;
        case sf::Keyboard::Key::LControl: // Fall through.
        case sf::Keyboard::Key::RControl: confirm();    return true;

        // Keyboard only functions
        case sf::Keyboard::Key::Enter: {
          cDefConfirmAction.execute();
          return true;
        }

        case sf::Keyboard::Key::Backspace: {
          if (!cRuntimeValue.empty()) {cRuntimeValue = cRuntimeValue.substr(0, cRuntimeValue.length() - 1);}
          return true;
        }

        default: {
          return true;
        }
      }
    }
    return false;
  }

  void VirtualKeyboard::resetInput() {
    // Nothing to do.
  }

  void VirtualKeyboard::renderScreen(float scale, float aspectRatio) const {
    float mSpacingHorizontal = 0.15f;
    float mSpacingVertical   = 0.1f;
    float mFontSize          = 0.05f;

    glColor3f(0.0f, 0.0f, 0.0f);
    float mWidth = cDefFont->getWidth(mFontSize, cRuntimeValue) / 2.0f;
    cDefFont->print(-mWidth + 0.008f, -0.658f, mFontSize, IFont::Alignment::LEFT, cRuntimeValue + (cRuntimeCaretVisible ? "_" : ""));
    glColor3f(1.0f, 1.0f, 1.0f);
    cDefFont->print(-mWidth, -0.65f, mFontSize, IFont::Alignment::LEFT, cRuntimeValue + (cRuntimeCaretVisible ? "_" : ""));
    bool mCaps = cRuntimeControllerCaps;
    for (unsigned int i = 0; i < ROWS * COLUMNS; i++) {
      float mX =          (i % COLUMNS) * mSpacingHorizontal - ((COLUMNS - 1) * mSpacingHorizontal) / 2.0f;
      float mY = -0.4f - ((i / COLUMNS) * mSpacingVertical   - ((ROWS    - 1) * mSpacingVertical)   / 2.0f);
      std::string mLetter;
      switch (i) {
        case 26: mLetter = "_";                           break;
        case 27: mLetter = "!";                           break;
        case 28: mLetter = "RUB"; mY += mFontSize * 0.5f; break;
        case 29: mLetter = "END"; mY += mFontSize * 0.5f; break;
        default: mLetter = (mCaps ? 'A' : 'a') + i;       break;
      }
      glColor3f(0.0f, 0.0f, 0.0f);
      cDefFont->print(mX + 0.008f, mY - 0.008f, i == 29 || i == 28 ? mFontSize * 0.5f : mFontSize, IFont::Alignment::CENTER, mLetter.c_str());
      if (cRuntimeSelected == i) {
        cDefSelectionColour->set();
      } else {
        glColor3f(1.0f, 1.0f, 1.0f);
      }
      cDefFont->print(mX, mY, i == 29 || i == 28 ? mFontSize * 0.5f : mFontSize, IFont::Alignment::CENTER, mLetter.c_str());
    }
  }

  std::string VirtualKeyboard::getValue() const {
    return cRuntimeValue;
  }

  std::string VirtualKeyboard::getConversionPath() const {
    return "";
  }

  bool VirtualKeyboard::isConfigurable() const {
    return false;
  }

  void VirtualKeyboard::left() {
     if (cRuntimeSelected % COLUMNS != 0) {
       cRuntimeSelected--;
    }
  }

  void VirtualKeyboard::right() {
    if (cRuntimeSelected % COLUMNS != COLUMNS - 1) {
      cRuntimeSelected++;
    }
  }

  void VirtualKeyboard::up() {
    if (cRuntimeSelected >= COLUMNS) {
      cRuntimeSelected -= COLUMNS;
    }
  }

  void VirtualKeyboard::down() {
    if (cRuntimeSelected < COLUMNS * ROWS - COLUMNS) {
      cRuntimeSelected += COLUMNS;
    }
  }

  void VirtualKeyboard::confirm() {
    switch (cRuntimeSelected) {
      case 26: append(' ');                                                                                       break;
      case 27: append('!');                                                                                       break;
      case 28: if (!cRuntimeValue.empty()) {cRuntimeValue = cRuntimeValue.substr(0, cRuntimeValue.length() - 1);} break;
      case 29: cDefConfirmAction.execute();                                                                       break;
      default: append((cRuntimeControllerCaps ? 'A' : 'a') + cRuntimeSelected);                                   break;
    }
  }

  void VirtualKeyboard::append(char character) {
    if (cRuntimeValue.length() < 30) {
      cRuntimeValue += character;
    }
  }
}
