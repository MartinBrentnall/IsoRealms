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
#pragma once

#include <map>
#include <memory>

#include <SFML/Window/Keyboard.hpp>

#include "IsoRealms/Resources/Type/IDigitalInput.h"
#include "IsoRealms/Editing/Property/IOptionalObject.h"

namespace IsoRealms {
  class DigitalControl;
  class DigitalInput;
  class IComponentData;

  /**
   * A digital input mapping to a key on a keyboard.
   */
  class KeyboardKey : public IDigitalInput {
    public:
    KeyboardKey(IComponentData& owner);

    /****************************\
     * Implements IDigitalInput *
    \****************************/
    void defineResource(IComponentDefiner& definer) override;
    bool matches(const sf::Event& event) const override;
    bool getState(const sf::Event& event) const override;
    std::string getShortName() const override;
    std::string getLongName() const override;
    std::string getLocalizedName() const override;

    /**
     * Retrieve the key of the specified name.  The key is always such that it
     * may be passed into to the getName() function in order to retrieve the
     * same name as was passed into this function.
     * 
     * @param name Name of the key to retrieve.
     * @return The key of the specified name.
     * @throws ArgumentException If the specified key name is not known.
     */
    static sf::Keyboard::Key getKey(const std::string& name);

    static std::unique_ptr<DigitalInput> createDigitalInput(DigitalControl& control, const std::string& which);
    
     /**
      * Retrieve the name of the specified key.  The name is always such that it
      * may be passed into to the getKey() function in order to retrieve the
      * same key as was passed into this function.
      * 
      * @param key The key to retrieve the name of.
      * @return Name of the specified key.
      */
    static std::string getName(const sf::Keyboard::Key& key);
    std::string getResourceModuleName() const override;
    std::string getResourceTypeName() const override;
    
    private:
    class KeyChooser : public IOptionalObject {
      public:
      void forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const override;
    };

    inline static const std::string UNMAPPED_KEY_PREFIX = "Code ";

    inline static const std::map<std::string, sf::Keyboard::Key> cKeysByName = {
      
      // Function key row.
      {"Escape",       sf::Keyboard::Key::Escape},
      {"F1",           sf::Keyboard::Key::F1},
      {"F2",           sf::Keyboard::Key::F2},
      {"F3",           sf::Keyboard::Key::F3},
      {"F4",           sf::Keyboard::Key::F4},
      {"F5",           sf::Keyboard::Key::F5},
      {"F6",           sf::Keyboard::Key::F6},
      {"F7",           sf::Keyboard::Key::F7},
      {"F8",           sf::Keyboard::Key::F8},
      {"F9",           sf::Keyboard::Key::F9},
      {"F10",          sf::Keyboard::Key::F10},
      {"F11",          sf::Keyboard::Key::F11},
      {"F12",          sf::Keyboard::Key::F12},
      {"F13",          sf::Keyboard::Key::F13},
      {"F14",          sf::Keyboard::Key::F14},
      {"F15",          sf::Keyboard::Key::F15},

      // Number row.
      {"`",            sf::Keyboard::Key::Grave},
      {"1",            sf::Keyboard::Key::Num1},
      {"2",            sf::Keyboard::Key::Num2},
      {"3",            sf::Keyboard::Key::Num3},
      {"4",            sf::Keyboard::Key::Num4},
      {"5",            sf::Keyboard::Key::Num5},
      {"6",            sf::Keyboard::Key::Num6},
      {"7",            sf::Keyboard::Key::Num7},
      {"8",            sf::Keyboard::Key::Num8},
      {"9",            sf::Keyboard::Key::Num9},
      {"0",            sf::Keyboard::Key::Num0},
      {"[",            sf::Keyboard::Key::LBracket},
      {"]",            sf::Keyboard::Key::RBracket},
      {"Backspace",    sf::Keyboard::Key::Backspace},

      // Upper letter row.
      {"Tab",          sf::Keyboard::Key::Tab},
      {"'",            sf::Keyboard::Key::Apostrophe},
      {",",            sf::Keyboard::Key::Comma},
      {".",            sf::Keyboard::Key::Period},
      {"P",            sf::Keyboard::Key::P},
      {"Y",            sf::Keyboard::Key::Y},
      {"F",            sf::Keyboard::Key::F},
      {"G",            sf::Keyboard::Key::G},
      {"C",            sf::Keyboard::Key::C},
      {"R",            sf::Keyboard::Key::R},
      {"L",            sf::Keyboard::Key::L},
      {"Slash",        sf::Keyboard::Key::Slash},
      {"=",            sf::Keyboard::Key::Equal},
      {"\\",           sf::Keyboard::Key::Backslash},

      // Home letter row.
      {"A",            sf::Keyboard::Key::A},
      {"O",            sf::Keyboard::Key::O},
      {"E",            sf::Keyboard::Key::E},
      {"U",            sf::Keyboard::Key::U},
      {"I",            sf::Keyboard::Key::I},
      {"D",            sf::Keyboard::Key::D},
      {"H",            sf::Keyboard::Key::H},
      {"T",            sf::Keyboard::Key::T},
      {"N",            sf::Keyboard::Key::N},
      {"S",            sf::Keyboard::Key::S},
      {"-",            sf::Keyboard::Key::Hyphen},
      {"Enter",        sf::Keyboard::Key::Enter},

      // Lower letter row.
      {"LeftShift",    sf::Keyboard::Key::LShift},
      {";",            sf::Keyboard::Key::Semicolon},
      {"Q",            sf::Keyboard::Key::Q},
      {"J",            sf::Keyboard::Key::J},
      {"K",            sf::Keyboard::Key::K},
      {"X",            sf::Keyboard::Key::X},
      {"B",            sf::Keyboard::Key::B},
      {"M",            sf::Keyboard::Key::M},
      {"W",            sf::Keyboard::Key::W},
      {"V",            sf::Keyboard::Key::V},
      {"Z",            sf::Keyboard::Key::Z},
      {"RightShift",   sf::Keyboard::Key::RShift},

      // Space bar row.
      {"LeftControl",  sf::Keyboard::Key::LControl},
      {"LeftSuper",    sf::Keyboard::Key::LSystem},
      {"LeftAlt",      sf::Keyboard::Key::LAlt},
      {"Space",        sf::Keyboard::Key::Space},
      {"RightAlt",     sf::Keyboard::Key::RAlt},
      {"Menu",         sf::Keyboard::Key::Menu},
      {"RightSuper",   sf::Keyboard::Key::RSystem},
      {"RightControl", sf::Keyboard::Key::RControl},

      // Misc.
      {"Pause",        sf::Keyboard::Key::Pause},
    
      // Navigation.
      {"Insert",       sf::Keyboard::Key::Insert},
      {"Delete",       sf::Keyboard::Key::Delete},
      {"Home",         sf::Keyboard::Key::Home},
      {"End",          sf::Keyboard::Key::End},
      {"PageUp",       sf::Keyboard::Key::PageUp},
      {"PageDown",     sf::Keyboard::Key::PageDown},
    
      // Arrows.  
      {"ArrowUp",      sf::Keyboard::Key::Up},
      {"ArrowLeft",    sf::Keyboard::Key::Left},
      {"ArrowRight",   sf::Keyboard::Key::Right},
      {"ArrowDown",    sf::Keyboard::Key::Down},
    
      // Keypad.
      {"KPDivide",     sf::Keyboard::Key::Divide},
      {"KPMultiply",   sf::Keyboard::Key::Multiply},
      {"KPMinus",      sf::Keyboard::Key::Subtract},
      {"KPPlus",       sf::Keyboard::Key::Add},
      {"KP0",          sf::Keyboard::Key::Numpad0},
      {"KP1",          sf::Keyboard::Key::Numpad1},
      {"KP2",          sf::Keyboard::Key::Numpad2},
      {"KP3",          sf::Keyboard::Key::Numpad3},
      {"KP4",          sf::Keyboard::Key::Numpad4},
      {"KP5",          sf::Keyboard::Key::Numpad5},
      {"KP6",          sf::Keyboard::Key::Numpad6},
      {"KP7",          sf::Keyboard::Key::Numpad7},
      {"KP8",          sf::Keyboard::Key::Numpad8},
      {"KP9",          sf::Keyboard::Key::Numpad9},
      {"KPEnter",      sf::Keyboard::Key::Enter},
      {"KPPeriod",     sf::Keyboard::Key::Period}
    };

    // External interfaces.
    KeyChooser cKeyChooser;

    sf::Keyboard::Key cKey; /// The key associated with this mapping.
    // TODO: Support inversion.
  };
}
