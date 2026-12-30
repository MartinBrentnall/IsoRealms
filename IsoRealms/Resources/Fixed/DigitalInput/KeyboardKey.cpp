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
#include "KeyboardKey.h"

#include <sstream>

#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Input/DigitalControl.h"
#include "IsoRealms/Application.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/Project/Project.h"
#include "IsoRealms/Project/Registry/TreeItemInfo.h"
#include "IsoRealms/Resources/Client/DigitalInput.h"
#include "IsoRealms/Utils.h"

namespace IsoRealms {
  KeyboardKey::KeyboardKey(IComponentData& owner) :
          cKey(sf::Keyboard::Key::Enter) {
  }

  std::unique_ptr<DigitalInput> KeyboardKey::createDigitalInput(DigitalControl& control, const std::string& which) {
    std::unique_ptr<DigitalInput> mInput = std::make_unique<DigitalInput>(control.getComponentData());
    JSONDocument mDocument;
    JSONObject mConfiguration = mDocument.addObject("mapping");
    mConfiguration.addString("key", "KeyboardKey");
    mConfiguration.addString("which", which);
    control.getComponentData().getProject().getApplication().applyTreeSelectorProperties(control.getComponentData(), *mInput, mConfiguration);
    return mInput;
  }

  bool KeyboardKey::matches(const sf::Event& event) const {
    if (const auto* pressed = event.getIf<sf::Event::KeyPressed>(); pressed && pressed->code == cKey) {
      return true;
    }
    if (const auto* released = event.getIf<sf::Event::KeyReleased>(); released && released->code == cKey) {
      return true;
    }
    return false;
  }

  bool KeyboardKey::getState(const sf::Event& event) const {
    return event.is<sf::Event::KeyPressed>();
  }

  std::string KeyboardKey::getShortName() const {
    return getName(cKey);
  }

  std::string KeyboardKey::getLongName() const {
    return getName(cKey) + " Key";
  }

  // TODO: Support localized names.
  std::string KeyboardKey::getLocalizedName() const {
    const std::string mName = getName(cKey);
    return cKeysByName.find(mName) != cKeysByName.end() ? mName : mName;
  }

  void KeyboardKey::defineResource(IComponentDefiner& definer) {
    definer.propertyOptional("which", cKeyChooser, "", []() {
      return true;
    }, [this](const std::string& key) {
      cKey = getKey(key);
      notifyConfigurationChanged();
    }, [this]() {
      return getLocalizedName();
    });
  }

  void KeyboardKey::KeyChooser::forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    for (std::map<std::string, sf::Keyboard::Key>::const_iterator i = cKeysByName.begin(); i != cKeysByName.end(); i++) {
      getTreeItemInfoFunction(TreeItemInfo{i->first, i->first});
    }
  }

  std::string KeyboardKey::getName(const sf::Keyboard::Key& key) {
    for (std::map<std::string, sf::Keyboard::Key>::const_iterator i = cKeysByName.begin(); i != cKeysByName.end(); i++) {
      if (i->second == key) {
        return i->first;
      }
    }

    // Handle keys that aren't in the name map.
    return UNMAPPED_KEY_PREFIX + Utils::toString(static_cast<int>(key));
  }

  sf::Keyboard::Key KeyboardKey::getKey(const std::string& name) {
    std::map<std::string, sf::Keyboard::Key>::const_iterator i = cKeysByName.find(name);
    if (i == cKeysByName.end()) {

      // Handle keys that aren't in the name map.
      if (name.compare(0, UNMAPPED_KEY_PREFIX.length(), UNMAPPED_KEY_PREFIX) == 0) {
        std::stringstream mStream(name);
        int mCode;
        mStream >> mCode;
        sf::Keyboard::Key mKeyCode = static_cast<sf::Keyboard::Key>(mCode);
        return mKeyCode;
      }
      throw ArgumentException("ERROR: KeyMapping::getKey: Key of name \"" + name + "\" not known.");
    }
    return i->second;
  }

  std::string KeyboardKey::getResourceModuleName() const {
    return "";
  }

  std::string KeyboardKey::getResourceTypeName() const {
    return "KeyboardKey";
  }
}
