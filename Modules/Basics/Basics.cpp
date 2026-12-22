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
#include "Basics.h"

#include "Sequence/Editor/SequenceEditor.h"

namespace IsoRealms::Basics {
  float Basics::cSoundVolume = 1.0f;
  float Basics::cMusicVolume = 1.0f;

  Basics::Basics(IsoRealms::Project& project, IComponentTypeRegistry& registry):
                    cProject(project),
                    cModule(registry),
                    cComponentData(static_cast<IComponentData&>(static_cast<Module&>(registry))),
                    cSequenceEditorDigitalInputsByName({
                      {"PreviousTrack",    &cPreviousTrack},
                      {"NextTrack",        &cNextTrack},
                      {"PreviousTime",     &cPreviousTime},
                      {"NextTime",         &cNextTime},
                      {"NavigateBackward", &cNavigateBackward},
                      {"NavigateForward",  &cNavigateForward},
                      {"ZoomIn",           &cZoomIn},
                      {"ZoomOut",          &cZoomOut},
                      {"UseTool",          &cUseTool},
                      {"ToolMode",         &cToolMode},
                      {"StartPreview",     &cStartPreview},
                      {"StopPreview",      &cStopPreview},
                      {"MoveMode",         &cMoveMode},
                      {"MoveAllMode",      &cMoveAllMode},
                      {"Delete",           &cDelete},
                      {"ConfigureTool",    &cConfigureTool},
                      {"Exit",             &cExit},
                    }),
                    cPreviousTrack(   cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNextTrack(       cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cPreviousTime(    cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNextTime(        cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNavigateBackward(cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cNavigateForward( cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cZoomIn(          cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cZoomOut(         cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cUseTool(         cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cToolMode(        cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cStartPreview(    cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cStopPreview(     cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cMoveMode(        cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cMoveAllMode(     cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cDelete(          cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cConfigureTool(   cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cExit(            cComponentData, nullptr, [this]() {cProject.savePreferencesLater();}),
                    cActionScript(*this),
                    cSequenceTracks(registry),
                    cComponentTypeAnalogueControl(*this),
                    cComponentTypeBooleanTrigger(*this),
                    cComponentTypeDigitalControl(*this),
                    cComponentTypeFileFont(*this),
                    cComponentTypeFileSound(*this),
                    cComponentTypeFileTexture(*this),
                    cComponentTypeFunction(*this),
                    cComponentTypeInputGroup(*this),
                    cComponentTypeInputSwitch(*this),
                    cComponentTypeInterruptHandler(*this),
                    cComponentTypeProject(*this),
                    cComponentTypeProjectConfigurer(*this),
                    cComponentTypeSequence(*this),
                    cComponentTypeSimpleBoolean(*this),
                    cComponentTypeSimpleColour(*this),
                    cComponentTypeSimpleFloat(*this),
                    cComponentTypeSimpleInteger(*this),
                    cComponentTypeSimpleString(*this),
                    cComponentTypeSimpleVertex(*this),
                    cComponentTypeSprite(*this),
                    cLuaBinding(project.getLuaState(), this) {
    registry.add(&cComponentTypeAnalogueControl,   "AnalogueControl");
    registry.add(&cComponentTypeBooleanTrigger,    "BooleanTrigger");
    registry.add(&cComponentTypeDigitalControl,    "DigitalControl");
    registry.add(&cComponentTypeFileFont,          "Font");
    registry.add(&cComponentTypeFileSound,         "Sound");
    registry.add(&cComponentTypeFileTexture,       "Texture");
    registry.add(&cComponentTypeFunction,          "Function");
    registry.add(&cComponentTypeInputGroup,        "InputGroup");
    registry.add(&cComponentTypeInputSwitch,       "InputSwitch");
    registry.add(&cComponentTypeInterruptHandler,  "InterruptHandler");
    registry.add(&cComponentTypeProject,           "Project");
    registry.add(&cComponentTypeProjectConfigurer, "ProjectConfigurer");
    registry.add(&cComponentTypeSequence,          "Sequence");
    registry.add(&cComponentTypeSimpleBoolean,     "Boolean");
    registry.add(&cComponentTypeSimpleColour,      "Colour");
    registry.add(&cComponentTypeSimpleFloat,       "Float");
    registry.add(&cComponentTypeSimpleInteger,     "Integer");
    registry.add(&cComponentTypeSimpleString,      "String");
    registry.add(&cComponentTypeSimpleVertex,      "Vertex");
    registry.add(&cComponentTypeSprite,            "Sprite");

    cPreviousTrack.addDefaultBinding(   GameControllerHat::createDigitalInput(cPreviousTrack, "Up"));
    cPreviousTrack.addDefaultBinding(   KeyboardKey::createDigitalInput(cPreviousTrack, "ArrowUp"));
    cNextTrack.addDefaultBinding(       GameControllerHat::createDigitalInput(cNextTrack,     "Down"));
    cNextTrack.addDefaultBinding(       KeyboardKey::createDigitalInput(cNextTrack, "ArrowDown"));
    cPreviousTime.addDefaultBinding(    GameControllerHat::createDigitalInput(cPreviousTime,  "Left"));
    cPreviousTime.addDefaultBinding(    KeyboardKey::createDigitalInput(cPreviousTime, "ArrowLeft"));
    cNextTime.addDefaultBinding(        GameControllerHat::createDigitalInput(cNextTime,      "Right"));
    cNextTime.addDefaultBinding(        KeyboardKey::createDigitalInput(cNextTime, "ArrowRight"));
    cNavigateBackward.addDefaultBinding(KeyboardKey::createDigitalInput(cNavigateBackward, "1"));
    cNavigateForward.addDefaultBinding( KeyboardKey::createDigitalInput(cNavigateForward,  "2"));
    cZoomIn.addDefaultBinding(          KeyboardKey::createDigitalInput(cZoomIn,           "A"));
    cZoomOut.addDefaultBinding(         KeyboardKey::createDigitalInput(cZoomOut,          "M"));
    cUseTool.addDefaultBinding(         GameControllerButton::createDigitalInput(cUseTool,      0));
    cUseTool.addDefaultBinding(         KeyboardKey::createDigitalInput(cUseTool, "Space"));
    cToolMode.addDefaultBinding(        GameControllerButton::createDigitalInput(cToolMode,     1));
    cToolMode.addDefaultBinding(        KeyboardKey::createDigitalInput(cToolMode, "Tab"));
    cStartPreview.addDefaultBinding(    GameControllerButton::createDigitalInput(cStartPreview, 2));
    cStartPreview.addDefaultBinding(    KeyboardKey::createDigitalInput(cStartPreview, "F9"));
    cStopPreview.addDefaultBinding(     GameControllerButton::createDigitalInput(cStopPreview,  3));
    cStopPreview.addDefaultBinding(     KeyboardKey::createDigitalInput(cStopPreview, "F10"));
    cMoveMode.addDefaultBinding(        GameControllerButton::createDigitalInput(cMoveMode,     4));
    cMoveMode.addDefaultBinding(        KeyboardKey::createDigitalInput(cMoveMode, "LeftShift"));
    cMoveAllMode.addDefaultBinding(     GameControllerButton::createDigitalInput(cMoveAllMode,  5));
    cMoveAllMode.addDefaultBinding(     KeyboardKey::createDigitalInput(cMoveAllMode, "RightShift"));
    cDelete.addDefaultBinding(          GameControllerButton::createDigitalInput(cDelete,       6));
    cDelete.addDefaultBinding(          KeyboardKey::createDigitalInput(cDelete, "Delete"));
    cConfigureTool.addDefaultBinding(   KeyboardKey::createDigitalInput(cConfigureTool, "F1"));
    cExit.addDefaultBinding(            KeyboardKey::createDigitalInput(cExit,         "Escape"));
    cExit.addDefaultBinding(            GameControllerButton::createDigitalInput(cExit,         9));

    for (const std::pair<const std::string, DigitalControl*>& mPair : cSequenceEditorDigitalInputsByName) {
      mPair.second->initRuntimeFromDefaults();
    }
  }

  void Basics::bindSequenceEditorInputs(SequenceEditor& editor) {
    for (const std::pair<const std::string, DigitalControl*>& mPair : cSequenceEditorDigitalInputsByName) {
      editor.setDigitalInput(mPair.first, mPair.second);
    }
  }

  bool Basics::hasPreferences() const {
    return true;
  }

  void Basics::resetSequenceEditorControlBindingsToDefaults() {
    for (const std::pair<const std::string, DigitalControl*>& mPair : cSequenceEditorDigitalInputsByName) {
      mPair.second->initRuntimeFromDefaults();
    }
    cProject.savePreferencesLater();
  }

  void Basics::definePreferences(IComponentDefiner& definer) {
    definer.scope("", "", [this, &definer]() {
      for (const std::pair<const std::string, DigitalControl*>& mPair : cSequenceEditorDigitalInputsByName) {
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
      definer.propertyAdd("resetSequenceEditorControls", mResetLabel, [this, &definer]() {
        definer.confirmUserAction(
          "Reset all sequence editor control bindings to their defaults?",
          [this, &definer]() {
            resetSequenceEditorControlBindingsToDefaults();
            definer.refreshPropertyUI();
          },
          nullptr);
      }, mResetHint);
    }, nullptr, IComponentDefiner::resourceMetadataHint(cComponentData.getComponentID(), "SequenceEditorInputs") + IComponentDefiner::HINT_INLINE);
  }

  void Basics::input(sf::Event& event) {
    for (std::pair<std::string, DigitalControl*> mPair : cSequenceEditorDigitalInputsByName) {
      mPair.second->input(event);
    }
  }

  void Basics::resetInput() {
    for (std::pair<std::string, DigitalControl*> mPair : cSequenceEditorDigitalInputsByName) {
      mPair.second->resetInput();
    }
  }

  void Basics::publish(ResourcePublisher& publisher) {
    publisher.publishProvider(&cActionScript, "Script",   "Run a Script");
    publisher.publish<IBinding>(&cLuaBinding, "",         "Modules/Basics");
    publisher.publishProvider(&cDigitalToAnalogueMapping, "DigitalToAnalogue", "Digital to Analogue Mapping");
  }
  
  void Basics::refreshResourceRegistration(Sequence& sequence) {
    cComponentTypeSequence.refreshResourceRegistration(sequence);
  }

  void Basics::updateInputs(unsigned int milliseconds) {
    // Nothing to do.
  }
  
  void Basics::updateRuntime(unsigned int milliseconds) {
    updateRuntime2(cComponentTypeProject,           milliseconds);
    updateRuntime2(cComponentTypeProjectConfigurer, milliseconds);
    updateRuntime2(cComponentTypeSequence,          milliseconds);
  }
  
  void Basics::updateEditing(unsigned int milliseconds) {
    updateEditing2(cComponentTypeSequence, milliseconds);
  }
  
  void Basics::reset() {
    reset2(cComponentTypeDigitalControl);
    reset2(cComponentTypeInputSwitch);
    reset2(cComponentTypeProject);
    reset2(cComponentTypeSequence);
    reset2(cComponentTypeSimpleBoolean);
    reset2(cComponentTypeSimpleColour);
    reset2(cComponentTypeSimpleFloat);
    reset2(cComponentTypeSimpleInteger);
    reset2(cComponentTypeSimpleString);
    reset2(cComponentTypeSimpleVertex);
  }  
  
  IsoRealms::Project& Basics::getProject() const {
    return cProject;
  }

  unsigned int Basics::getAvailableFunctionID() const {
    unsigned int mAvailableID = 0;
    bool mAvailableIDChanged = true;
    while (mAvailableIDChanged) {
      mAvailableIDChanged = false;

      // Check if the function ID is in use by a user function.
      for (Function* mFunction : cComponentTypeFunction) {
        if (mFunction->getID() == mAvailableID) {
          mAvailableID++;
          mAvailableIDChanged = true;
        }
      }
    
      // Check if the function ID is in use by a script action.
      unsigned int mNewAvailableID = cActionScript.getNextAvailableFunctionID(mAvailableID);
      if (mNewAvailableID != mAvailableID) {
        mAvailableID = mNewAvailableID;
        mAvailableIDChanged = true;
      }
    }
    return mAvailableID;
  }

  float Basics::getSoundVolume() {
    return cSoundVolume;
  }

  void Basics::setSoundVolume(float volume) {
    cSoundVolume = std::clamp(volume, 0.0f, 1.0f);

    // TODO: If multiple projects are loaded, this will only affect the current one.
    for (FileSound* mFileSound : cComponentTypeFileSound) {
      mFileSound->setVolume(cSoundVolume);
    }
  }

  float Basics::getMusicVolume() {
    return cMusicVolume;
  }

  void Basics::setMusicVolume(float volume) {
    cMusicVolume = std::clamp(volume, 0.0f, 1.0f);
  }

  std::mutex cModuleInstantiationMutex;
  std::vector<std::unique_ptr<Basics>> ModuleInstances;
}

#ifdef __linux__
extern "C" IsoRealms::IModuleHandle* create(IsoRealms::Project* project, IsoRealms::IComponentTypeRegistry* registry) {
#elif _WIN32
extern "C" IsoRealms::IModuleHandle* __declspec(dllexport) __stdcall create(IsoRealms::Project * project, IsoRealms::IComponentTypeRegistry * registry) {
#endif
  std::unique_ptr<IsoRealms::Basics::Basics> mModule = std::make_unique<IsoRealms::Basics::Basics>(*project, *registry);
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::Basics::cModuleInstantiationMutex);
    return IsoRealms::Basics::ModuleInstances.emplace_back(std::move(mModule)).get();
  }
}

#ifdef __linux__
extern "C" void destroy(IsoRealms::IModuleHandle* module) {
#elif _WIN32
extern "C" void __declspec(dllexport) __stdcall destroy(IsoRealms::IModuleHandle* module) {
#endif
  std::unique_ptr<IsoRealms::Basics::Basics> mModule;
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::Basics::cModuleInstantiationMutex);
    mModule = IsoRealms::Utils::removeElementUnique(IsoRealms::Basics::ModuleInstances, module);
  }
}
