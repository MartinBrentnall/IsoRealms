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
#include "ZoneObjectTypeTraitCellLocation.h"

#include <cmath>

#include "Modules/Equilibria/Equilibria.h"
#include "Modules/Equilibria/World/Editor/WorldEditor.h"
#include "Modules/Equilibria/World/Object/ZoneObject/Traits/CellLocation/CellLocation.h"
#include "Modules/Equilibria/ZoneObjectType/ZoneObjectType.h"

namespace IsoRealms::Equilibria {
  ZoneObjectTypeTraitCellLocation::ZoneObjectTypeTraitCellLocation(ZoneObjectType& type) :
            cDefType(type) {
    cDefType.registerEditor(this);
  }
  
  void ZoneObjectTypeTraitCellLocation::publish(EquilibriaResourceRegistry& registry, const std::string& parentID) {
    // Nothing to do.
  }

  std::unique_ptr<IZoneObjectTrait> ZoneObjectTypeTraitCellLocation::createTrait(ZoneObject& object) {
    return std::make_unique<CellLocation>(object, cEditingPinnedX, cEditingPinnedY, cEditingPinnedZ);
  }  

  IZoneObjectTraitEditor::InputEditResult ZoneObjectTypeTraitCellLocation::inputEdit(sf::Event& event, WorldEditor& editor) {
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
      switch (key->code) {
        case sf::Keyboard::Key::Space: {
          cEditingPinnedX = editor.getCursorCell().cDefX;
          cEditingPinnedY = editor.getCursorCell().cDefY;
          cEditingPinnedZ = editor.getCursorCell().cDefZ;
          return InputEditResult::COMPLETED;
        }

        case sf::Keyboard::Key::Escape: {
          return InputEditResult::CANCELLED;
        }

        default: {
          // Nothing to do.
          break;
        }
      }
    } else if (const auto* button = event.getIf<sf::Event::JoystickButtonPressed>()) {
      switch (button->button) {
        case 0: {
          cEditingPinnedX = editor.getCursorCell().cDefX;
          cEditingPinnedY = editor.getCursorCell().cDefY;
          cEditingPinnedZ = editor.getCursorCell().cDefZ;
          return InputEditResult::COMPLETED;
        }

        case 1: {
          return InputEditResult::CANCELLED;
        }

        default: {
          // Nothing to do.
          break;
        }
      }
    }
    return InputEditResult::NONE;
  }
  
  void ZoneObjectTypeTraitCellLocation::processCursorMovement(LiteralVertex& cursor) {
    // Nothing to do.
  }
  
  double ZoneObjectTypeTraitCellLocation::getSnapInterval() const {
    return 1.0;
  }

  std::string ZoneObjectTypeTraitCellLocation::getResourceModuleName() const {
    return "Equilibria";
  }

  std::string ZoneObjectTypeTraitCellLocation::getResourceTypeName() const {
    return "ZoneObjectTypeTraitCellLocation";
  }
}
