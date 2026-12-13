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

#include "IsoRealms/IComponentArraySource.h"
#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Resources/Client/DigitalInput.h"

namespace IsoRealms {
  class DigitalControl::LoadMappingsSource : public IArraySource {
    public:
    LoadMappingsSource(DigitalControl& control, IComponentDefiner& definer, const std::function<InputMapping&()>& addMapping) :
              cControl(control),
              cDefiner(definer),
              cAddMapping(addMapping) {
    }

    bool isEmpty() const override {
      return cControl.cRuntimeMapping.empty();
    }

    void forEachMember(const std::function<void(const std::function<void()>& define)>& visit) override {
    }

    void defineNewMember() override {
      InputMapping& mMapping = cAddMapping();
      mMapping.define(cDefiner, nullptr);
    }

    void notePersistedEmptyArray() override {
      cControl.cUsingCustomMappings = true;
      cControl.cMappingsOnDisk = true;
    }

    private:
    DigitalControl& cControl;
    IComponentDefiner& cDefiner;
    std::function<InputMapping&()> cAddMapping;
  };
  DigitalControl::DigitalControl(IComponentData& componentData, std::function<void(bool)> stateChangedCallback, std::function<void()> mappingsChangedCallback) :
            cComponentData(componentData),
            cStateChangedCallback(stateChangedCallback),
            cMappingsChangedCallback(mappingsChangedCallback) {
  }

  void DigitalControl::notifyMappingsChanged() {
    if (cApplyingPersistedMappings) {
      return;
    }
    promoteDefaultsToCustom();
    markMappingsDirty();
  }

  void DigitalControl::markMappingsDirty() {
    cMappingsDirty = true;
    if (cMappingsChangedCallback) {
      cMappingsChangedCallback();
    }
  }

  std::unique_ptr<DigitalInput> DigitalControl::createBoundDigitalInput() {
    return std::make_unique<DigitalInput>(cComponentData, [this]() {
      notifyMappingsChanged();
    });
  }

  void DigitalControl::promoteDefaultsToCustom() {
    if (cUsingCustomMappings || cDefMapping.empty()) {
      return;
    }
    cApplyingPersistedMappings = true;
    cRuntimeMapping.clear();
    for (const std::unique_ptr<InputMapping>& mDefault : cDefMapping) {
      cRuntimeMapping.push_back(cloneMapping(*mDefault));
    }
    cApplyingPersistedMappings = false;
    cUsingCustomMappings = true;
  }

  std::unique_ptr<DigitalControl::InputMapping> DigitalControl::cloneMapping(const InputMapping& source) {
    std::unique_ptr<DigitalInput> mInput = createBoundDigitalInput();
    mInput->copyMappingFrom(*source.cInput);
    return std::make_unique<InputMapping>(std::move(mInput));
  }

  void DigitalControl::removeMapping(InputMapping& mapping) {
    if (!cUsingCustomMappings) {
      std::ptrdiff_t mIndex = -1;
      for (std::size_t i = 0; i < cDefMapping.size(); i++) {
        if (cDefMapping[i].get() == &mapping) {
          mIndex = static_cast<std::ptrdiff_t>(i);
          break;
        }
      }
      promoteDefaultsToCustom();
      if (mIndex >= 0 && static_cast<std::size_t>(mIndex) < cRuntimeMapping.size()) {
        cRuntimeMapping.erase(cRuntimeMapping.begin() + mIndex);
      }
    } else {
      Utils::removeElementUnique(cRuntimeMapping, &mapping);
    }
    markMappingsDirty();
  }

  std::vector<std::unique_ptr<DigitalControl::InputMapping>>& DigitalControl::activeMappings() {
    return cUsingCustomMappings ? cRuntimeMapping : cDefMapping;
  }

  const std::vector<std::unique_ptr<DigitalControl::InputMapping>>& DigitalControl::activeMappings() const {
    return cUsingCustomMappings ? cRuntimeMapping : cDefMapping;
  }

  std::vector<std::unique_ptr<DigitalControl::InputMapping>>& DigitalControl::editingMappings() {
    return cUsingCustomMappings ? cRuntimeMapping : cDefMapping;
  }

  void DigitalControl::defineMappingsArray(IComponentDefiner& definer, std::vector<std::unique_ptr<InputMapping>>& mappings, const std::function<InputMapping&()>& addMapping, const Options& hint) {
    definer.array("mappings", mappings, [](const std::unique_ptr<InputMapping>& mMapping) -> InputMapping& {
      return *mMapping;
    }, [this, &definer](InputMapping& mapping) {
      mapping.define(definer, [this, &mapping]() {
        removeMapping(mapping);
      });
    }, addMapping, hint);
  }

  void DigitalControl::define(IComponentDefiner& definer) {
    const std::function<InputMapping&()> mLoadMapping = [this]() -> InputMapping& {
      return *cRuntimeMapping.emplace_back(std::make_unique<InputMapping>(std::make_unique<DigitalInput>(cComponentData)));
    };
    const std::function<InputMapping&()> mEditMapping = [this]() -> InputMapping& {
      promoteDefaultsToCustom();
      InputMapping& mMapping = *cRuntimeMapping.emplace_back(std::make_unique<InputMapping>(createBoundDigitalInput()));
      markMappingsDirty();
      return mMapping;
    };

    definer.scope("", "", [this, &definer, mLoadMapping, mEditMapping]() {
      definer.onInitialised([this, &definer, mLoadMapping]() {
        cApplyingPersistedMappings = true;
        LoadMappingsSource mSource(*this, definer, mLoadMapping);
        definer.array("mappings", "mappings", mSource);
        for (std::unique_ptr<InputMapping>& mMapping : cRuntimeMapping) {
          std::unique_ptr<DigitalInput> mLoaded = std::move(mMapping->cInput);
          std::unique_ptr<DigitalInput> mBound = createBoundDigitalInput();
          mBound->copyMappingFrom(*mLoaded);
          mMapping->cInput = std::move(mBound);
        }
        cApplyingPersistedMappings = false;
        if (!cRuntimeMapping.empty()) {
          cUsingCustomMappings = true;
          cMappingsOnDisk = true;
        }
      }, IComponentDefiner::HINT_IMMEDIATE);

      definer.onPersisted([this, &definer, mEditMapping]() {
        if (!cMappingsDirty && !cMappingsOnDisk) {
          return;
        }
        if (!cUsingCustomMappings) {
          return;
        }
        Options mHint;
        if (cRuntimeMapping.empty()) {
          mHint.addOption(IComponentDefiner::HINT_KEY_SAVE_EMPTY_ARRAY, "true");
        }
        defineMappingsArray(definer, cRuntimeMapping, mEditMapping, mHint);
        cMappingsOnDisk = true;
      });

      if (definer.presentsAbsentMappingDefaults()) {
        defineMappingsArray(definer, editingMappings(), mEditMapping);
      }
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
    bool mActive = false;
    for (std::unique_ptr<InputMapping>& mInput : activeMappings()) {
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

    for (std::unique_ptr<InputMapping>& mInput : activeMappings()) {
      mInput->reset();
    }
  }

  void DigitalControl::addDefaultBinding(std::unique_ptr<DigitalInput> input) {
    input->setMappingChangedListener([this]() {
      notifyMappingsChanged();
    });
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