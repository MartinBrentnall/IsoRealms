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
#include "Equilibria.h"

#include "IsoRealms/Project/Module.h"
#include "World/Editor/WorldEditor.h"

namespace IsoRealms::Equilibria {
  Equilibria::Equilibria(Project& project, IComponentTypeRegistry& registry) :
            cProject(project),
            cModule(registry),
            cComponentData(static_cast<IComponentData&>(static_cast<Module&>(registry))),
            cWorldEditorDigitalInputsByName({
              {"MoveCursorBackward", &cActiveDown},
              {"MoveCursorDown",     &cActiveLower},
              {"MoveCursorFaster",   &cActiveFast},
              {"MoveCursorForward",  &cActiveUp},
              {"MoveCursorLeft",     &cActiveLeft},
              {"MoveCursorRight",    &cActiveRight},
              {"MoveCursorSlower",   &cActiveSlow},
              {"MoveCursorUp",       &cActiveHigher},
              {"MoveView",           &cZoomingView},
              {"RotateView",         &cRotatingView},
              {"Cancel",             &cCancel},
              {"ConfigureTool",      &cConfigureTool},
              {"NextTheme",          &cNextTheme},
              {"NextTool",           &cNextTool},
              {"PreviousTheme",      &cPreviousTheme},
              {"PreviousTool",       &cPreviousTool},
              {"ToolMode",           &cToolMode},
              {"UseTool",            &cUseTool},
              {"Exit",               &cExit},
            }),
            cActiveLeft(   cComponentData),
            cActiveRight(  cComponentData),
            cActiveUp(     cComponentData),
            cActiveDown(   cComponentData),
            cActiveHigher( cComponentData),
            cActiveLower(  cComponentData),
            cActiveSlow(   cComponentData),
            cActiveFast(   cComponentData),
            cRotatingView( cComponentData),
            cZoomingView(  cComponentData),
            cCancel(       cComponentData),
            cConfigureTool(cComponentData),
            cNextTheme(    cComponentData),
            cNextTool(     cComponentData),
            cPreviousTheme(cComponentData),
            cPreviousTool( cComponentData),
            cToolMode(     cComponentData),
            cUseTool(      cComponentData),
            cExit(         cComponentData),
            cToolDelete(),
            cToolProperties(),
            cToolCopyZone(ZoneTool::Type::COPY),
            cToolMoveZone(ZoneTool::Type::MOVE),
            cToolDeleteZone(ZoneTool::Type::DELETE),
            cCameras(registry),
            cSurfacePatterns(registry),
            cWallPatterns(registry),
            cZoneObjectTypeTraits(registry),
            cZoneViewTypes(registry),
            cComponentAlien(*this),
            cComponentBoundaryHandler(*this),
            cComponentCollisionHandler(*this),
            cComponentLift(*this),
            cComponentModelCycler(*this),
            cComponentPickUp(*this),
            cComponentPlayer(*this),
            cComponentTerrain(*this),
            cComponentTerrainState(*this),
            cComponentThemeSet(*this),
            cComponentWorld(*this),
            cComponentWorldView(*this),
            cComponentZone(*this),
            cComponentZoneObject(*this),
            cRuntimeParameterPlayer(project.getLuaState(), nullptr, nullptr, true),
            cRuntimeParameterWall(  project.getLuaState(), nullptr, nullptr, true),
            cRuntimeParameterZone1( project.getLuaState(), nullptr, nullptr, true),
            cRuntimeParameterZone2( project.getLuaState(), nullptr, nullptr, true),
            cLuaBinding(project.getLuaState(), this) {
    registry.add(&cComponentAlien,            "Alien");
    registry.add(&cComponentBoundaryHandler,  "BoundaryHandler");
    registry.add(&cComponentCollisionHandler, "CollisionHandler");
    registry.add(&cComponentLift,             "Lift");
    registry.add(&cComponentModelCycler,      "ModelCycler");
    registry.add(&cComponentPickUp,           "PickUp");
    registry.add(&cComponentPlayer,           "Player");
    registry.add(&cComponentTerrain,          "Terrain");
    registry.add(&cComponentTerrainState,     "TerrainState");
    registry.add(&cComponentThemeSet,         "ThemeSet");
    registry.add(&cComponentWorld,            "World");
    registry.add(&cComponentWorldView,        "WorldView");
    registry.add(&cComponentZone,             "Zone");
    registry.add(&cComponentZoneObject,       "ZoneObject");

    cCancel.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "Escape"));
    cCancel.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 1));
    cConfigureTool.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "F3"));
    cConfigureTool.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 2));
    cActiveDown.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "ArrowDown"));
    cActiveLower.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "PageDown"));
    cActiveLower.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 4));
    cActiveFast.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "LeftControl"));
    cActiveUp.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "ArrowUp"));
    cActiveLeft.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "ArrowLeft"));
    cActiveRight.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "ArrowRight"));
    cActiveSlow.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "LeftShift"));
    cActiveHigher.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "PageUp"));
    cActiveHigher.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 5));
    cZoomingView.addDefaultBinding(MouseButton::createDigitalInput(cComponentData, "Right"));
    cNextTheme.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "End"));
    cNextTheme.addDefaultBinding(GameControllerHat::createDigitalInput(cComponentData, "Up"));
    cNextTool.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "F2"));
    cNextTool.addDefaultBinding(GameControllerHat::createDigitalInput(cComponentData, "Right"));
    cPreviousTheme.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "Home"));
    cPreviousTheme.addDefaultBinding(GameControllerHat::createDigitalInput(cComponentData, "Down"));
    cPreviousTool.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "F1"));
    cPreviousTool.addDefaultBinding(GameControllerHat::createDigitalInput(cComponentData, "Left"));
    cRotatingView.addDefaultBinding(MouseButton::createDigitalInput(cComponentData, "Left"));
    cToolMode.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "Tab"));
    cToolMode.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 3));
    cUseTool.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "Space"));
    cUseTool.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 0));
    cExit.addDefaultBinding(KeyboardKey::createDigitalInput(cComponentData, "Escape"));
    cExit.addDefaultBinding(GameControllerButton::createDigitalInput(cComponentData, 9));
  }
  
  void Equilibria::init(std::function<void()> initialiser) {
    cProject.init(initialiser);
  }
  
  Project& Equilibria::getProject() const {
    return cProject;
  }

  Equilibria& Equilibria::getResourceManager() {
    return *this;
  }

  bool Equilibria::isReadOnly() const {
    return false;
  } // TODO: Probably shouldn't be here.

  void Equilibria::setOwner(ProjectFile* owner) {
  } // TODO: Probably shouldn't be here.

  std::string Equilibria::getComponentID() const {
    return ""; // TODO: Implement this.
  }

  std::string Equilibria::getComponentName() const {
    return ""; // TODO: Implement this.
  }

  void Equilibria::removeAll(AlienType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(LiftType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(PickUpType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(PlayerType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(TerrainType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(ZoneType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }
  
  void Equilibria::removeAll(ZoneObjectType* type) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeAll(type);
    }
  }

//   void Equilibria::remove(IResourceProvider<IBoundaryType>*        provider) {cBoundaryTypes.remove(       provider);}
//   void Equilibria::remove(IResourceProvider<ICamera>*              provider) {cCameras.remove(             provider);}
//   void Equilibria::remove(IResourceProvider<IPhysicalObjectType>*  provider) {cPhysicalObjectTypes.remove( provider);}
//   void Equilibria::remove(IResourceProvider<ISurfacePattern>*      provider) {cSurfacePatterns.remove(     provider);}
//   void Equilibria::remove(IResourceProvider<IWallPattern>*         provider) {cWallPatterns.remove(        provider);}
//   void Equilibria::remove(IResourceProvider<IWorldEditorTool>*     provider) {cWorldEditorTools.remove(    provider);}
//   void Equilibria::remove(IResourceProvider<IZoneObjectTypeTrait>* provider) {cZoneObjectTypeTraits.remove(provider);}
//   void Equilibria::remove(IResourceProvider<IZoneViewType>*        provider) {cZoneViewTypes.remove(       provider);}

  std::vector<IBoundaryType*> Equilibria::getAllBoundaryTypeObjects() {
    std::vector<IBoundaryType*> mTypes;
    for (PickUpType* mType : cComponentPickUp) {mTypes.push_back(mType);}
    for (ZoneType*   mType : cComponentZone)   {mTypes.push_back(mType);}
    return mTypes;
  }

  std::vector<IPhysicalObjectType*> Equilibria::getAllPhysicalObjectTypeObjects() {
    std::vector<IPhysicalObjectType*> mTypes;
    for (AlienType*  mType : cComponentAlien)  {mTypes.push_back(mType);}
    for (PlayerType* mType : cComponentPlayer) {mTypes.push_back(mType);}
    return mTypes;
  }  

  void Equilibria::physicalObjectTypeChanged(CollisionHandler* handler, const IPhysicalObjectType* oldPhysicalObjectType, const IPhysicalObjectType* newPhysicalObjectType) {
    for (World* mWorld : cComponentWorld) {
      mWorld->physicalObjectTypeChanged(handler, oldPhysicalObjectType, newPhysicalObjectType);
    }
  }

  void Equilibria::added(BoundaryHandler* handler) {
    for (World* mWorld : cComponentWorld) {
      mWorld->addBoundaryHandler(handler->createInstance(mWorld));
    }
  }

  void Equilibria::added(CollisionHandler* handler) {
    for (World* mWorld : cComponentWorld) {
      mWorld->addCollisionHandler(handler->createInstance(mWorld));
    }
  }

  void Equilibria::added(IBoundaryType* boundaryType) {
    for (World* mWorld : cComponentWorld) {
      mWorld->added(boundaryType);
    }
  }

  void Equilibria::added(IPhysicalObjectType* physicalObjectType) {
    for (World* mWorld : cComponentWorld) {
      mWorld->added(physicalObjectType);
    }
  }

  void Equilibria::added(Zone* zone) {
    for (WorldView* mWorldView : cComponentWorldView) {
      if (mWorldView->getWorld() == &zone->getWorld()) {
        zone->registerView(*mWorldView);
        mWorldView->addZoneView(zone);
      }
    }
  }

  void Equilibria::removed(BoundaryHandler* handler) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeBoundaryHandler(handler);
    }
  }

  void Equilibria::removed(CollisionHandler* handler) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removeCollisionHandler(handler);
    }
  }

  void Equilibria::removed(IBoundaryType* boundaryType) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removed(boundaryType);
    }
  }
  
  void Equilibria::removed(IPhysicalObjectType* physicalObjectType) {
    for (World* mWorld : cComponentWorld) {
      mWorld->removed(physicalObjectType);
    }
  }
  
  void Equilibria::removed(Zone* zone) {
    zone->removed();
    for (WorldView* mWorldView : cComponentWorldView) {
      if (mWorldView->getWorld() == &zone->getWorld()) {
        mWorldView->removeZoneView(zone);
      }
    }
  }

  std::vector<ConditionElement*> Equilibria::getTerrainStateConditionElements() {
    std::vector<ConditionElement*> mConditionElements;
    for (TerrainState* mTerrainState : cComponentTerrainState) {
      mConditionElements.push_back(&mTerrainState->getConditionElement());
    }
    return mConditionElements;
  }

  TerrainState* Equilibria::getTerrainState(IBoolean* input) {
    for (TerrainState* mTerrainState : cComponentTerrainState) {
      if (mTerrainState == input) {
        return mTerrainState;
      }
    }
    return nullptr;
  }

  void Equilibria::setAllThemesInUse(bool inUse) {
    for (ThemeSet* mThemeSet : cComponentThemeSet) {
      mThemeSet->hintInUse(inUse);
    }
  }

  void Equilibria::setNextTheme() {
    for (ThemeSet* mThemeSet : cComponentThemeSet) {
      mThemeSet->setNextTheme();
    }
  }

  void Equilibria::setPreviousTheme() {
    for (ThemeSet* mThemeSet : cComponentThemeSet) {
      mThemeSet->setPreviousTheme();
    }
  }

  void Equilibria::applyDefaultThemes() {
    for (ThemeSet* mThemeSet : cComponentThemeSet) {
      mThemeSet->applyDefaultTheme();
    }
  }

  void Equilibria::bindWorldEditorInputs(WorldEditor& editor) {
    for (const std::pair<const std::string, DigitalControl*>& mPair : cWorldEditorDigitalInputsByName) {
      editor.setDigitalInput(mPair.first, mPair.second);
    }
  }

  bool Equilibria::hasPreferences() const {
    return true;
  }

  void Equilibria::definePreferences(IComponentDefiner& definer) {
    static const std::map<std::string, std::string> WORLD_EDITOR_INPUT_LABELS = {
      {"Cancel",             "Cancel"},
      {"ConfigureTool",      "Configure Tool"},
      {"Exit",               "Exit"},
      {"MoveCursorBackward", "Move Cursor Backward"},
      {"MoveCursorDown",     "Move Cursor Down"},
      {"MoveCursorFaster",   "Move Cursor Faster"},
      {"MoveCursorForward",  "Move Cursor Forward"},
      {"MoveCursorLeft",     "Move Cursor Left"},
      {"MoveCursorRight",    "Move Cursor Right"},
      {"MoveCursorSlower",   "Move Cursor Slower"},
      {"MoveCursorUp",       "Move Cursor Up"},
      {"MoveView",           "Move View"},
      {"NextTheme",          "Next Theme"},
      {"NextTool",           "Next Tool"},
      {"PreviousTheme",      "Previous Theme"},
      {"PreviousTool",       "Previous Tool"},
      {"RotateView",         "Rotate View"},
      {"ToolMode",           "Tool Mode"},
      {"UseTool",            "Use Tool"},
    };
    for (const std::pair<const std::string, DigitalControl*>& mPair : cWorldEditorDigitalInputsByName) {
      std::map<std::string, std::string>::const_iterator mLabel = WORLD_EDITOR_INPUT_LABELS.find(mPair.first);
      const std::string& mDisplayName = mLabel != WORLD_EDITOR_INPUT_LABELS.end() ? mLabel->second : mPair.first;
      DigitalControl* mControl = mPair.second;
      Options mControlHint;
      mControlHint.addOption(IComponentDefiner::HINT_KEY_NESTED, "true");
      mControlHint.addOption("name", mDisplayName);
      mControlHint.addOption("value", "Edit...");
      definer.scope(mPair.first, "Edit...", [mControl, &definer]() {
        mControl->define(definer);
      }, nullptr, mControlHint);
    }
  }

  void Equilibria::bind( Player* value) {cRuntimeParameterPlayer.setValue(value);}
  void Equilibria::bind1(Zone*   value) {cRuntimeParameterZone1.setValue( value);}
  void Equilibria::bind2(Zone*   value) {cRuntimeParameterZone2.setValue( value);}
  void Equilibria::bind( Wall*   value) {cRuntimeParameterWall.setValue(  value);}

  void Equilibria::setPause(bool pause) {
    cRuntimePaused = pause;
  }

  bool Equilibria::isPaused() {
    return cRuntimePaused;
  }

  void Equilibria::publish(ResourcePublisher& publisher) {
    publisher.publish<IBindingType>(&cBindingTypeTerrainState, "Terrain State", "Terrain States");

    // Bind the module.
    publisher.publish<IBinding>(&cLuaBinding, "", "Modules/Equilibria");
    
    for (AlienType* mComponent : cComponentAlien) {
      mComponent->publish("Alien/" + getComponentID(mComponent));
    }
    for (LiftType* mComponent : cComponentLift) {
      mComponent->publish("Lift/" + getComponentID(mComponent));
    }
    for (PickUpType* mComponent : cComponentPickUp) {
      mComponent->publish("PickUp/" + getComponentID(mComponent));
    }
    for (PlayerType* mComponent : cComponentPlayer) {
      mComponent->publish("Player/" + getComponentID(mComponent));
    }
    for (TerrainType* mComponent : cComponentTerrain) {
      mComponent->publish("Terrain/" + getComponentID(mComponent));
    }
    for (WorldView* mComponent : cComponentWorldView) {
      mComponent->publish("WorldView/" + getComponentID(mComponent));
    }
    for (ZoneType* mComponent : cComponentZone) {
      mComponent->publish("Zone/" + getComponentID(mComponent));
    }
    for (ZoneObjectType* mComponent : cComponentZoneObject) {
      mComponent->publish("ZoneObject/" + getComponentID(mComponent));
    }
    add<IWorldEditorTool>(&cToolDelete,     TOOL_DELETE,      TOOL_DELETE);
    add<IWorldEditorTool>(&cToolProperties, TOOL_PROPERTIES,  TOOL_PROPERTIES);
    add<IWorldEditorTool>(&cToolCopyZone,   TOOL_COPY_ZONE,   TOOL_COPY_ZONE);
    add<IWorldEditorTool>(&cToolMoveZone,   TOOL_MOVE_ZONE,   TOOL_MOVE_ZONE);
    add<IWorldEditorTool>(&cToolDeleteZone, TOOL_DELETE_ZONE, TOOL_DELETE_ZONE);
  }

  void Equilibria::input(sf::Event& event) {
    for (std::pair<std::string, DigitalControl*> mPair : cWorldEditorDigitalInputsByName) {
      mPair.second->input(event);
    }
  }

  void Equilibria::resetInput() {
    for (std::pair<std::string, DigitalControl*> mPair : cWorldEditorDigitalInputsByName) {
      mPair.second->resetInput();
    }
  }

  void Equilibria::updateInputs(unsigned int milliseconds) {
    // Nothing to do.
  }
  
  void Equilibria::updateRuntime(unsigned int milliseconds) {
    updateRuntime2(cComponentWorld,     milliseconds);
    updateRuntime2(cComponentWorldView, milliseconds);
  }
  
  void Equilibria::updateEditing(unsigned int milliseconds) {
    updateEditing2(cComponentModelCycler, milliseconds);
    updateEditing2(cComponentThemeSet,    milliseconds);
    updateEditing2(cComponentWorld,       milliseconds);
  }
  
  void Equilibria::reset() {
    reset2(cComponentAlien);
    reset2(cComponentModelCycler);
    reset2(cComponentPlayer);
    reset2(cComponentTerrainState);
    reset2(cComponentWorld);
    reset2(cComponentWorldView);
  }  
  
  void Equilibria::remove(IWorldEditorTool* asset) {
    cWorldEditorTools.remove(asset);
  }

  void Equilibria::remove(WorldEditorTool& tool) {
    // TODO: Remove from our selection.
  }

  void Equilibria::addZoneBinding(IBinding* binding1, IBinding* binding2, const std::string& id) {
    cRuntimeZoneBindings1[id] = binding1;
    cRuntimeZoneBindings2[id] = binding2;
  }

  IBinding* Equilibria::getZonePropertyBinding(std::map<std::string, IBinding*>& bindings, const std::string& id) {
    std::size_t mSplit = id.find('/');
    std::string mBindTo = id.substr(0, mSplit);
    std::string mBindPath = id.substr(mSplit + 1);
    if (mBindTo == BIND_TO_ZONE) {
      std::map<std::string, IBinding*>::iterator mZoneProperty = bindings.find(mBindPath);
      if (mZoneProperty != bindings.end()) {
        return mZoneProperty->second;
      }
    }
    throw ArgumentException("ERROR: Equilibria::getZonePropertyBinding: No zone property binding found for: \"" + id + "\"");
  }

  IBinding* Equilibria::getBindingPlayer(const std::string& id) {
    if (id == BIND_TO_PLAYER) {
      return &cRuntimeParameterPlayer;
    }
    return getZonePropertyBinding(cRuntimeZoneBindings1, id);
  }

  std::string Equilibria::getBindingIDPlayer(const IBinding* binding) const {
    if (&cRuntimeParameterPlayer == binding) {return BIND_TO_PLAYER;}
    if (&cRuntimeParameterZone1  == binding) {return BIND_TO_ZONE;}
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      if (mZoneBinding.second == binding) {
        return BIND_TO_ZONE + "/" + mZoneBinding.first;
      }
    }
    return "";
  }

  void Equilibria::getTreeItemsPlayer(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    getTreeItemInfoFunction(TreeItemInfo{BIND_TO_PLAYER, "Player"});
    getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE,   "Player's Zone"});
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE + "/" + mZoneBinding.first, "Player's Zone Properties/" + mZoneBinding.first});
    }
  }

  IBinding* Equilibria::getBindingZone(const std::string& id) {
    if (id == BIND_TO_ZONE) {
      return &cRuntimeParameterZone1;
    }
    return getZonePropertyBinding(cRuntimeZoneBindings1, id);
  }

  std::string Equilibria::getBindingIDZone(const IBinding* binding) const {
    if (&cRuntimeParameterZone1 == binding) {return BIND_TO_ZONE;}
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      if (mZoneBinding.second == binding) {
        return BIND_TO_ZONE + "/" + mZoneBinding.first;
      }
    }
    return "";
  }

  void Equilibria::getTreeItemsZone(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE, BIND_TO_ZONE});
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE + "/" + mZoneBinding.first, "Zone Properties/" + mZoneBinding.first});
    }
  }

  IBinding* Equilibria::getBindingPickUp(const std::string& id) {
    if (id == BIND_TO_ZONE) {
      return &cRuntimeParameterZone1;
    }
    std::size_t mSplit = id.find('/');
    std::string mBindTo = id.substr(0, mSplit);
    std::string mBindPath = id.substr(mSplit + 1);
    if (mBindTo == BIND_TO_ZONE) {
      return getZonePropertyBinding(cRuntimeZoneBindings1, mBindPath);
    }
    return nullptr;
  }

  std::string Equilibria::getBindingIDPickUp(const IBinding* binding) const {
    if (&cRuntimeParameterZone1 == binding) {return BIND_TO_ZONE;}
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      if (mZoneBinding.second == binding) {
        return BIND_TO_ZONE + "/" + mZoneBinding.first;
      }
    }
    return "";
  }

  void Equilibria::getTreeItemsPickUp(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE, "Pick Up's Zone"});
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      getTreeItemInfoFunction(TreeItemInfo{BIND_TO_ZONE + "/" + mZoneBinding.first, "Pick Up's Zone Properties/" + mZoneBinding.first});
    }
  }

  IBinding* Equilibria::getBindingWallBounce(const std::string& id) {
    std::size_t mSplit = id.find('/');
    std::string mBindTo = id.substr(0, mSplit);
    std::string mBindPath = id.substr(mSplit + 1);
    if (mBindTo == BIND_TO_PLAYER) {
      mSplit = mBindPath.find('/');
      if (mSplit == std::string::npos) {
        if (mBindPath == BIND_TO_PLAYER) {return &cRuntimeParameterPlayer;}
        if (mBindPath == BIND_TO_ZONE)   {return &cRuntimeParameterZone1;}
      } else {
        return getZonePropertyBinding(cRuntimeZoneBindings1, mBindPath);
      }
    } else if (mBindTo == BIND_TO_TERRAIN) {
      mSplit = mBindPath.find('/');
      if (mSplit == std::string::npos) {
        if (mBindPath == BIND_TO_WALL) {return &cRuntimeParameterWall;}
        if (mBindPath == BIND_TO_ZONE) {return &cRuntimeParameterZone2;}
      } else {
        return getZonePropertyBinding(cRuntimeZoneBindings2, mBindPath);
      }
    }
    throw ArgumentException("ERROR: Equilibria::getBindingWallBounce: No wall bounce binding found for: \"" + id + "\"");
  }

  std::string Equilibria::getBindingIDWallBounce(const IBinding* binding) const {
    if (&cRuntimeParameterPlayer == binding) {return "Player/Player";}
    if (&cRuntimeParameterZone2  == binding) {return "Terrain/Zone";}
    if (&cRuntimeParameterWall   == binding) {return "Terrain/Wall";}
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      if (mZoneBinding.second == binding) {
        return "Player/" + BIND_TO_ZONE + "/" + mZoneBinding.first;
      }
    }
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings2) {
      if (mZoneBinding.second == binding) {
        return "Terrain/" + BIND_TO_ZONE + "/" + mZoneBinding.first;
      }
    }
    return "";
  }

  void Equilibria::getTreeItemsWallBounce(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    getTreeItemInfoFunction(TreeItemInfo{"Player/Player", "Player/Player"});
    getTreeItemInfoFunction(TreeItemInfo{"Terrain/Wall",  "Terrain/Wall"});
    getTreeItemInfoFunction(TreeItemInfo{"Terrain/Zone",  "Terrain/Terrain's Zone"});
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings1) {
      getTreeItemInfoFunction(TreeItemInfo{"Player/" + BIND_TO_ZONE + "/" + mZoneBinding.first, "Player/Player's Zone Properties/" + mZoneBinding.first});
    }
    for (const std::pair<const std::string, IBinding*>& mZoneBinding : cRuntimeZoneBindings2) {
      getTreeItemInfoFunction(TreeItemInfo{"Terrain/" + BIND_TO_ZONE + "/" + mZoneBinding.first, "Terrain/Terrain's Zone Properties/" + mZoneBinding.first});
    }
  }

  void Equilibria::stateChanged(ITexture* asset) {
    for (World* mWorld : cComponentWorld) {
      mWorld->updateDisplayLists();
    }
  }

  Equilibria::EquilibriaBindingType::EquilibriaBindingType(const std::string& typeName, const std::string& rootFolder) :
            cTypeName(typeName),
            cRootFolder(rootFolder) {
  }

  std::string Equilibria::EquilibriaBindingType::getBindingTypeID() const {
    return "Equilibria/" + cTypeName;
  }

  std::string Equilibria::EquilibriaBindingType::getBindingTypeRootFolder() const {
    return cRootFolder;
  }

  Equilibria::EventBindingsPlayerWallBounce::EventBindingsPlayerWallBounce(Equilibria& equilibria) :
            cEquilibria(equilibria) {
  }

  IBinding* Equilibria::EventBindingsPlayerWallBounce::getBinding(const std::string& id) {
    return nullptr;
  }

  void Equilibria::EventBindingsPlayerWallBounce::forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const {
    getTreeItemInfoFunction(TreeItemInfo{"player", "Player"});
    getTreeItemInfoFunction(TreeItemInfo{"wall",   "Wall"});
  }

  void Equilibria::EventBindingsPlayerWallBounce::releaseBinding(const IBinding* asset) {
    // Nothing to do.
  }


  std::mutex cModuleInstantiationMutex;
  std::vector<std::unique_ptr<Equilibria>> ModuleInstances;
}

#ifdef __linux__
extern "C" IsoRealms::IModuleHandle* create(IsoRealms::Project* project, IsoRealms::IComponentTypeRegistry* registry) {
#elif _WIN32
extern "C" IsoRealms::IModuleHandle* __declspec(dllexport) __stdcall create(IsoRealms::Project * project, IsoRealms::IComponentTypeRegistry * registry) {
#endif
  std::unique_ptr<IsoRealms::Equilibria::Equilibria> mModule = std::make_unique<IsoRealms::Equilibria::Equilibria>(*project, *registry);
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::Equilibria::cModuleInstantiationMutex);
    return IsoRealms::Equilibria::ModuleInstances.emplace_back(std::move(mModule)).get();
  }
}

#ifdef __linux__
extern "C" void destroy(IsoRealms::IModuleHandle* module) {
#elif _WIN32
extern "C" void __declspec(dllexport) __stdcall destroy(IsoRealms::IModuleHandle* module) {
#endif
  std::unique_ptr<IsoRealms::Equilibria::Equilibria> mModule;
  {
    std::lock_guard<std::mutex> mLockGuard(IsoRealms::Equilibria::cModuleInstantiationMutex);
    mModule = IsoRealms::Utils::removeElementUnique(IsoRealms::Equilibria::ModuleInstances, module);
  }
}
