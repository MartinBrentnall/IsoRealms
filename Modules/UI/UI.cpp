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

#include "UI.h"

#include "Layout/Editor/LayoutEditor.h"

namespace IsoRealms::UI {
  UI::UI(Project& project, IComponentTypeRegistry& registry):
                    cProject(project),
                    cModule(registry),
                    cComponentData(static_cast<IComponentData&>(static_cast<Module&>(registry))),
                    cLayoutEditorDigitalInputsByName({
                      {"PanView",           &cPanView},
                      {"CycleSelection",    &cCycleSelection},
                      {"DrawComponent",     &cDrawComponentModifier},
                      {"ConfigureTool",     &cConfigureTool},
                      {"NextTool",          &cNextTool},
                      {"PreviousTool",      &cPreviousTool},
                      {"PreviousComponent", &cPreviousComponent},
                      {"NextComponent",     &cNextComponent},
                      {"UseTool",           &cUseTool},
                      {"ToolMode",          &cToolMode},
                      {"Exit",              &cExit},
                    }),
                    cPanView(             cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cCycleSelection(      cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cDrawComponentModifier(cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cConfigureTool(       cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNextTool(            cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cPreviousTool(        cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cPreviousComponent(   cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNextComponent(       cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cUseTool(             cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cToolMode(            cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cExit(                cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cLayoutLocations(registry),
                    cLayoutOffsets(registry),
                    cMenuItems(registry),
                    cComponentTypeLayout(*this),
                    cComponentTypeMenu(*this),
                    cComponentTypePrompt(*this),
                    cComponentTypeScreenFader(*this),
                    cComponentTypeThrobber(*this),
                    cComponentTypeVirtualKeyboard(*this) {
    registry.add(&cComponentTypeLayout,          "Layout");
    registry.add(&cComponentTypeMenu,            "Menu");
    registry.add(&cComponentTypePrompt,          "Prompt");
    registry.add(&cComponentTypeScreenFader,     "ScreenFader");
    registry.add(&cComponentTypeThrobber,        "Throbber");
    registry.add(&cComponentTypeVirtualKeyboard, "VirtualKeyboard");

    cPanView.addDefaultBinding(KeyboardKey::createDigitalInput(cPanView, "LeftControl"));
    cPanView.addDefaultBinding(KeyboardKey::createDigitalInput(cPanView, "RightControl"));
    cCycleSelection.addDefaultBinding(KeyboardKey::createDigitalInput(cCycleSelection, "LeftAlt"));
    cCycleSelection.addDefaultBinding(KeyboardKey::createDigitalInput(cCycleSelection, "RightAlt"));
    cDrawComponentModifier.addDefaultBinding(KeyboardKey::createDigitalInput(cDrawComponentModifier, "LeftShift"));
    cDrawComponentModifier.addDefaultBinding(KeyboardKey::createDigitalInput(cDrawComponentModifier, "RightShift"));
    cPreviousTool.addDefaultBinding(KeyboardKey::createDigitalInput(cPreviousTool, "F1"));
    cPreviousTool.addDefaultBinding(GameControllerHat::createDigitalInput(cPreviousTool, "Left"));
    cNextTool.addDefaultBinding(KeyboardKey::createDigitalInput(cNextTool, "F2"));
    cNextTool.addDefaultBinding(GameControllerHat::createDigitalInput(cNextTool, "Right"));
    cConfigureTool.addDefaultBinding(KeyboardKey::createDigitalInput(cConfigureTool, "F3"));
    cPreviousComponent.addDefaultBinding(GameControllerButton::createDigitalInput(cPreviousComponent, 4));
    cNextComponent.addDefaultBinding(GameControllerButton::createDigitalInput(cNextComponent, 5));
    cUseTool.addDefaultBinding(GameControllerButton::createDigitalInput(cUseTool, 0));
    cToolMode.addDefaultBinding(GameControllerButton::createDigitalInput(cToolMode, 1));
    cExit.addDefaultBinding(KeyboardKey::createDigitalInput(cExit, "Escape"));
    cExit.addDefaultBinding(GameControllerButton::createDigitalInput(cExit, 9));

    for (const std::pair<const std::string, DigitalControl*>& mPair : cLayoutEditorDigitalInputsByName) {
      mPair.second->initRuntimeFromDefaults();
    }
  }

  UI& UI::getResourceManager() {
    return *this;
  }

  Project& UI::getProject() const {
    return cProject;
  }

  bool UI::isReadOnly() const {
    return false;
  } // TODO: Probably shouldn't be here.

  void UI::setOwner(ProjectFile* owner) {
  } // TODO: Probably shouldn't be here.

  void UI::bindLayoutEditorInputs(LayoutEditor& editor) {
    for (const std::pair<const std::string, DigitalControl*>& mPair : cLayoutEditorDigitalInputsByName) {
      editor.setDigitalInput(mPair.first, mPair.second);
    }
  }

  bool UI::hasPreferences() const {
    return true;
  }

  void UI::resetLayoutEditorControlBindingsToDefaults() {
    for (const std::pair<const std::string, DigitalControl*>& mPair : cLayoutEditorDigitalInputsByName) {
      mPair.second->initRuntimeFromDefaults();
    }
    cProject.savePreferencesLater();
  }

  void UI::definePreferences(IComponentDefiner& definer) {
    definer.scope("", "", [this, &definer]() {
      for (const std::pair<const std::string, DigitalControl*>& mPair : cLayoutEditorDigitalInputsByName) {
        // Exit is not configurable because it could prevent leaving the Layout Editor if misconfigured.
        if (mPair.second == &cExit) {
          continue;
        }
        DigitalControl* mControl = mPair.second;
        const std::string mInputsLabel = mControl->getInputsString();
        Options mControlHint;
        mControlHint.addOption(IComponentDefiner::HINT_KEY_NESTED, "true");
        mControlHint.addOption("value", mInputsLabel);
        definer.scope(mPair.first, mInputsLabel, [mControl, &definer]() {
          mControl->define(definer);
        }, nullptr, mControlHint);
      }

      definer.spacer(0.5f);
      const std::string mResetLabel = "Reset Controls to Defaults";
      Options mResetHint;
      mResetHint.addOption("name", "");
      mResetHint.addOption("value", mResetLabel);
      definer.propertyAdd("resetLayoutEditorControls", mResetLabel, [this, &definer]() {
        definer.confirmUserAction(
          "Reset all layout editor control bindings to their defaults?",
          [this, &definer]() {
            resetLayoutEditorControlBindingsToDefaults();
            definer.refreshPropertyUI();
          },
          nullptr);
      }, mResetHint);
    }, nullptr, IComponentDefiner::resourceMetadataHint(cComponentData.getComponentID(), "LayoutEditorInputs") + IComponentDefiner::HINT_INLINE);
  }

  void UI::publish(ResourcePublisher& publisher) {
    publisher.publishProvider(&cProviderScreenGradient, SCREEN_GRADIENT, "A Rectangle Gradient");
    publisher.publishProvider(&cProviderScreenModel,    SCREEN_MODEL,    "A 3D Model");
    publisher.publishProvider(&cProviderScreenPanel,    SCREEN_PANEL,    "A Rounded Rectangle");
    publisher.publishProvider(&cProviderScreenText,     SCREEN_TEXT,     "A Text Label or Value");
    publisher.publishProvider(&cProviderStringTime,     STRING_TIME,     "A Time Value");
  }

  void UI::input(sf::Event& event) {
    for (std::pair<std::string, DigitalControl*> mPair : cLayoutEditorDigitalInputsByName) {
      mPair.second->input(event);
    }
  }

  void UI::resetInput() {
    for (std::pair<std::string, DigitalControl*> mPair : cLayoutEditorDigitalInputsByName) {
      mPair.second->resetInput();
    }
  }
  
  void UI::updateInputs(unsigned int milliseconds) {
    // Nothing to do.
  }
  
  void UI::updateRuntime(unsigned int milliseconds) {
    updateRuntime2(cComponentTypeMenu,            milliseconds);
    updateRuntime2(cComponentTypeThrobber,        milliseconds);
    updateRuntime2(cComponentTypeVirtualKeyboard, milliseconds);
    for (std::unique_ptr<ScreenModel>& mScreenModel : cProviderScreenModel) {
      mScreenModel->updateRuntime(milliseconds);
    }
  }
  
  void UI::updateEditing(unsigned int milliseconds) {
    updateEditing2(cComponentTypeLayout, milliseconds);
    for (std::unique_ptr<ScreenModel>& mScreenModel : cProviderScreenModel) {
      mScreenModel->updateEditing(milliseconds);
    }
  }
  
  void UI::reset() {
    reset2(cComponentTypeLayout);
    reset2(cComponentTypeMenu);
    reset2(cComponentTypePrompt);
    reset2(cComponentTypeVirtualKeyboard);
  }  
  
  std::mutex cModuleInstantiationMutex;
  std::vector<std::unique_ptr<UI>> ModuleInstances;
}
 
#ifdef __linux__
extern "C" IsoRealms::IModuleHandle* create(IsoRealms::Project* project, IsoRealms::IComponentTypeRegistry* registry) {
#elif _WIN32
extern "C" IsoRealms::IModuleHandle* __declspec(dllexport) __stdcall create(IsoRealms::Project * project, IsoRealms::IComponentTypeRegistry * registry) {
#endif
  std::unique_ptr<IsoRealms::UI::UI> mModule = std::make_unique<IsoRealms::UI::UI>(*project, *registry);
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::UI::cModuleInstantiationMutex);
    return IsoRealms::UI::ModuleInstances.emplace_back(std::move(mModule)).get();
  }
}

#ifdef __linux__
extern "C" void destroy(IsoRealms::IModuleHandle* module) {
#elif _WIN32
extern "C" void __declspec(dllexport) __stdcall destroy(IsoRealms::IModuleHandle* module) {
#endif
  std::unique_ptr<IsoRealms::UI::UI> mModule;
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::UI::cModuleInstantiationMutex);
    mModule = IsoRealms::Utils::removeElementUnique(IsoRealms::UI::ModuleInstances, module);
  }
}