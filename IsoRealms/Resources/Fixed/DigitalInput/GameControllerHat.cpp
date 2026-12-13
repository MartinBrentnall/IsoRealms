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
#include "GameControllerHat.h"

#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Input/DigitalControl.h"
#include "IsoRealms/Application.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/Project/Project.h"
#include "IsoRealms/Resources/Client/DigitalInput.h"
#include "IsoRealms/Project/Registry/TreeItemInfo.h"
#include "IsoRealms/Utils.h"

namespace IsoRealms {
  GameControllerHat::GameControllerHat(IComponentData& owner) :
          cHatHandler(owner.getProject().getApplication().getHatHandler()),
          cDirection(HatHandler::Direction::HAT_RIGHT) {
  }

  std::unique_ptr<DigitalInput> GameControllerHat::createDigitalInput(DigitalControl& control, const std::string& direction) {
    std::unique_ptr<DigitalInput> mInput = std::make_unique<DigitalInput>(control.getComponentData());
    JSONDocument mDocument;
    JSONObject mConfiguration = mDocument.addObject("mapping");
    mConfiguration.addString("key", "GameControllerHat");
    mConfiguration.addString("direction", direction);
    control.getComponentData().getProject().getApplication().applyTreeSelectorProperties(control.getComponentData(), *mInput, mConfiguration);
    return mInput;
  }

  bool GameControllerHat::matches(const sf::Event& event) const {
    if (event.type == sf::Event::JoystickMoved) {
      if (event.joystickMove.axis == sf::Joystick::Axis::PovX) {
        switch (cDirection) {
          case HatHandler::Direction::HAT_LEFT:  return cHatHandler.leftPressed()  || cHatHandler.leftReleased();
          case HatHandler::Direction::HAT_RIGHT: return cHatHandler.rightPressed() || cHatHandler.rightReleased();
          default: break;
        }
      } else if (event.joystickMove.axis == sf::Joystick::Axis::PovY) {
        switch (cDirection) {
          case HatHandler::Direction::HAT_UP:   return cHatHandler.upPressed()   || cHatHandler.upReleased();
          case HatHandler::Direction::HAT_DOWN: return cHatHandler.downPressed() || cHatHandler.downReleased();
          default: break;
        }
      }
    }
    return false;
  }

  bool GameControllerHat::getState(const sf::Event& event) const {
    switch (cDirection) {
      case HatHandler::Direction::HAT_LEFT:      return cHatHandler.leftPressed();
      case HatHandler::Direction::HAT_UP:        return cHatHandler.upPressed();
      case HatHandler::Direction::HAT_RIGHT:     return cHatHandler.rightPressed();
      case HatHandler::Direction::HAT_DOWN:      return cHatHandler.downPressed();
      case HatHandler::Direction::HAT_LEFTUP:    return cHatHandler.leftPressed()  && cHatHandler.upPressed();
      case HatHandler::Direction::HAT_LEFTDOWN:  return cHatHandler.leftPressed()  && cHatHandler.downPressed();
      case HatHandler::Direction::HAT_RIGHTUP:   return cHatHandler.rightPressed() && cHatHandler.upPressed();
      case HatHandler::Direction::HAT_RIGHTDOWN: return cHatHandler.rightPressed() && cHatHandler.downPressed();
      case HatHandler::Direction::HAT_CENTERED:  return true;
    }
    return false;
  }

  std::string GameControllerHat::getShortName() const {
    return getName(cDirection);
  }

  std::string GameControllerHat::getLongName() const {
    return "Direction " + getName(cDirection);
  }

  // TODO: Support localized names.
  std::string GameControllerHat::getLocalizedName() const {
    return getName(cDirection);
  }

  HatHandler::Direction GameControllerHat::getDirection(const std::string& name) {
    std::map<std::string, HatHandler::Direction>::const_iterator i = cDirectionsByName.find(name);
    if (i == cDirectionsByName.end()) {
      throw ArgumentException("ERROR: HatMapping::getDirection: Direction of name \"" + name + "\" not known.");
    }
    return i->second;
  }

  std::string GameControllerHat::getName(const HatHandler::Direction value) {
    for (std::map<std::string, HatHandler::Direction>::const_iterator i = cDirectionsByName.begin(); i != cDirectionsByName.end(); i++) {
      if (i->second == value) {
        return i->first;
      }
    }
    throw ArgumentException("ERROR: HatMapping::getName: Specified direction value is not known.");
  }

  void GameControllerHat::defineResource(IComponentDefiner& definer) {
    definer.propertyOptional("direction", cDirectionChooser, "", []() {
      return true;
    }, [this](const std::string& direction) {
      cDirection = getDirection(direction);
      notifyConfigurationChanged();
    }, [this]() {
      return getLocalizedName();
    });
  }

  // TODO: Support localized names.
  void GameControllerHat::DirectionChooser::forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    for (std::map<std::string, HatHandler::Direction>::const_iterator i = cDirectionsByName.begin(); i != cDirectionsByName.end(); i++) {
      getTreeItemInfoFunction(TreeItemInfo{i->first, i->first});
    }
  }

  std::string GameControllerHat::getResourceModuleName() const {
    return "";
  }

  std::string GameControllerHat::getResourceTypeName() const {
    return "GameControllerHat";
  }
}
