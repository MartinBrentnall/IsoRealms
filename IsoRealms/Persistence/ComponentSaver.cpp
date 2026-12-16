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
#include "ComponentSaver.h"

#include "IsoRealms/Condition/Condition.h"
#include "IsoRealms/Editing/Property/ITreeSelectorObject.h"
#include "IsoRealms/IComponentData.h"
#include "IsoRealms/IComponent.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/Project/Module.h"
#include "IsoRealms/Project/ComponentType.h"
#include "IsoRealms/Project/Project.h"
#include "IsoRealms/Resources/Type/IEditable.h"

namespace IsoRealms {
  namespace {

    std::string modulePreferencesFilename(Module& module) {
      return "Module_" + module.getName() + ".json";
    }
  }

  ComponentSaver::ComponentSaver(IComponentData& resourceData) :
            cComponentData(resourceData) {
  }

  ComponentSaver::ComponentSaver(IComponentData& resourceData, ProjectFile& persistingProjectFile) :
            cComponentData(resourceData) {
    pushDocument(persistingProjectFile.cFile.getRelativePath(), &persistingProjectFile);
  }

  void ComponentSaver::captureTreeSelectorProperties(IComponentData& componentData, ITreeSelectorObject& item, JSONObject object) {
    ComponentSaver mSaver(componentData);
    mSaver.pushObject(object);
    item.defineTreeItem(mSaver);
    mSaver.popObject();
  }

  void ComponentSaver::captureDefinedProperties(IComponentData& componentData, const std::function<void(IComponentDefiner&)>& defineProperties, JSONObject object) {
    ComponentSaver mSaver(componentData);
    mSaver.pushObject(object);
    defineProperties(mSaver);
    mSaver.popObject();
  }

  void ComponentSaver::pushDocument(const std::string& file, ProjectFile* persistingProjectFile) {
    cDocuments.push_back(std::make_unique<JSONDocument>());
    cFilenames.push_back(file);
    cPersistingProjectFiles.push_back(persistingProjectFile);
    cObjects.push_back(cDocuments.back()->addObject("project"));
  }

  void ComponentSaver::popDocument() {
    cDocuments.pop_back();
    cFilenames.pop_back();
    cPersistingProjectFiles.pop_back();
    cObjects.pop_back();
  }

  void ComponentSaver::finish() {
    if (!cDocuments.empty()) {
      cDocuments.back()->save(cFilenames.back());
    }
  }

  ProjectFile* ComponentSaver::getPersistingProjectFile() {
    return cPersistingProjectFiles.empty() ? nullptr : cPersistingProjectFiles.back();
  }

  JSONObject& ComponentSaver::currentObject() {
    return cObjects.back();
  }

  const JSONObject& ComponentSaver::currentObject() const {
    return cObjects.back();
  }

  void ComponentSaver::pushObject(JSONObject object) {
    cObjects.push_back(object);
  }

  void ComponentSaver::popObject() {
    cObjects.pop_back();
  }

  bool ComponentSaver::beginSavePropertyArray(const std::string& key) {
    currentObject().addArray(key);
    cSaveArrayKeys.push_back(key);
    return true;
  }

  void ComponentSaver::beginSavePropertyArrayElement() {
    pushObject(currentObject().getArray(cSaveArrayKeys.back()).addObject());
  }

  void ComponentSaver::endSavePropertyArrayElement() {
    popObject();
  }

  void ComponentSaver::endSavePropertyArray() {
    cSaveArrayKeys.pop_back();
  }

  bool ComponentSaver::beginSaveKeyedArray(const std::string& key) {
    if (!key.empty()) {
      pushObject(currentObject().addObject(key));
      cSaveKeyedArrayKeys.push_back(key);
      return true;
    }
    return false;
  }

  void ComponentSaver::beginSaveKeyedMember(const std::string& memberKey) {
    pushObject(currentObject().addObject(memberKey));
  }

  void ComponentSaver::endSaveKeyedMember() {
    popObject();
  }

  void ComponentSaver::endSaveKeyedArray() {
    if (!cSaveKeyedArrayKeys.empty()) {
      cSaveKeyedArrayKeys.pop_back();
      popObject();
    }
  }

  void ComponentSaver::propertyAdd(const std::string& key, const std::string& value, std::function<void()> addPropertyFunction, const Options& hint) {
    // Nothing to do.
  }

  void ComponentSaver::propertyBoolean(const std::string& key, std::function<bool()> getter, std::function<void(bool)> setter, bool defaultValue, std::function<void()> removeFunction, PropertyBooleanConfirmCallback confirmCustom) {
    currentObject().addBoolean(key, getter(), defaultValue);
  }

  void ComponentSaver::propertyCode(const std::string& key, std::function<std::string()> getter, std::function<void(const std::string&)> setter, std::function<void()> removeFunction) {
    currentObject().addString(key, getter());
  }

  void ComponentSaver::propertyColourChannel(const std::string& key, std::function<float()> valueFunction, float* minRed, float* minGreen, float* minBlue, float* minAlpha, float* maxRed, float* maxGreen, float* maxBlue, float* maxAlpha, std::function<void(const float)> confirmationCallback) {
    currentObject().addFloat(key, valueFunction());
  }

  void ComponentSaver::propertyColourHue(const std::string& key, std::function<float()> valueFunction, float* saturation, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) {
    // This is a calculated property, so we don't need to save it to JSON.
  }

  void ComponentSaver::propertyColourLightness(const std::string& key, std::function<float()> valueFunction, float* hue, float* saturation, float* alpha, std::function<void(const float)> confirmationCallback) {
    // This is a calculated property, so we don't need to save it to JSON.
  }

  void ComponentSaver::propertyColourSaturation(const std::string& key, std::function<float()> valueFunction, float* hue, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) {
    // This is a calculated property, so we don't need to save it to JSON.
  }

  void ComponentSaver::propertyCondition(const std::string& key, std::vector<ConditionElement*> availableElements, std::function<std::optional<Condition>&()> getter, std::function<void(std::optional<Condition>&)> setter, const Options& hint) {
    std::optional<Condition>& mCondition = getter();
    if (mCondition.has_value()) {
      pushObject(currentObject().addObject(key));
      mCondition->define(*this, availableElements);
      popObject();
    }
  }

  void ComponentSaver::propertyEditor(const std::string& key, IEditable* editable) {
    // Nothing to do.
  }

  void ComponentSaver::propertyFloat(const std::string& key, std::function<float()> getter, std::function<void(float)> setter, float defaultValue, std::function<bool(float)> validityChecker, std::function<void()> removeFunction) {
    currentObject().addFloat(key, getter(), defaultValue);
  }

  void ComponentSaver::propertyInteger(const std::string& key, std::function<int()> getter, std::function<void(int)> setter, int defaultValue, std::function<bool(int)> validityChecker, std::function<void()> removeFunction, const Options& hint) {
    currentObject().addInteger(key, getter(), defaultValue);
  }

  void ComponentSaver::propertyKey(const std::string& key, std::function<std::string()> getter, std::function<void(sf::Keyboard::Key)> setter, std::function<void()> removeFunction) {
    currentObject().addString(key, getter());
  }

  void ComponentSaver::propertyList(const std::string& key, const std::vector<std::string>& options, std::function<std::string()> getter, std::function<void(const std::string& value)> setter, const std::string& defaultValue, std::function<void()> removeFunction) {
    currentObject().addString(key, getter(), defaultValue);
  }

  void ComponentSaver::propertyOptional(const std::string& key, IOptionalObject& optionalSource, const std::string& noneLabel, std::function<bool()> noneIcon, std::function<void(const std::string&)> choiceCallback, std::function<std::string()> valueGetter, const Options& hint) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_TRANSIENT) == "true") {
      return;
    }
    if (valueGetter) {
      currentObject().addString(key, valueGetter());
    }
  }

  void ComponentSaver::propertyResource(const std::string& key, ITreeSelectorObject& item, const Options& hint, std::function<void()> removeFunction) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_TRANSIENT) == "true") {
      return;
    }
    if (hint.getOption(IComponentDefiner::HINT_KEY_INLINE) == "true") {
      item.defineTreeItem(*this);
    } else {
      pushObject(currentObject().addObject(key));
      item.defineTreeItem(*this);
      popObject();
    }
  }

  void ComponentSaver::propertyString(const std::string& key, std::function<std::string()> getter, std::function<void(const std::string&)> setter, const std::string& defaultValue, std::function<bool(const std::string&)> validityChecker, std::function<void()> removeFunction, PropertyConfirmCallback confirmCustom, const Options& hint) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_TRANSIENT) == "true") {
      return;
    }
    currentObject().addString(key, getter(), defaultValue);
  }

  void ComponentSaver::propertyUnsignedInteger(const std::string& key, std::function<unsigned int()> getter, std::function<void(unsigned int)> setter, unsigned int defaultValue, std::function<bool(unsigned int)> validityChecker, std::function<void()> removeFunction, const Options& hint) {
    currentObject().addInteger(key, static_cast<int>(getter()), static_cast<int>(defaultValue));
  }

  void ComponentSaver::scopeModule(Module& module, std::function<void()> removeFunction) {
    std::vector<ComponentType*> mComponentTypes = module.getComponentTypes();
    if (module.needsSaving(getPersistingProjectFile())) {
      for (ComponentType* mComponentType : mComponentTypes) {
        if (mComponentType->needsSaving(getPersistingProjectFile())) {
          scope(mComponentType->getName(), "", [this, mComponentType]() {
            mComponentType->define(*this);
          }, nullptr, IComponentDefiner::HINT_NESTED);
        }
      }
    }
  }

  void ComponentSaver::scopeModulePreferences(Module& module) {
    if (!module.hasPreferences()) {
      return;
    }

    // Push document without starting object.
    const std::string mFilename = modulePreferencesFilename(module);
    cDocuments.push_back(std::make_unique<JSONDocument>());
    cFilenames.push_back(mFilename);
    cPersistingProjectFiles.push_back(nullptr);
    cObjects.push_back(cDocuments.back()->getRootObject());
    
    module.definePreferences(*this);
    cDocuments.back()->save(cFilenames.back());
    popDocument();
  }

  void ComponentSaver::scope(const std::string& key, const std::string& value, std::function<void()> subProperties, std::function<void()> removeFunction, const Options& hint, std::function<bool()> icon) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_TRANSIENT) == "true") {
      return;
    }
    if (hint.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      subProperties();
      return;
    }
    const std::string mFilePath = hint.getOption(IComponentDefiner::HINT_KEY_DOCUMENT);
    if (!mFilePath.empty()) {
      const bool mWritable = hint.getOption(IComponentDefiner::HINT_KEY_WRITABLE) == "true";
      if (!mWritable) {
        return;
      }
      ProjectFile* mPersistingProjectFile = nullptr;
      if (!mFilePath.empty()) {
        mPersistingProjectFile = static_cast<Project&>(cComponentData).getProjectFileByPath(mFilePath);
      }
      pushDocument(mFilePath, mPersistingProjectFile);
      subProperties();
      popDocument();
      return;
    }
    if (hint.getOption(IComponentDefiner::HINT_KEY_NESTED) == "true") {
      pushObject(currentObject().addObject(key));
      subProperties();
      const bool mEmpty = currentObject().isEmpty();
      popObject();
      if (mEmpty) {
        currentObject().removeMember(key);
      }
    } else {
      subProperties();
    }
  }

  void ComponentSaver::spacer(float height) {
    // Nothing to do.
  }

  void ComponentSaver::keyedArray(const std::string& key, const std::string& addKey, IKeyedArraySource& source, const Options& hint) {
    if (source.isEmpty()) {
      return;
    }
    const bool mOpenedKeyedArray = beginSaveKeyedArray(key);
    source.forEachMember([this](const std::string& name, const std::function<void()>& define) {
      beginSaveKeyedMember(name);
      define();
      endSaveKeyedMember();
    });
    if (mOpenedKeyedArray) {
      endSaveKeyedArray();
    }
  }

  void ComponentSaver::scopeOwnedResource(ProjectFile* ownerProjectFile, ProjectFile* loadingProjectFile, std::function<void()> scopeMember) {
    const ProjectFile* mPersistingProjectFile = cPersistingProjectFiles.back();
    if (mPersistingProjectFile != nullptr && ownerProjectFile == mPersistingProjectFile) {
      scopeMember();
    }
  }

  void ComponentSaver::scopeOwnedKeyedArray(const std::string& key, const std::string& addKey, IOwnedKeyedArraySource& source, std::function<void(IOwnedKeyedMember& member)> scopeMember, const Options& hint) {
    if (source.isEmpty()) {
      return;
    }
    const ProjectFile* mPersistingProjectFile = cPersistingProjectFiles.back();
    std::vector<std::pair<std::string, IOwnedKeyedMember*>> mMembers;
    source.forEachMember([&mMembers, mPersistingProjectFile](const std::string& name, IOwnedKeyedMember& member) {
      if (mPersistingProjectFile != nullptr && member.needsSaving(mPersistingProjectFile)) {
        mMembers.emplace_back(name, &member);
      }
    });
    if (mMembers.empty()) {
      return;
    }
    const bool mOpenedKeyedArray = beginSaveKeyedArray(key);
    for (const std::pair<std::string, IOwnedKeyedMember*>& mMember : mMembers) {
      beginSaveKeyedMember(mMember.first);
      scopeMember(*mMember.second);
      endSaveKeyedMember();
    }
    if (mOpenedKeyedArray) {
      endSaveKeyedArray();
    }
  }

  void ComponentSaver::scopeModules(const std::string& key, const std::string& addKey, IModuleKeyedArraySource& source, std::function<void(Module& module)> scopeMember, const Options& hint) {
    if (source.isEmpty()) {
      return;
    }
    const ProjectFile* mPersistingProjectFile = cPersistingProjectFiles.back();
    std::vector<std::pair<std::string, Module*>> mMembers;
    source.forEachModule([&mMembers, mPersistingProjectFile](const std::string& name, Module& module) {
      if (mPersistingProjectFile != nullptr && module.needsSaving(mPersistingProjectFile)) {
        mMembers.emplace_back(name, &module);
      }
    });
    if (mMembers.empty()) {
      return;
    }
    const bool mOpenedKeyedArray = beginSaveKeyedArray(key);
    for (const std::pair<std::string, Module*>& mMember : mMembers) {
      beginSaveKeyedMember(mMember.first);
      scopeMember(*mMember.second);
      endSaveKeyedMember();
    }
    if (mOpenedKeyedArray) {
      endSaveKeyedArray();
    }
  }

  void ComponentSaver::scopeComponents(const std::string& key, const std::string& addKey, IComponentKeyedArraySource& source, std::function<void(IComponent& component)> scopeMember, const Options& hint) {
    if (source.isEmpty()) {
      return;
    }
    const ProjectFile* mPersistingProjectFile = cPersistingProjectFiles.back();
    std::vector<std::pair<std::string, IComponent*>> mMembers;
    source.forEachComponent([&mMembers, mPersistingProjectFile](const std::string& name, IComponent& component) {
      if (mPersistingProjectFile != nullptr && component.needsSaving(mPersistingProjectFile)) {
        mMembers.emplace_back(name, &component);
      }
    });
    if (mMembers.empty()) {
      return;
    }
    const bool mOpenedKeyedArray = beginSaveKeyedArray(key);
    for (const std::pair<std::string, IComponent*>& mMember : mMembers) {
      beginSaveKeyedMember(mMember.first);
      scopeMember(*mMember.second);
      endSaveKeyedMember();
    }
    if (mOpenedKeyedArray) {
      endSaveKeyedArray();
    }
  }

  void ComponentSaver::arraySource(const std::string& key, const std::string& addKey, IArraySource& source, const Options& hint, const std::function<void()>& defineNewMember) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_TRANSIENT) == "true") {
      return;
    }
    if (source.isEmpty()) {
      if (hint.getOption(IComponentDefiner::HINT_KEY_SAVE_EMPTY_ARRAY) != "true") {
        return;
      }
      if (!beginSavePropertyArray(key)) {
        return;
      }
      endSavePropertyArray();
      return;
    }
    if (!beginSavePropertyArray(key)) {
      return;
    }
    source.forEachMember([this](const std::function<void()>& define) {
      beginSavePropertyArrayElement();
      define();
      endSavePropertyArrayElement();
    });
    endSavePropertyArray();
  }

  void ComponentSaver::fixedArray(const std::string& key, IFixedArraySource& source, const Options& hint) {
    if (!beginSavePropertyArray(key)) {
      return;
    }
    source.forEachMember([this](unsigned int, const std::function<void()>& define) {
      beginSavePropertyArrayElement();
      define();
      endSavePropertyArrayElement();
    });
    endSavePropertyArray();
  }

  void ComponentSaver::onPersisted(std::function<void()> callback) {
    callback();
  }
}
