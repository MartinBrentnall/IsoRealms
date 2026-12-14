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
#include "ComponentEditor.h"

#include <stdexcept>

#include "IsoRealms/IComponentData.h"
#include "IsoRealms/Persistence/JSONObject.h"
#include "IsoRealms/Persistence/JSONThing.h"
#include "IsoRealms/Project/ComponentType.h"
#include "IsoRealms/Project/Module.h"
#include "IsoRealms/Project/Options.h"
#include "IsoRealms/Project/Project.h"
#include "IsoRealms/Project/Registry/IResourceProvider.h"

#include "Editing.h"
#include "IDialogManager.h"
#include "Property/IPropertyManager.h"
#include "Metadata.h"
#include "PropertyData.h"
#include "ResourceTypeMetadata.h"

namespace IsoRealms {
  ComponentEditor::ComponentEditor(Application& application, IDialogManager& dialogManager) :
            cApplication(application),
            cDialogManager(dialogManager) {
  }

  void ComponentEditor::refreshMetadata(Project& project) {

    // Open property menus store callbacks that capture ModuleMetadata and Metadata
    // pointers.  Rebuilding those maps while a menu is open leaves dangling
    // captures and crashes when a nested menu (e.g. a module category) is entered.
    if (cPropertyManagers.empty()) {
      cModuleMetadata.clear();
      cApplicationMetadata.clear();
    }

    if (cApplicationMetadata.empty()) {
      std::locale mLocale("");
      std::string mMetadataPath = "Metadata/IsoRealms." + mLocale.name();
      std::string::size_type mLastExtensionIndex = mMetadataPath.find_last_of('.');
      std::string::size_type mLastDashIndex = mMetadataPath.find_last_of('_');
      std::string::size_type mLastSeparatorIndex = (mLastExtensionIndex != std::string::npos && (mLastDashIndex == std::string::npos || mLastExtensionIndex > mLastDashIndex))
                                                 ? mLastExtensionIndex
                                                 : mLastDashIndex;
      while (!System::fileExists(mMetadataPath + ".json", false) && mLastSeparatorIndex != std::string::npos) {
        mMetadataPath = mMetadataPath.substr(0, mLastSeparatorIndex);
        mLastExtensionIndex = mMetadataPath.find_last_of('.');
        mLastDashIndex = mMetadataPath.find_last_of('_');
        mLastSeparatorIndex = (mLastExtensionIndex != std::string::npos && (mLastDashIndex == std::string::npos || mLastExtensionIndex > mLastDashIndex))
                            ? mLastExtensionIndex
                            : mLastDashIndex;
      }

      if (!System::fileExists(mMetadataPath + ".json", false)) {
        mMetadataPath = "Metadata/IsoRealms.en";
      }
      JSONDocument mMetadataDocument(mMetadataPath + ".json", false);
      JSONObject mRootObject(mMetadataDocument, mMetadataDocument.getDocument());
      for (JSONThing mSectionThing : mRootObject) {
        std::string mSectionName = mSectionThing.getName();
        JSONObject mSectionObject = mSectionThing.getValue();
        cApplicationMetadata.emplace(mSectionName, std::make_unique<Metadata>(mSectionObject));
      }
    }

    const Metadata& mComponentBaseMetadata = *cApplicationMetadata.at("Component");
    const std::vector<std::unique_ptr<Module>>& mModules = project.getModules();
    for (const std::unique_ptr<Module>& mModule : mModules) {
      if (cModuleMetadata.find(mModule->getName()) == cModuleMetadata.end()) {
        cModuleMetadata.emplace(mModule->getName(), std::make_unique<ModuleMetadata>(*mModule, mComponentBaseMetadata));
      }
    }
  }

  const Metadata& ComponentEditor::getApplicationMetadata(const std::string& section) const {
    return *cApplicationMetadata.at(section);
  }

  void ComponentEditor::openMenu(IPropertyManager& properties) {
    cPropertyManagers.push_back(&properties);
  }

  void ComponentEditor::closeMenu() {
    if (!cPropertyManagers.empty()) {
      cPropertyManagers.pop_back();
    }
  }

  void ComponentEditor::refreshOpenMenus() {
    for (IPropertyManager* mManager : cPropertyManagers) {
      mManager->refreshProperties();
    }
  }

  void ComponentEditor::confirmUserAction(const std::string& message, std::function<void()> onConfirm, std::function<void()> onCancel) {
    confirm(message, onConfirm, onCancel);
  }

  void ComponentEditor::refreshPropertyUI() {
    refreshOpenMenus();
  }

  IComponentData& ComponentEditor::getParent() const {
    return getProperties().getOwner();
  }

  IPropertyManager& ComponentEditor::getProperties() const {
    return *cPropertyManagers.back();
  }

  const Metadata& ComponentEditor::getCurrentMetadata() const {
    return getProperties().getMetadata();
  }

  const Metadata& ComponentEditor::getParentMenuMetadata() const {
    if (cPropertyManagers.size() < 2) {
      return getApplicationMetadata("Application");
    }
    return cPropertyManagers[cPropertyManagers.size() - 2]->getMetadata();
  }

  void ComponentEditor::propertyAdd(const std::string& key, const std::string& value, std::function<void()> addPropertyFunction, const Options& hint) {
    getProperties().addProperty(std::make_unique<PropertyAdd>(mergePropertyMetadata(getCurrentMetadata().getPropertyData(key), hint), *this, value, addPropertyFunction));
  }

  void ComponentEditor::propertyBoolean(const std::string& key, std::function<bool()> getter, std::function<void(bool)> setter, bool defaultValue, std::function<void()> removeFunction, PropertyBooleanConfirmCallback confirmCustom) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyNativeBoolean>(getCurrentMetadata().getPropertyData(key), *this, mParent, getter, setter, mParent.getProject(), removeFunction, confirmCustom));
  }

  void ComponentEditor::propertyCode(const std::string& key, std::function<std::string()> getter, std::function<void(const std::string&)> setter, std::function<void()> removeFunction) {
    getProperties().addProperty(std::make_unique<PropertyCode>(getParent().getProject(), getCurrentMetadata().getPropertyData(key), *this, getter, setter, removeFunction));
  }

  void ComponentEditor::propertyColourChannel(const std::string& key, std::function<float()> valueFunction, float* minRed, float* minGreen, float* minBlue, float* minAlpha, float* maxRed, float* maxGreen, float* maxBlue, float* maxAlpha, std::function<void(const float)> confirmationCallback) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyColourChannel>(mParent, key, getCurrentMetadata(), getCurrentMetadata().getPropertyData(key), *this, valueFunction, minRed, minGreen, minBlue, minAlpha, maxRed, maxGreen, maxBlue, maxAlpha, confirmationCallback));
  }

  void ComponentEditor::propertyColourHue(const std::string& key, std::function<float()> valueFunction, float* saturation, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyColourHue>(mParent, key, getCurrentMetadata(), getCurrentMetadata().getPropertyData(key), *this, valueFunction, saturation, lightness, alpha, confirmationCallback));
  }

  void ComponentEditor::propertyColourLightness(const std::string& key, std::function<float()> valueFunction, float* hue, float* saturation, float* alpha, std::function<void(const float)> confirmationCallback) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyColourLightness>(mParent, key, getCurrentMetadata(), getCurrentMetadata().getPropertyData(key), *this, valueFunction, hue, saturation, alpha, confirmationCallback));
  }

  void ComponentEditor::propertyColourSaturation(const std::string& key, std::function<float()> valueFunction, float* hue, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyColourSaturation>(mParent, key, getCurrentMetadata(), getCurrentMetadata().getPropertyData(key), *this, valueFunction, hue, lightness, alpha, confirmationCallback));
  }

  void ComponentEditor::propertyCondition(const std::string& key, std::vector<ConditionElement*> availableElements, std::function<std::optional<Condition>&()> getter, std::function<void(std::optional<Condition>&)> setter, const Options& hint) {
    getProperties().addProperty(std::make_unique<PropertyCondition>(getCurrentMetadata().getPropertyData(key), *this, availableElements, getter, setter));
  }

  void ComponentEditor::propertyEditor(const std::string& key, IEditable* editable) {
    getProperties().addProperty(std::make_unique<PropertyEditor>(getCurrentMetadata().getPropertyData(key), *this, editable));
  }

  void ComponentEditor::propertyFloat(const std::string& key, std::function<float()> getter, std::function<void(float)> setter, float defaultValue, std::function<bool(float)> validityChecker, std::function<void()> removeFunction) {
    getProperties().addProperty(std::make_unique<PropertyNativeFloat>(getCurrentMetadata().getPropertyData(key), *this, getter, validityChecker, setter, removeFunction));
  }

  void ComponentEditor::propertyInteger(const std::string& key, std::function<int()> getter, std::function<void(int)> setter, int defaultValue, std::function<bool(int)> validityChecker, std::function<void()> removeFunction, const Options& hint) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      return;
    }
    getProperties().addProperty(std::make_unique<PropertyNativeInteger>(getCurrentMetadata().getPropertyData(key), *this, getter, setter, validityChecker, removeFunction));
  }

  void ComponentEditor::propertyKey(const std::string& key, std::function<std::string()> getter, std::function<void(sf::Keyboard::Key)> setter, std::function<void()> removeFunction) {
    getProperties().addProperty(std::make_unique<PropertyKey>(getCurrentMetadata().getPropertyData(key), *this, getter, setter, removeFunction));
  }

  void ComponentEditor::propertyList(const std::string& key, const std::vector<std::string>& options, std::function<std::string()> getter, std::function<void(const std::string& value)> setter, const std::string& defaultValue, std::function<void()> removeFunction) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyList>(*this, mParent, mParent.getProject(), getCurrentMetadata().getPropertyData(key), options, getter, setter, removeFunction));
  }

  void ComponentEditor::propertyResource(const std::string& key, ITreeSelectorObject& item, const Options& hint, std::function<void()> removeFunction) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      return;
    }
    getProperties().addProperty(std::make_unique<PropertyTreeSelector>(*this, getParent(), mergePropertyMetadata(getCurrentMetadata().getPropertyData(key), hint), item, removeFunction));
  }

  void ComponentEditor::propertyString(const std::string& key, std::function<std::string()> getter, std::function<void(const std::string&)> setter, const std::string& defaultValue, std::function<bool(const std::string&)> validityChecker, std::function<void()> removeFunction, PropertyConfirmCallback confirmCustom, const Options& hint) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      return;
    }
    getProperties().addProperty(std::make_unique<PropertyNativeString>(getCurrentMetadata().getPropertyData(key), *this, getter, setter, validityChecker, removeFunction, confirmCustom));
  }

  void ComponentEditor::propertyOptional(const std::string& key, IOptionalObject& optionalSource, const std::string& noneLabel, std::function<bool()> noneIcon, std::function<void(const std::string&)> choiceCallback, std::function<std::string()> valueGetter, const Options& hint) {
    IComponentData& mParent = getParent();
    getProperties().addProperty(std::make_unique<PropertyOptional>(*this, mParent, mergePropertyMetadata(getCurrentMetadata().getPropertyData(key), hint), choiceCallback, mParent.getProject(), cApplication, optionalSource, noneLabel, noneIcon, valueGetter));
  }

  void ComponentEditor::propertyUnsignedInteger(const std::string& key, std::function<unsigned int()> getter, std::function<void(unsigned int)> setter, unsigned int defaultValue, std::function<bool(unsigned int)> validityChecker, std::function<void()> removeFunction, const Options& options) {
    if (options.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      return;
    }
    getProperties().addProperty(std::make_unique<PropertyNativeUnsignedInteger>(getCurrentMetadata().getPropertyData(key), *this, getter, setter, validityChecker, removeFunction));
  }

  void ComponentEditor::scopeModule(Module& module, std::function<void()> removeFunction) {
    std::string mModuleName = module.getName();
    std::map<std::string, std::unique_ptr<ModuleMetadata>>::iterator mModuleMetadata = cModuleMetadata.find(mModuleName);
    if (mModuleMetadata == cModuleMetadata.end() || mModuleMetadata->second == nullptr) {
      throw std::runtime_error("ERROR: ComponentEditor::scopeModule: No metadata loaded for module \"" + mModuleName + "\".");
    }
    mModuleMetadata->second->scopeCategories(*this, getProperties(), module, removeFunction);
  }

  void ComponentEditor::scopeModulePreferences(Module& module) {
    if (!module.hasPreferences()) {
      return;
    }
    Options mModuleHint;
    mModuleHint.addOption(IComponentDefiner::HINT_KEY_NESTED, "true");
    mModuleHint.addOption("name", "");
    mModuleHint.addOption("description", module.getDescription());
    scope(module.getName(), module.getLongName(), [&module, this]() {
      module.definePreferences(*this);
    }, nullptr, mModuleHint);
  }

  void ComponentEditor::scope(const std::string& key, const std::string& value, std::function<void()> subProperties, std::function<void()> removeFunction, const Options& hint, std::function<bool()> icon) {
    if (hint.getOption(IComponentDefiner::HINT_KEY_HIDDEN) == "true") {
      return;
    }
    applyResourceMetadataFromHint(hint);
    if (hint.getOption(IComponentDefiner::HINT_KEY_INLINE) == "true") {
      subProperties();
      return;
    }
    getProperties().addProperty(std::make_unique<PropertyStruct>(getParent(), mergePropertyMetadata(getCurrentMetadata().getPropertyData(key), hint), *this, value, subProperties, removeFunction, icon));
  }

  void ComponentEditor::spacer(float height) {
    getProperties().addSpacer(height);
  }

  void ComponentEditor::keyedArray(const std::string& key, const std::string& addKey, IKeyedArraySource& source, const Options& hint) {
    source.forEachMember([](const std::string&, const std::function<void()>& define) {
      define();
    });
    if (hint.getOption(IComponentDefiner::HINT_KEY_NO_ADD) != "true" && !addKey.empty()) {
      propertyAdd(addKey, "Add...", [&source]() {
        source.defineNewMember("");
      }, hint);
    }
  }

  void ComponentEditor::scopeModules(const std::string& key, const std::string& addKey, IModuleKeyedArraySource& source, std::function<void(Module& module)> scopeMember, const Options& hint) {
    source.forEachModule([&scopeMember](const std::string&, Module& module) {
      scopeMember(module);
    });
    if (hint.getOption(IComponentDefiner::HINT_KEY_NO_ADD) != "true" && !addKey.empty()) {
      propertyAdd(addKey, "Add...", [&source, &scopeMember]() {
        scopeMember(source.defineNewMember(""));
      }, hint);
    }
  }

  void ComponentEditor::scopeOwnedKeyedArray(const std::string& key, const std::string& addKey, IOwnedKeyedArraySource& source, std::function<void(IOwnedKeyedMember& member)> scopeMember, const Options& hint) {
    source.forEachMember([&scopeMember](const std::string&, IOwnedKeyedMember& member) {
      scopeMember(member);
    });
    if (hint.getOption(IComponentDefiner::HINT_KEY_NO_ADD) != "true" && !addKey.empty()) {
      propertyAdd(addKey, "Add...", [&source, &scopeMember]() {
        scopeMember(source.defineNewMember(""));
      }, hint);
    }
  }

  void ComponentEditor::scopeComponents(const std::string& key, const std::string& addKey, IComponentKeyedArraySource& source, std::function<void(IComponent& component)> scopeMember, const Options& hint) {
    source.forEachComponent([&scopeMember](const std::string&, IComponent& component) {
      scopeMember(component);
    });
    if (hint.getOption(IComponentDefiner::HINT_KEY_NO_ADD) != "true" && !addKey.empty()) {
      propertyAdd(addKey, "Add...", [&source, &scopeMember]() {
        scopeMember(source.defineNewMember("", nullptr));
      }, hint);
    }
  }

  void ComponentEditor::arraySource(const std::string& key, const std::string& addKey, IArraySource& source, const Options& hint, const std::function<void()>& defineNewMember) {
    source.forEachMember([](const std::function<void()>& define) {
      define();
    });
    if (hint.getOption(IComponentDefiner::HINT_KEY_NO_ADD) == "true") {
      return;
    }
    propertyAdd(addKey, "Add...", defineNewMember, hint);
  }

  void ComponentEditor::fixedArray(const std::string& key, IFixedArraySource& source, const Options& hint) {
    source.forEachMember([](unsigned int, const std::function<void()>& define) {
      define();
    });
  }

  bool ComponentEditor::isComponentReadOnly() const {
    return getParent().isReadOnly();
  }

  void ComponentEditor::confirm(const std::string& message, std::function<void()> confirm, std::function<void()> cancel) {
    cDialogManager.confirm(message, confirm, cancel);
  }

  void ComponentEditor::promoteComponentToProject() {
    IComponentData& mParent = getParent();
    mParent.setOwner(mParent.getProject().getProjectFile());
  }
  
  void ComponentEditor::pushComponentTypeMetadata(const Metadata& metadata) {
    getProperties().setMetadata(metadata);
  }

  const Metadata& ComponentEditor::resolveResourceMetadata(const std::string& moduleName, const std::string& resourceType) const {
    if (!moduleName.empty()) {
      std::map<std::string, std::unique_ptr<ModuleMetadata>>::const_iterator mModuleMetadata = cModuleMetadata.find(moduleName);
      if (mModuleMetadata != cModuleMetadata.end()) {
        const ResourceTypeMetadata* mResourceTypeMetadata = mModuleMetadata->second->getResourceType(resourceType);
        if (mResourceTypeMetadata != nullptr) {
          return mResourceTypeMetadata->getProperties();
        }
      }
    } else if (cApplicationMetadata.contains(resourceType)) {
      return *cApplicationMetadata.at(resourceType);
    }
    return getApplicationMetadata("Application");
  }

  void ComponentEditor::applyResourceMetadataFromHint(const Options& hint) {
    std::string mResourceType = hint.getOption(IComponentDefiner::HINT_KEY_METADATA_RESOURCE_TYPE);
    if (!mResourceType.empty()) {
      getProperties().setMetadata(resolveResourceMetadata(hint.getOption(IComponentDefiner::HINT_KEY_METADATA_MODULE), mResourceType));
    }
  }

  PropertyData ComponentEditor::mergePropertyMetadata(const PropertyData& metadata, const Options& hint) {
    std::string mName        = hint.hasOption("name")        ? hint.getOption("name")        : metadata.getName();
    std::string mDescription = hint.hasOption("description") ? hint.getOption("description") : metadata.getTooltip();
    std::string mValue       = hint.hasOption("value")       ? hint.getOption("value")       : metadata.getValue();
    return PropertyData(mName, mDescription, mValue);
  }



// ================================ Load component type metadata.

  // void ComponentType::loadMetadata(JSONObject object) {


// ================================ Read module long name from metadata file.

      // Read the long name from the metadata file.
      // std::string mLongName;
      // try {
      //   std::string mMetadataPath = Module::getMetadataPath(mName);
      //   JSONDocument mMetadataDocument(mMetadataPath + ".json", false);
      //   mLongName = mMetadataDocument.hasMember("longName") ? mMetadataDocument.getString("longName") : mName;
      // } catch (const InitException& e) {
      //   std::cout << "ERROR: ModuleChooser::forEachAvailableTreeItem: " << e.getMessage() << std::endl;
      //   mLongName = mName;
      // }

}
