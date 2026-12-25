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
#include "Project.h"

#include "IsoRealms/Application.h"
#include "IsoRealms/IComponentDefiner.h"
#include "IsoRealms/Resources/Type/IScreenListener.h"
#include "IsoRealms/DisplayResolution.h"
#include "IsoRealms/Utils.h"

#include "Module.h"

namespace IsoRealms {
  Project::Project(Application& application, std::function<void(bool)> onFinish) :
          cDefModuleChooser(*this),
          cApplication(application),
          cFunctionNotifyComplete(onFinish),
          cAnalogueInputs(*this),
          cBindings(*this),
          cColours(cApplication),
          cDigitalInputs(*this),
          cFloats(cApplication),
          cIntegers(cApplication),
          cScreens(*this),
          cStrings(*this),
          cTextures(*this),
          cDefProjectFileStructure(*this, "", true),
          cDefInputHandler(*this, cDefProjectFileStructure, *this),
          cDefScreen(*this, cDefProjectFileStructure, *this),
          cDefDefaultEditor(*this, cDefProjectFileStructure, *this),
          cDefActionOnStart(*this, cDefProjectFileStructure, *this),
          cDefActionOnCloseRequest(*this, cDefProjectFileStructure, *this),
          cLuaBindingApplication(cLuaState, &application),
          cLuaBindingProject(cLuaState, this),
          cLuaBindingOptions(cLuaState, &cDefOptions),
          cComponentsLoaded(false),
          cLoading(false),
          cProcessingInput(false),
          cRuntimeUpdatingRuntime(false),
          cRuntimeResetPostponed(false),
          cSavePreferencesPending(false),
          cQuitAction(*this) {
    add<IBinding, IBinding>(&cLuaBindingApplication, "Application", "Application");
    add<IBinding, IBinding>(&cLuaBindingProject,     "Project",     "Project");
    add<IBinding, IBinding>(&cLuaBindingOptions,     "Options",     "Options");
    add<IAction,  IAction> (&cQuitAction,            "Quit",        "Terminate the Application");
  }

  Project::Project(Application& application, std::function<void(bool)> onFinish, const std::string& file, bool user) :
            Project(application, onFinish) {
    cLoading = true;
    cProcessingInput = true;
    cDefProjectFileStructure.rename(file, user);

    // Load modules and any components declared within them
    std::unique_ptr<IComponentDefiner> mLoader = application.createComponentLoader(*this, file, user);
    define(*mLoader, getProjectFile());

    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->publish();
    }
    cComponentsLoaded = true;
    loadPreferences();

    // Initialise everything
    for (unsigned int j = 0; j < cInitialisers.size(); j++) {
      // std::cout << "INIT " << j << " OF " << cInitialisers.size() << std::endl;
      // if (j == 96) {
      //   std::cout << "DEBUG!" << std::endl;
      // }
      cInitialisers[j]();
    }
    cInitialisers.clear();

    // Screen listeners cannot notified of screens before initialisation, so we need to do it now.
    cScreens.notifyAllScreensAdded();

    cProcessingInput = false;
    cLoading = false;
  }

  Project::~Project() {
    // remove(&cLuaBindingApplication);
    // remove(&cLuaBindingProject);
    // remove(&cLuaBindingOptions);
    // remove(&cQuitAction);
  }
  
  void Project::define(IComponentDefiner& definer, ProjectFile* loadOwner) {
    ProjectFile& mStructureFile = loadOwner != nullptr ? *loadOwner : cDefProjectFileStructure;
    Options mNamelessHint;
    mNamelessHint.addOption("name", "");

    // Application configuration.
    definer.scope("ApplicationConfiguration", "Edit...", [this, loadOwner, &definer, &mStructureFile]() {
      definer.scope("FileStructure", "Edit...", [this, loadOwner, &definer, &mStructureFile]() {
        mStructureFile.define(definer, *this, false, loadOwner == nullptr);
      });
      definer.scope("launchConfigurations", "Edit...", [this, &definer, &mStructureFile]() {
        definer.scopeOwnedKeyedArray("launchConfigurations", "launchConfigurationAdd", cDefTestLaunchConfigurations, [](const std::unique_ptr<ProjectLaunchConfiguration>& launchConfiguration) -> ProjectLaunchConfiguration& {
          return *launchConfiguration;
        }, [this, &definer](IOwnedKeyedMember& member) {
          ProjectLaunchConfiguration& launchConfiguration = static_cast<ProjectLaunchConfiguration&>(member);
          definer.scope("launchConfiguration", launchConfiguration.getName(), [&launchConfiguration, &definer, this]() {
            launchConfiguration.define(definer, *this);
          }, [this, &launchConfiguration]() {
            Utils::removeElementUnique(cDefTestLaunchConfigurations, &launchConfiguration);
          });
        }, [this, &mStructureFile](const std::string& key) -> ProjectLaunchConfiguration& {
          return *cDefTestLaunchConfigurations.emplace_back(std::make_unique<ProjectLaunchConfiguration>(*this, mStructureFile, key));
        });
      });
      cDefActionOnStart.define(       definer, "onStart",        loadOwner);
      cDefActionOnCloseRequest.define(definer, "onCloseRequest", loadOwner);
      cDefInputHandler.define(        definer, "input",          loadOwner);
      cDefScreen.define(              definer, "screen",         loadOwner);
      cDefDefaultEditor.define(       definer, "editor",         loadOwner);
    }, nullptr, mNamelessHint);

    // Modules.
    definer.spacer(0.5f);
    definer.scopeModules("modules", "", cDefModules, [](const std::unique_ptr<Module>& module) {
      return module->getName();
    }, [](const std::unique_ptr<Module>& module) -> Module& {
      return *module;
    }, [&definer, this](Module& module) {
      definer.scopeModule(module, [this, &module]() {
        unloadModule(module.getName());
      });
      definer.spacer(0.5f);
    }, [this](const std::string& moduleName) -> Module& {
      return *getModule(moduleName);
    }, IComponentDefiner::HINT_NO_ADD);

    // Module chooser for loading new modules.
    if (!getUnusedModuleNames().empty()) {
      mNamelessHint.addOption(IComponentDefiner::HINT_KEY_TRANSIENT, "true");
      definer.propertyOptional("Module", cDefModuleChooser, "Load Module...", []() {
        Utils::renderIconAdd();
        return true;
      }, [this](const std::string& value) {
        loadModule(value);
      }, nullptr, mNamelessHint);
    }

    definer.finish();
  }

  void Project::definePreferences(IComponentDefiner& definer) {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      definer.scopeModulePreferences(*mModule);
    }
  }

  void Project::defineModulePreferences(IComponentDefiner& definer, const std::string& moduleName) {
    Module* mModule = getModule(moduleName);
    if (mModule != nullptr && mModule->hasPreferences()) {
      mModule->definePreferences(definer);
    }
  }

  void Project::loadPreferences() {
    std::unique_ptr<IComponentDefiner> mLoader = cApplication.createComponentLoader(*this);
    definePreferences(*mLoader);
  }

  void Project::savePreferences() {
    std::unique_ptr<IComponentDefiner> mSaver = cApplication.createComponentSaver(*this);
    definePreferences(*mSaver);
  }

  void Project::savePreferencesLater() {
    if (cSavePreferencesPending) {
      return;
    }
    cSavePreferencesPending = true;
    updateLater([this]() {
      cSavePreferencesPending = false;
      savePreferences();
    });
  }

  void Project::flushDeferredTasks() {
    updateTasks();
  }
  
  Module* Project::getModule(const std::string& name) {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      if (mModule->getName() == name) {
        return mModule.get();
      }
    }
    return loadModule(name);
  }

  void Project::reset() {
    if (cRuntimeUpdatingRuntime) {
      cRuntimeResetPostponed = true;
    } else {
      for (const std::unique_ptr<Module>& mModule : cDefModules) {
        mModule->reset();
      }
    }
  }
  
  void Project::reset(Options& options) {
    if (&cDefOptions != &options) {
      cDefOptions.assign(options);
    }
    reset();
    cPostponedActions.emplace_back(***cDefActionOnStart);
  }

  void Project::reset(const ProjectLaunchConfiguration* configuration) {
    cDefOptions.clear();
    configuration->getOptions(cDefOptions);
    reset(cDefOptions);
  }

  bool Project::input(sf::Event& event) {
    cProcessingInput = true;
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->input(event);
    }
    bool mProcessed = (**cDefInputHandler)->input(event);
    cProcessingInput = false;
    return mProcessed;
  }

  void Project::inputEditing(sf::Event& event) {
    cProcessingInput = true;
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->input(event);
    }
    cProcessingInput = false;
  }

  void Project::resetInput() {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->resetInput();
    }
    (**cDefInputHandler)->resetInput();
  }

  void Project::resetInputEditing() {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->resetInput();
    }
  }

  void Project::updateRuntime(unsigned int milliseconds) {
    cRuntimeUpdatingRuntime = true;
    for (IAction* mPostponedAction : cPostponedActions) {
      mPostponedAction->execute();
    }
    cPostponedActions.clear();
    
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->updateInputs(milliseconds);
    }
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->updateRuntime(milliseconds);
    }
    updateTasks();
    cRuntimeUpdatingRuntime = false;
  }

  void Project::updateTasks() {
    while (!cUpdateTasks.empty()) {
      cUpdateTasks.front()();
      cUpdateTasks.pop();
    }
  }

  void Project::updateRuntimeComplete() {
    if (cRuntimeResetPostponed) {
      cRuntimeResetPostponed = false;
      reset();
    }
  }

  void Project::render(float aspectRatio) {
    (**cDefScreen)->renderScreen(1.0f, aspectRatio);
  }

  void Project::requestQuit() {
    (*cDefActionOnCloseRequest)->execute();
  }

  void Project::updateEditing(unsigned int milliseconds) {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      mModule->updateEditing(milliseconds);
    }
    updateTasks();
  }

  void Project::save() {
    save(cDefProjectFileStructure);
  }

  void Project::save(const std::string& filename) {
    cDefProjectFileStructure.cFile.setPath(filename, true);
    save();
  }

  void Project::save(ProjectFile& file) {
    if (file.cFile.isSet() && file.isModifiable()) {
      std::unique_ptr<IComponentDefiner> mSaver = cApplication.createComponentSaver(*this, file);
      define(*mSaver, &file);
    }
  }
  
  bool Project::isUser() {
    return cDefProjectFileStructure.cFile.isUser();
  }

  IEditable* Project::getDefaultEditable() {
    return (*cDefDefaultEditor)->getTreeItemInfo().cID == "None" ? nullptr : ***cDefDefaultEditor;
  }

  IScreen* Project::getScreenProxy(IScreen* screen) {
    return cScreens.getProxy(screen);
  }

  Module* Project::loadModule(const std::string& moduleName) {
    Module* mModule = cDefModules.emplace_back(std::make_unique<Module>(moduleName, *this, &cLuaState)).get();
    mModule->publish();
    if (!cLoading && mModule->hasPreferences()) {
      std::unique_ptr<IComponentDefiner> mLoader = cApplication.createComponentLoader(*this);
      mLoader->scopeModulePreferences(*mModule);
    }
    return mModule;
  }

  void Project::unloadModule(const std::string& moduleName) {
    for (const std::unique_ptr<Module>& mModule : cDefModules) {
      if (mModule->getName() == moduleName) {
        cDefModules.erase(std::remove_if(cDefModules.begin(), cDefModules.end(), [moduleName](const std::unique_ptr<Module>& mModule) {
          return mModule->getName() == moduleName;
        }));
        break;
      }
    }
  }

  const std::vector<std::unique_ptr<Module>>& Project::getModules() const {
    return cDefModules;
  }
  
  std::vector<std::string> Project::getUnusedModuleNames() const {
    std::vector<std::string> mModuleFilenames = System::getFileList("./", true);
    std::vector<std::string> mModuleNames;
    for (std::string& mFilename : mModuleFilenames) {
      if (mFilename.substr(0, 10) == "IsoRealms-" && mFilename.substr(mFilename.length() - System::MODULE_EXTENSION.length()) == System::MODULE_EXTENSION) {
        std::string mModuleName = mFilename.substr(10, mFilename.length() - (10 + System::MODULE_EXTENSION.length()));
        bool mIsModuleLoaded = false;
        for (const std::unique_ptr<Module>& mModule : cDefModules) {
          if (mModule->getName() == mModuleName) {
            mIsModuleLoaded = true;
            break;
          }
        }
        if (!mIsModuleLoaded) {
          mModuleNames.emplace_back(mModuleName);
        }
      }
    }
    return mModuleNames;
  }

  bool Project::isLaunchConfigurationNameUsed(const std::string& name, ProjectLaunchConfiguration* configuration) const {
    for (const std::unique_ptr<ProjectLaunchConfiguration>& mLaunchConfiguration : cDefTestLaunchConfigurations) {
      if (configuration != mLaunchConfiguration.get() && mLaunchConfiguration->getName() == name) {
        return true;
      }
    }
    return false;
  }

  std::string Project::makeLaunchConfigurationName() const {
    std::string mDesiredName = "Launch Configuration";
    std::string mProposedName = mDesiredName;
    int mCount = 1;
    while (isLaunchConfigurationNameUsed(mProposedName, nullptr)) {
      mProposedName = mDesiredName + " " + Utils::toString(mCount++);
    }
    return mProposedName;
  }

  int Project::getLaunchConfigurationCount() const {
    return cDefTestLaunchConfigurations.size();
  }

  const ProjectLaunchConfiguration* Project::getLaunchConfiguration(int index) {
    return cDefTestLaunchConfigurations[index].get();
  }
  
  std::vector<std::string> Project::getWritableProjectFileNames() const {
    return cDefProjectFileStructure.getNames();
  }

  ProjectFile* Project::getProjectFile() {
    return &cDefProjectFileStructure;
  }
  
  ProjectFile* Project::getProjectFile(const std::string& id) {
    return cDefProjectFileStructure.getFile(id);
  }

  ProjectFile* Project::getProjectFileByPath(const std::string& path) {
    return cDefProjectFileStructure.getFileByPath(path);
  }

  Application& Project::getApplication() {
    return cApplication;
  }

  const Application& Project::getApplication() const {
    return cApplication;
  }

  LuaState& Project::getLuaState() {
    return cLuaState;
  }
  
  void Project::init(std::function<void()> initialiser) {
    // std::cout << "ADDING INIT " << cInitialisers.size() << std::endl;
//     if (cInitialisers.size() == 241) {
//       std::cout << "DEBUG!" << std::endl;
//     }

    if (cComponentsLoaded) {
      throw ArgumentException("ERROR: Project::init: Component initialisation is not allowed at this stage");
    }
    cInitialisers.push_back(initialiser);
  }
  
  // TODO: Rename this!  It's only used for rendering to texture tasks, so should be done during rendering phase.
  void Project::updateLater(std::function<void()> task) {
    cUpdateTasks.push(task);
  }
  
  std::string Project::getProjectPathPrefix(bool user) {
    return user ? (System::USER_DATA_DIRECTORY + (cDefProjectFileStructure.cFile.isUser() ? "" : "/Program/"))
                : (""                                                                            );
  }

  std::filesystem::file_time_type Project::getLastWriteTime() {
    std::string mPath = cDefProjectFileStructure.cFile.getPath();
    return std::filesystem::last_write_time(mPath);
  }

  void Project::makeUserDataDirectory(const std::string& path) {
    System::makeUserDataDirectory(getUserDataPath() + "/" + path);
  }

  void Project::renameUserDataDirectory(const std::string& path, const std::string& oldName, const std::string& newName) {
    System::renameUserDataDirectory(getUserDataPath() + "/" + path + "/" + oldName, getUserDataPath() + "/" + path + "/" + newName);
  }
  
  void Project::addScreenListener(IScreenListener* listener) {
    cScreens.addScreenListener(listener);
  }

  void Project::removeScreenListener(IScreenListener* listener) {
    cScreens.removeScreenListener(listener);
  }

  bool Project::isLoading() const {
    return cLoading;
  }

  bool Project::areComponentsLoaded() const {
    return cComponentsLoaded;
  }
  
  void Project::execute(IAction& action) {
    if (cProcessingInput || cLoading) {
      cPostponedActions.emplace_back(&action);
    } else {
      action.execute();
    }
  }

  IEventBindings* Project::getEventBindings() const {
    return cLuaState.getCurrentEventBindings();
  }

  void Project::setEventBindings(IEventBindings* eventBindings) {
    cLuaState.setCurrentEventBindings(eventBindings);
  }

  IBoolean* Project::createLiteralBoolean(IResourceUser<IBoolean>* user, IComponentData& owner, bool value) {
    return cBooleans.literal(user, owner, value);
  }
  
  IColour* Project::createLiteralColour(IResourceUser<IColour>* user, IComponentData& owner, float red, float green, float blue, float alpha, IStateListener* listener) {
    return cColours.literal(user, owner, red, green, blue, alpha, listener);
  }
  
  IFloat* Project::createLiteralFloat(IResourceUser<IFloat>* user, IComponentData& owner, float value) {
    return cFloats.literal(user, owner, value);
  }
  
  IInteger* Project::createLiteralInteger(IResourceUser<IInteger>* user, IComponentData& owner, int value) {
    return cIntegers.literal(user, owner, value);
  }
  
  IString* Project::createLiteralString(IResourceUser<IString>* user, IComponentData& owner, const std::string& value) {
    return cStrings.literal(user, owner, value);
  }
  
  IVertex*  Project::createLiteralVertex(IResourceUser<IVertex>* user, IComponentData& owner, float x, float y, float z) {
    return cVertices.literal(user, owner, x, y, z);
  }

  void Project::finish(bool finishedByQuitRequest) {
    cFunctionNotifyComplete(finishedByQuitRequest);
  }

  std::string Project::getUserDataPath() {
    std::string mDataPath = cDefProjectFileStructure.cFile.getRelativePath();
    mDataPath = mDataPath.substr(0, mDataPath.find_last_of('.'));
    return (cDefProjectFileStructure.cFile.isUser() ? "" : "Program/") + mDataPath;
  }

  std::string Project::getDataPath(bool user) {
    std::string mDataPath = cDefProjectFileStructure.cFile.getRelativePath();
    mDataPath = mDataPath.substr(0, mDataPath.find_last_of('.'));
    return getProjectPathPrefix(user) + mDataPath;
  }

  std::string Project::getComponentID() const {
    return ""; // TODO: Implement this.
  }

  std::string Project::getComponentName() const {
    return ""; // TODO: Implement this.
  }

  std::string Project::getPath(const std::string& file, bool user) const {
    return ""; // TODO: Implement this.
  }

  void Project::makeUserDataDirectory() {
    System::makeUserDataDirectory(getUserDataPath());
  }

  bool Project::isIncluded() const {
    return false; // TODO: Implement this.
  }

  bool Project::isReadOnly() const {
    return false;
  }
  
  void Project::setOwner(ProjectFile* owner) {
    // Should never be called.
  }

  Project& Project::getProject() {
    return *this;
  }
  
  const Project& Project::getProject() const {
    return *this;
  }

  Project& Project::getResourceManager() {
    return *this;
  }

  IActionContext& Project::getDummyActionContext() {
    return *this;
  }

  void Project::republish() {
    // Nothing to do.
  }

  IComponentData& Project::getComponentData() {
    return *this;
  }

  IEventBindings* Project::getBindingRegistry() {
    return nullptr;
  }

  Project::QuitAction::QuitAction(Project& parent) :
            cParent(parent) {
  }

  void Project::QuitAction::execute() {
    cParent.finish(true);
  }
}
