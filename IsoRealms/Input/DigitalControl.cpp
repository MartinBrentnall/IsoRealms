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

#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Persistence/ComponentSaver.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/Resources/Client/DigitalInput.h"

#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

namespace IsoRealms {
  namespace {
    std::string serialiseMapping(IComponentData& owner, const DigitalInput& input) {
      JSONDocument mDocument;
      JSONObject mObject = mDocument.getRootObject();
      ComponentSaver::captureTreeSelectorProperties(owner, const_cast<DigitalInput&>(input), mObject);
      rapidjson::StringBuffer mBuffer;
      rapidjson::Writer<rapidjson::StringBuffer> mWriter(mBuffer);
      mDocument.getDocument().Accept(mWriter);
      return mBuffer.GetString();
    }
  }

  DigitalControl::DigitalControl(IComponentData& componentData, std::function<void(bool)> stateChangedCallback, std::function<void()> mappingsChangedCallback) :
            cComponentData(componentData),
            cStateChangedCallback(stateChangedCallback),
            cMappingsChangedCallback(mappingsChangedCallback) {
  }

  void DigitalControl::notifyMappingsChanged() {
    if (cLoadingMappings || !cMappingsChangedCallback) {
      return;
    }
    cMappingsChangedCallback();
  }

  std::unique_ptr<DigitalInput> DigitalControl::createBoundDigitalInput() {
    return std::make_unique<DigitalInput>(cComponentData, [this]() {
      notifyMappingsChanged();
    });
  }

  void DigitalControl::initRuntimeFromDefaults() {
    cRuntimeMapping.clear();
    for (const std::unique_ptr<InputMapping>& mDefault : cDefMapping) {
      std::unique_ptr<DigitalInput> mInput = createBoundDigitalInput();
      mInput->copyMappingFrom(*mDefault->cInput);
      cRuntimeMapping.push_back(std::make_unique<InputMapping>(std::move(mInput)));
    }
  }

  bool DigitalControl::runtimeMatchesDefaults() const {
    if (cRuntimeMapping.size() != cDefMapping.size()) {
      return false;
    }
    for (std::size_t i = 0; i < cDefMapping.size(); i++) {
      if (serialiseMapping(cComponentData, *cRuntimeMapping[i]->cInput) != serialiseMapping(cComponentData, *cDefMapping[i]->cInput)) {
        return false;
      }
    }
    return true;
  }

  void DigitalControl::define(IComponentDefiner& definer) {
    const std::function<InputMapping&()> mAddMapping = [this]() -> InputMapping& {
      InputMapping& mMapping = *cRuntimeMapping.emplace_back(std::make_unique<InputMapping>(createBoundDigitalInput()));
      notifyMappingsChanged();
      return mMapping;
    };

    const auto mDefineMappings = [&](const Options& hint) {
      definer.array("mappings", cRuntimeMapping, [](const std::unique_ptr<InputMapping>& mMapping) -> InputMapping& {
        return *mMapping;
      }, [this, &definer](InputMapping& mapping) {
        mapping.define(definer, [this, &mapping]() {
          Utils::removeElementUnique(cRuntimeMapping, &mapping);
          notifyMappingsChanged();
        });
      }, mAddMapping, hint);
    };

    definer.scope("", "", [this, &definer, mAddMapping, mDefineMappings]() {
      definer.onInitialised([this, &definer]() {
        cLoadingMappings = true;
        bool mLoadedFromFile = false;
        cRuntimeMapping.clear();
        definer.array("mappings", cRuntimeMapping, [](const std::unique_ptr<InputMapping>& mMapping) -> InputMapping& {
          return *mMapping;
        }, [&definer](InputMapping& mapping) {
          mapping.define(definer, nullptr);
        }, [this]() -> InputMapping& {
          return *cRuntimeMapping.emplace_back(std::make_unique<InputMapping>(std::make_unique<DigitalInput>(cComponentData)));
        }, Options::EMPTY, &mLoadedFromFile);
        if (!mLoadedFromFile) {
          initRuntimeFromDefaults();
        } else {
          for (std::unique_ptr<InputMapping>& mMapping : cRuntimeMapping) {
            std::unique_ptr<DigitalInput> mLoaded = std::move(mMapping->cInput);
            std::unique_ptr<DigitalInput> mBound = createBoundDigitalInput();
            mBound->copyMappingFrom(*mLoaded);
            mMapping->cInput = std::move(mBound);
          }
        }
        cLoadingMappings = false;
      }, IComponentDefiner::HINT_IMMEDIATE);

      definer.onPersisted([this, mDefineMappings]() {
        if (runtimeMatchesDefaults()) {
          return;
        }
        Options mHint;
        if (cRuntimeMapping.empty()) {
          mHint.addOption(IComponentDefiner::HINT_KEY_SAVE_EMPTY_ARRAY, "true");
        }
        mDefineMappings(mHint);
      });

      mDefineMappings(IComponentDefiner::HINT_TRANSIENT);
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
    for (std::unique_ptr<InputMapping>& mInput : cRuntimeMapping) {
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

    for (std::unique_ptr<InputMapping>& mInput : cRuntimeMapping) {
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