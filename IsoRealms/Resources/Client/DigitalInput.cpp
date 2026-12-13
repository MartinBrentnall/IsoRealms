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
#include "DigitalInput.h"

#include "IsoRealms/Project/Project.h"

namespace IsoRealms {
  DigitalInput::DigitalInput(IComponentData& owner, std::function<void()> mappingChangedListener) :
            Resource<DigitalInput, IDigitalInput, IComponentData>(owner, owner.getProject().getResource(this, "KeyboardKey", owner)),
            cMappingChangedListener(std::move(mappingChangedListener)) {
  }

  std::string DigitalInput::getTreeItemLabel() const {
    return Resource::getTreeItemLabel() + " (" + cResource->getLocalizedName() + ")";
  }

  void DigitalInput::stateChanged() {
    if (cMappingChangedListener) {
      cMappingChangedListener();
    }
  }
}
 