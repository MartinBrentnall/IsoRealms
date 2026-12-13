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
#include "DigitalControl.h"

#include "IsoRealms/Resources/Client/DigitalInput.h"

namespace IsoRealms {
  DigitalControl::DigitalControl(IComponentData& componentData, std::function<void(bool)> stateChangedCallback, std::function<void()> mappingsChangedCallback) :
            cComponentData(componentData),
            cStateChangedCallback(stateChangedCallback),
            cMappingsChangedCallback(mappingsChangedCallback) {
  }

  void DigitalControl::notifyMappingsChanged() {
    if (cMappingsChangedCallback) {
      cMappingsChangedCallback();
    }
  }

  std::unique_ptr<DigitalInput> DigitalControl::createBoundDigitalInput() {
    return std::make_unique<DigitalInput>(cComponentData, [this]() {
      notifyMappingsChanged();
    });
  }

  void DigitalControl::define(IComponentDefiner& definer) {
    definer.scope("", "", [this, &definer]() {
      definer.array("mappings", cDefMapping, [](const std::unique_ptr<InputMapping>& mMapping)->InputMapping& {return *mMapping;}, [this, &definer](InputMapping& mapping) {
        mapping.define(definer, [this, &mapping]() {
          Utils::removeElementUnique(cDefMapping, &mapping);
          notifyMappingsChanged();
        });
      }, [this]()->InputMapping& {
        InputMapping& mMapping = *cDefMapping.emplace_back(std::make_unique<InputMapping>(createBoundDigitalInput()));
        notifyMappingsChanged();
        return mMapping;
      });
    }, nullptr, IComponentDefiner::resourceMetadataHint("", "DigitalControl") + IComponentDefiner::HINT_INLINE);
  }

  void DigitalControl::reset() {
    cRuntimeState = false;
    for (std::unique_ptr<InputMapping>& mMapping : cDefMapping) {
      mMapping->reset();
    }
    for (std::unique_ptr<InputMapping>& mMapping : cRuntimeMapping) {
      mMapping->reset();
    }
  }
  
  bool DigitalControl::input(sf::Event& event) {
    std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    bool mActive = false;
    for (std::unique_ptr<InputMapping>& mInput : mMapping) {
      if (mInput->input(event)) {
        mActive = true;
      }
    }

    if (mActive != cRuntimeState) {
      cRuntimeState = mActive;
      if (cStateChangedCallback) {
        cStateChangedCallback(cRuntimeState);
      }
      return true;
    }
    return false;
  }

  void DigitalControl::resetInput() {
    if (cRuntimeState) {
      cRuntimeState = false;
      if (cStateChangedCallback) {
        cStateChangedCallback(cRuntimeState);
      }
    }

    std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    for (std::unique_ptr<InputMapping>& mInput : mMapping) {
      mInput->reset();
    }
  }

  void DigitalControl::addDefaultBinding(std::unique_ptr<DigitalInput> input) {
    cDefMapping.push_back(std::make_unique<InputMapping>(std::move(input)));
  }

  IComponentData& DigitalControl::getComponentData() {
    return cComponentData;
  }

  bool DigitalControl::getValue() const {
    return cRuntimeState;
  }
  
  DigitalControl::InputMapping::InputMapping(std::unique_ptr<DigitalInput> input) :
            cInput(std::move(input)) {
  }

  bool DigitalControl::InputMapping::matches(sf::Event& event) const {
    return (*cInput)->matches(event);
  }

  bool DigitalControl::InputMapping::input(sf::Event& event) {
    if ((*cInput)->matches(event)) {
      cState = (*cInput)->getState(event);
    }
    return cState;
  }

  void DigitalControl::InputMapping::reset() {
    cState = false;
  }

  std::string DigitalControl::InputMapping::getShortName() const {
    return (*cInput)->getShortName();
  }

  void DigitalControl::InputMapping::define(IComponentDefiner& definer, std::function<void()> removeFunction) {
    definer.propertyResource("mapping", *cInput, IComponentDefiner::HINT_INLINE_IMMEDIATE, removeFunction);
  }
}
