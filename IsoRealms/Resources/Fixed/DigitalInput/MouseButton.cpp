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
#include "MouseButton.h"

#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Input/DigitalControl.h"
#include "IsoRealms/Application.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/Project/Project.h"
#include "IsoRealms/Resources/Client/DigitalInput.h"
#include "IsoRealms/Project/Registry/TreeItemInfo.h"
#include "IsoRealms/Utils.h"

namespace IsoRealms {
  MouseButton::MouseButton(IComponentData& owner) :
          cButton(sf::Mouse::Button::Left) {
  }

  std::unique_ptr<DigitalInput> MouseButton::createDigitalInput(DigitalControl& control, const std::string& button) {

    // TODO: Don't expose JSONDocument and JSONObject here.
    std::unique_ptr<DigitalInput> mInput = std::make_unique<DigitalInput>(control.getComponentData());
    JSONDocument mDocument;
    JSONObject mConfiguration = mDocument.addObject("mapping");
    mConfiguration.addString("key", "MouseButton");
    mConfiguration.addString("button", button);
    control.getComponentData().getProject().getApplication().applyTreeSelectorProperties(control.getComponentData(), *mInput, mConfiguration);
    return mInput;
  }

  bool MouseButton::matches(const sf::Event& event) const {
    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>(); pressed && pressed->button == cButton) {
      return true;
    }
    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>(); released && released->button == cButton) {
      return true;
    }
    return false;
  }

  bool MouseButton::getState(const sf::Event& event) const {
    return event.is<sf::Event::MouseButtonPressed>();
  }

  std::string MouseButton::getShortName() const {
    return getName(cButton);
  }

  std::string MouseButton::getLongName() const {
    return getName(cButton) + " Mouse Button";
  }

  // TODO: Support localized names.
  std::string MouseButton::getLocalizedName() const {
    const std::string mName = getShortName();
    return cButtonsByName.find(mName) != cButtonsByName.end() ? mName : mName;
  }

  void MouseButton::defineResource(IComponentDefiner& definer) {
    definer.propertyOptional("button", cButtonChooser, "", []() {
      return true;
    }, [this](const std::string& button) {
      cButton = getButton(button);
      notifyConfigurationChanged();
    }, [this]() {
      return getLocalizedName();
    });
  }
  
  // TODO: Support localized names.
  void MouseButton::ButtonChooser::forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    for (std::map<std::string, sf::Mouse::Button>::const_iterator i = cButtonsByName.begin(); i != cButtonsByName.end(); i++) {
      getTreeItemInfoFunction(TreeItemInfo{i->first, i->first});
    }
  }

  sf::Mouse::Button MouseButton::getButton(const std::string& name) {
    std::map<std::string, sf::Mouse::Button>::const_iterator i = cButtonsByName.find(name);
    if (i == cButtonsByName.end()) {

      // Handle buttons that aren't in the name map.
      if (name.compare(0, UNMAPPED_BUTTON_PREFIX.length(), UNMAPPED_BUTTON_PREFIX) == 0) {
        std::stringstream mStream(name);
        int mCode;
        mStream >> mCode;
        sf::Mouse::Button mButtonCode = static_cast<sf::Mouse::Button>(mCode);
        return mButtonCode;
      }
      throw ArgumentException("ERROR: MouseButtonMapping::getButton: Button of name \"" + name + "\" not known.");
    }
    return i->second;
  }

  std::string MouseButton::getName(const sf::Mouse::Button button) {
    for (std::map<std::string, sf::Mouse::Button>::const_iterator i = cButtonsByName.begin(); i != cButtonsByName.end(); i++) {
      if (i->second == button) {
        return i->first;
      }
    }

    // Handle buttons that aren't in the name map.
    return UNMAPPED_BUTTON_PREFIX + Utils::toString(static_cast<unsigned int>(button));
  }

  std::string MouseButton::getResourceModuleName() const {
    return "";
  }

  std::string MouseButton::getResourceTypeName() const {
    return "MouseButton";
  }
}
