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
#include "DigitalControlResource.h"

#include "Modules/Basics/Basics.h"

namespace IsoRealms::Basics {
  DigitalControlResource::DigitalControlResource(IComponentData& owner) :
            cProject(owner.getProject()),
            cComponentData(owner),
            cLuaBinding(owner.getProject().getLuaState(), this) {
  }

  DigitalControlResource::DigitalControlResource(Basics& basics, IComponentData& data) :
            DigitalControlResource(data) {
  }

  void DigitalControlResource::define(IComponentDefiner& definer) {
    definer.array("mappings", cDefMapping, [](const std::unique_ptr<InputMapping>& mMapping)->InputMapping& {return *mMapping;}, [this, &definer](InputMapping& mapping) {
      mapping.define(definer, [this, &mapping]() {
        Utils::removeElementUnique(cDefMapping, &mapping);
      });
    }, [this]()->InputMapping& {
      std::shared_ptr<DigitalInput> mInput = std::make_shared<DigitalInput>(cComponentData);
      mInput->setID("KeyboardKey");
      return *cDefMapping.emplace_back(std::make_unique<InputMapping>(mInput));
    });
  }

  void DigitalControlResource::publish(ResourcePublisher& publisher) {
    cStateNotifier = publisher.publish<IBoolean>(this,         "", "Digital Inputs");
    publisher.publish<IInputHandler>(            this,         "", "Digital Inputs");
    publisher.publish<IBinding>(                 &cLuaBinding, "", "Digital Inputs");
  }

  void DigitalControlResource::publish(ResourcePublisher& publisher, const std::string& parentID) {
    cStateNotifier = publisher.publish<IBoolean>(this,         parentID, "Digital Inputs");
    publisher.publish<IInputHandler>(            this,         parentID, "Digital Inputs");
    publisher.publish<IBinding>(                 &cLuaBinding, parentID, "Digital Inputs");
  }

  void DigitalControlResource::reset() {
    cRuntimeState = false;
    for (std::unique_ptr<InputMapping>& mMapping : cDefMapping) {
      mMapping->reset();
    }
    for (std::unique_ptr<InputMapping>& mMapping : cRuntimeMapping) {
      mMapping->reset();
    }
  }
  
  bool DigitalControlResource::getValue() const {
    return cRuntimeState;
  }
  
  bool DigitalControlResource::input(sf::Event& event) {
    std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    bool mActive = false;
    for (std::unique_ptr<InputMapping>& mInput : mMapping) {
      if (mInput->input(event)) {
        mActive = true;
      }
    }

    if (mActive != cRuntimeState) {
      cRuntimeState = mActive;
      cStateNotifier->stateChanged();
      return true;
    }
    return false;
  }

  void DigitalControlResource::resetInput() {
    if (cRuntimeState) {
      cRuntimeState = false;
      cStateNotifier->stateChanged();
    }

    std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    for (std::unique_ptr<InputMapping>& mInput : mMapping) {
      mInput->reset();
    }
  }

  std::string DigitalControlResource::getInputsString() const {
    const std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    std::string mInputsString;
    for (const std::unique_ptr<InputMapping>& mInput : mMapping) {
      if (!mInputsString.empty()) {
        mInputsString += ", ";
      }
      mInputsString += mInput->getShortName();
    }
    return mInputsString;
  }

  unsigned int DigitalControlResource::getMappingCount() const {
    return static_cast<unsigned int>(cRuntimeMapping.empty() ? cDefMapping.size() : cRuntimeMapping.size());
  }

  std::shared_ptr<DigitalInput> DigitalControlResource::getMapping(unsigned int index) const {
    const std::vector<std::unique_ptr<InputMapping>>& mMapping = cRuntimeMapping.empty() ? cDefMapping : cRuntimeMapping;
    if (index < mMapping.size()) {
      return mMapping[index]->getInput();
    }
    throw ActionException("DigitalInput::getMapping(" + Utils::toString(index) + ") : Index out of range: 0..." + Utils::toString(static_cast<int>(mMapping.size()) - 1) + ")");
  }

  void DigitalControlResource::addCustomInput(std::shared_ptr<DigitalInput> input) {
    cRuntimeMapping.push_back(std::make_unique<InputMapping>(input));
  }

  void DigitalControlResource::clearCustomInputs() {
    cRuntimeMapping.clear();
  }

  DigitalControlResource::InputMapping::InputMapping(std::shared_ptr<DigitalInput> input) :
            cInput(input) {
  }

  bool DigitalControlResource::InputMapping::matches(sf::Event& event) const {
    return (*cInput)->matches(event);
  }

  bool DigitalControlResource::InputMapping::input(sf::Event& event) {
    if ((*cInput)->matches(event)) {
      cState = (*cInput)->getState(event);
    }
    return cState;
  }

  void DigitalControlResource::InputMapping::reset() {
    cState = false;
  }

  std::string DigitalControlResource::InputMapping::getShortName() const {
    return (*cInput)->getShortName();
  }

  std::shared_ptr<DigitalInput> DigitalControlResource::InputMapping::getInput() const {
    return cInput;
  }

  void DigitalControlResource::InputMapping::define(IComponentDefiner& definer, std::function<void()> removeFunction) {
    definer.propertyResource("DefaultMapping", *cInput, IComponentDefiner::HINT_INLINE_IMMEDIATE, removeFunction);
  }
}
