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
#include "Module.h"

#include "IsoRealms/IModuleHandle.h"
#include "IsoRealms/Exception/InitException.h"
#include "IsoRealms/Exception/ComponentInitException.h"
#include "IsoRealms/Persistence/JSONDocument.h"
#include "IsoRealms/System.h"

#include "ComponentType.h"

#include <locale>

namespace IsoRealms {
  Module::Module(const std::string& name, Project& project, LuaState* luaState) :
            cProject(project),
            cModuleResourceRegistry(*this),
            cName(name) {
    std::string mModulePath = "IsoRealms-" + name;
    if (!System::moduleExists(mModulePath, false)) {
      throw InitException("ERROR: Module::Module: Specified module \"" + mModulePath + "\" not found");
    }
    std::string mModuleLocation = std::filesystem::current_path().string() + "/" + System::getModulePath(mModulePath, false);
#ifdef __linux__
    cModuleHandle = dlopen(mModuleLocation.c_str(), RTLD_NOW);
    if (!cModuleHandle) {
      throw InitException("ERROR: Module::Module: Specified module \"" + mModuleLocation + "\" could not be loaded: Error code: " + std::string(dlerror()));
    }
    createModule* mCreateFunction = voidToFunction<createModule*>(dlsym(cModuleHandle, "create"));
    const char* mDlsymError = dlerror();
    if (mDlsymError) {
      throw InitException("ERROR: Module::Module: Specified module \"" + mModuleLocation + "\" does not have create function: Error code: " + std::string(mDlsymError));
    }
    initLuaInterfaces* mInitLuaInterfacesFunction = voidToFunction<initLuaInterfaces*>(dlsym(cModuleHandle, "initLua"));
    mDlsymError = dlerror();
    if (!mDlsymError) {
#elif _WIN32
    HINSTANCE cModuleHandle = LoadLibrary(mModuleLocation.c_str());
    if (!cModuleHandle) {
      throw InitException("ERROR: Module::Module: Specified module \"" + mModuleLocation + "\" could not be loaded: Error code: " + Utils::toString(static_cast<int>(GetLastError())));
    }

    createModule mCreateFunction = (createModule) GetProcAddress(cModuleHandle, "create");
    if (!mCreateFunction) {
      throw InitException("ERROR: Module::Module: Specified module \"" + mModuleLocation + "\" does not have create function: Error code: " + Utils::toString(static_cast<int>(GetLastError())));
    }

    initLuaInterfaces mInitLuaInterfacesFunction = (initLuaInterfaces) GetProcAddress(cModuleHandle, "initLua");
    if (mInitLuaInterfacesFunction) {
#endif
      mInitLuaInterfacesFunction(luaState);
    }

    // Create the module.
    cModule = mCreateFunction(&project, this);

    loadPresentationMetadata();
  }

  void Module::loadPresentationMetadata() {
    cLongName = cName;
    std::locale mLocale("");
    std::string mMetadataPath = "Metadata/" + cName + "/" + cName + "." + mLocale.name();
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
      return;
    }

    JSONDocument mMetadataDocument(mMetadataPath + ".json", false);
    cDescription = mMetadataDocument.getString("description");
    if (mMetadataDocument.hasMember("longName")) {
      cLongName = mMetadataDocument.getString("longName");
    }
  }

  void Module::publish() {

    // TODO: I don't remember why this is separate from the constructor.
    cModule->publish(cModuleResourceRegistry);
  }

  bool Module::needsSaving(const ProjectFile* savingProject) const {
    for (const std::pair<const std::string, std::unique_ptr<ComponentType>>& mComponentType : cComponentTypes) {
      if (mComponentType.second->needsSaving(savingProject)) {
        return true;
      }
    }
    return false;
  }

  bool Module::hasPreferences() const {
    return cModule->hasPreferences();
  }

  void Module::definePreferences(IComponentDefiner& definer) {
    cModule->definePreferences(definer);
  }

  void Module::updateInputs(unsigned int milliseconds) {
    cModule->updateInputs(milliseconds);
  }
  
  void Module::updateRuntime(unsigned int milliseconds) {
    cModule->updateRuntime(milliseconds);
  }
  
  void Module::updateEditing(unsigned int milliseconds) {
    cModule->updateEditing(milliseconds);
  }
  
  void Module::reset() {
    cModule->reset();
  }

  void Module::input(sf::Event& event) {
    cModule->input(event);
  }

  void Module::resetInput() {
    cModule->resetInput();
  }
  
  ComponentType* Module::getComponentType(const std::string& id) {
    std::map<std::string, std::unique_ptr<ComponentType>>::iterator mComponentType = cComponentTypes.find(id);
    if (mComponentType == cComponentTypes.end()) {
      return nullptr;
    }
    return mComponentType->second.get();
  }

  void Module::add(IComponentTypeDefinition* resourceTypeDefinition, const std::string& id) {
    ComponentType* mComponentType = getComponentType(id);
    if (mComponentType != nullptr) {
      throw ArgumentException("ERROR: Module::add: Cannot add component type definition because there is already a component type definition of ID \"" + id + "\".");
    }
    cComponentTypes[id] = std::make_unique<ComponentType>(resourceTypeDefinition, *this);
  }

  std::string Module::getName() {
    return cName;
  }

  std::string Module::getLongName() const {
    return cLongName;
  }

  std::string Module::getDescription() const {
    return cDescription;
  }

  std::string Module::getCategoryDescription(const std::string& key) const {
    std::map<std::string, std::string>::const_iterator it = cCategoryDescriptions.find(key);
    if (it == cCategoryDescriptions.end()) {
      return "TODO: Category description for \"" + key + "\".";
    }
    return it->second;
  }

  std::vector<ComponentType*> Module::getComponentTypes() {
    std::vector<ComponentType*> mComponentTypes;
    for (const std::pair<const std::string, std::unique_ptr<ComponentType>>& mComponentType : cComponentTypes) {
      mComponentTypes.emplace_back(mComponentType.second.get());
    }
    return mComponentTypes;
  }

  std::string Module::getName(const ComponentType* resourceType) const {
    for (const std::pair<const std::string, std::unique_ptr<ComponentType>>& mComponentType : cComponentTypes) {
      if (mComponentType.second.get() == resourceType) {
        return mComponentType.first;
      }
    }
    throw ArgumentException("ERROR: Module::getName: Specified component type not found in this module.");
  }

  std::string Module::getPath() {
    return getName();
  }
  
  std::string Module::getDataPath(bool user) {
    return cProject.getDataPath(user) + "/" + getName();
  }
  
  ProjectFile* Module::getProjectFile() {
    return cProject.getProjectFile();
  }
  
  void Module::makeUserDataDirectory(const std::string& resourcePath) {
    cProject.makeUserDataDirectory(getName() + "/" + resourcePath);
  }

  void Module::renameUserDataDirectory(const std::string& path, const std::string& oldName, const std::string& newName) {
    cProject.renameUserDataDirectory(getName() + "/" + path, oldName, newName);
  }
  
  std::string Module::getProjectPathPrefix(bool user) {
    return cProject.getProjectPathPrefix(user);
  }

  /*****************************\
   * Implements IComponentData *
  \*****************************/
  std::string Module::getComponentID() const {
    return cName;
  }

  std::string Module::getComponentName() const {
    return "";
  }

  std::string Module::getPath(const std::string& file, bool user) const {
    return cProject.getPath(file, user);
  }

  void Module::makeUserDataDirectory() {
    cProject.makeUserDataDirectory(getName());
  }

  bool Module::isIncluded() const {
    return false;
  }

  bool Module::isReadOnly() const {
    return false;
  }

  void Module::setOwner(ProjectFile* owner) {
    cProject.setOwner(owner);
  }

  Project& Module::getProject() {
    return cProject;
  }

  const Project& Module::getProject() const {
    return cProject;
  }

  Project& Module::getResourceManager() {
    return cProject;
  }

  IActionContext& Module::getDummyActionContext() {
    return *this;
  }

  void Module::republish() {
    // Nothing to do.
  }

  IComponentData& Module::getComponentData() {
    return *this;
  }

  IEventBindings* Module::getBindingRegistry() {
    return nullptr;
  }

  Module::~Module() {
#ifdef __linux__
    destroyModule* mDestroyFunction = voidToFunction<destroyModule*>(dlsym(cModuleHandle, "destroy"));
    mDestroyFunction(cModule);
    dlclose(cModuleHandle);
#elif _WIN32
    destroyModule mDestroyFunction = (destroyModule) GetProcAddress(cModuleHandle, "destroy");
    mDestroyFunction(cModule);
    FreeLibrary(cModuleHandle);
#endif
  }
}
