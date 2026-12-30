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

#include <SFML/Window/Event.hpp>

#include <optional>

namespace IsoRealms::Sfml {
  inline const sf::Event::KeyPressed* keyPressed(const sf::Event& event) {
    return event.getIf<sf::Event::KeyPressed>();
  }

  inline const sf::Event::KeyReleased* keyReleased(const sf::Event& event) {
    return event.getIf<sf::Event::KeyReleased>();
  }

  inline const sf::Event::TextEntered* textEntered(const sf::Event& event) {
    return event.getIf<sf::Event::TextEntered>();
  }

  inline const sf::Event::MouseButtonPressed* mousePressed(const sf::Event& event) {
    return event.getIf<sf::Event::MouseButtonPressed>();
  }

  inline const sf::Event::MouseButtonReleased* mouseReleased(const sf::Event& event) {
    return event.getIf<sf::Event::MouseButtonReleased>();
  }

  inline const sf::Event::MouseMoved* mouseMoved(const sf::Event& event) {
    return event.getIf<sf::Event::MouseMoved>();
  }

  inline const sf::Event::MouseWheelScrolled* mouseWheelScrolled(const sf::Event& event) {
    return event.getIf<sf::Event::MouseWheelScrolled>();
  }

  inline const sf::Event::JoystickMoved* joystickMoved(const sf::Event& event) {
    return event.getIf<sf::Event::JoystickMoved>();
  }

  inline const sf::Event::JoystickButtonPressed* joystickButtonPressed(const sf::Event& event) {
    return event.getIf<sf::Event::JoystickButtonPressed>();
  }

  inline const sf::Event::JoystickButtonReleased* joystickButtonReleased(const sf::Event& event) {
    return event.getIf<sf::Event::JoystickButtonReleased>();
  }

  inline std::optional<sf::Keyboard::Key> keyboardKey(const sf::Event& event) {
    if (const auto* pressed = keyPressed(event)) {
      return pressed->code;
    }
    if (const auto* released = keyReleased(event)) {
      return released->code;
    }
    return std::nullopt;
  }
}
