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
#pragma once

#include "IsoRealms.h"

#include "Resources/Registry/BoundaryTypeRegistry.h"
#include "Resources/Registry/CameraRegistry.h"
#include "Resources/Registry/PhysicalObjectTypeRegistry.h"
#include "Resources/Registry/SurfacePatternRegistry.h"
#include "Resources/Registry/WallPatternRegistry.h"
#include "Resources/Registry/WorldEditorToolRegistry.h"
#include "Resources/Registry/ZoneObjectTypeTraitRegistry.h"
#include "Resources/Registry/ZoneViewTypeRegistry.h"

#include "AlienType/AlienType.h"
#include "BoundaryHandler/BoundaryHandler.h"
#include "CollisionHandler/CollisionHandler.h"
#include "IsoRealms/Resources/IEventBindings.h"
#include "LiftType/LiftType.h"
#include "ModelCycler/ModelCycler.h"
#include "PickUpType/PickUpType.h"
#include "PlayerType/PlayerType.h"
#include "TerrainState/TerrainState.h"
#include "TerrainType/TerrainType.h"
#include "ThemeSet/ThemeSet.h"
#include "World/Editor/DeleteTool.h"
#include "World/Editor/PropertiesTool.h"
#include "World/Editor/ZoneTool.h"
#include "World/World.h"
#include "WorldView/WorldView.h"
#include "ZoneObjectType/ZoneObjectType.h"
#include "ZoneType/ZoneType.h"

namespace IsoRealms::Equilibria {
  template <typename TYPE> struct ResourceContainerTraits;
  template <typename TYPE> struct ComponentContainerTraits;

  class WorldEditor;

  class Equilibria : public IModuleHandle {
    public:
    
    // Module constants.
    inline static const double DEFAULT_VIEW_ANGLE_PITCH = -90.0 + std::atan(1.0 / std::sqrt(2.0)) * (180.0 / M_PI);
    inline static const double DEFAULT_VIEW_ANGLE_YAW   = -45.0;

    // Module utility functions.
    static int getTerrainSlope(int startA, int startB, int endA, int endB) {
      return endA - startA == endB - startB ? endA - startA : 0;
    }
  
    static float getTerrainSlope(float startA, float startB, float endA, float endB) {
      return endA - startA == endB - startB ? endA - startA : 0.0f;
    }

    // Module constructor.
    Equilibria(Project& project, IComponentTypeRegistry& registry);

    void init(std::function<void()> initialiser);
  
    // Interface access (used by all).
    Project& getProject() const;
    Equilibria& getResourceManager();

    bool isReadOnly() const; // TODO: Probably shouldn't be here.
    void setOwner(ProjectFile* owner); // TODO: Probably shouldn't be here.

    std::vector<IBoundaryType*>       getAllBoundaryTypeObjects();
    std::vector<IPhysicalObjectType*> getAllPhysicalObjectTypeObjects();

    template <typename TYPE, typename THING> IStateNotifier* add(THING* resource, const std::string& id, const std::string& category = "") {
      return ResourceContainerTraits<TYPE>::get(*this).add(resource, id, category, true);
    }

    template <typename TYPE, typename THING> void remove(THING* resource) {
      ResourceContainerTraits<TYPE>::get(*this).remove(resource);
    }

    template <typename TYPE> TYPE* get(IComponentUser<TYPE>* user, const std::string& id) {
      return ComponentContainerTraits<TYPE>::get(*this).getComponentForClient(user, id);
    }

    template <typename TYPE> void release(IComponentUser<TYPE>* user, TYPE* component) {
      ComponentContainerTraits<TYPE>::get(*this).release(user, component);
    }

    template <typename TYPE> std::string getComponentID(const TYPE* component) const {
      return ComponentContainerTraits<TYPE>::get(*this).getID(component);
    }

    template <typename TYPE> std::vector<std::string> getAvailableComponents() const {
      return ComponentContainerTraits<TYPE>::get(*this).getAvailableComponents();
    }

    template <typename TYPE> bool isReadOnly(const TYPE* component) const {
      return ComponentContainerTraits<TYPE>::get(*this).isReadOnly(component);
    }

    template <typename TYPE> void setOwner(const TYPE* component, ProjectFile* owner) {
      ComponentContainerTraits<TYPE>::get(*this).setOwner(component, owner);
    }

    template <typename TYPE> bool hasReadOnlyComponentReferences(const TYPE* component) const {
      return ComponentContainerTraits<TYPE>::get(*this).hasReadOnlyReferences(component);
    }

    template <typename TYPE> void overrideReadOnlyComponentReferences(const TYPE* component) {
      ComponentContainerTraits<TYPE>::get(*this).overrideReadOnlyReferences(component);
    }

    template <typename TYPE> bool isUsedInReadOnlyWorld(const TYPE& component) const {
      for (World* mWorld : cComponentWorld) {
        if (cComponentWorld.isReadOnly(mWorld) && mWorld->isUsed(component)) {
          std::cout << "isUsedInReadOnlyWorld: " << cComponentWorld.getID(mWorld) << std::endl;
          return true;
        }
      }
      return false;
    }

    template <typename TYPE> void overrideReadOnlyWorlds(const TYPE& component) {
      for (World* mWorld : cComponentWorld) {
        if (cComponentWorld.isReadOnly(mWorld) && mWorld->isUsed(component)) {
          std::cout << "overrideReadOnlyWorlds: " << cComponentWorld.getID(mWorld) << std::endl;
          cComponentWorld.setOwner(mWorld, cProject.getProjectFile());
        }
      }
    }

    std::string getComponentID() const;
    std::string getComponentName() const;
    
    // Component removal.
    void removeAll(AlienType*      type);
    void removeAll(LiftType*       type);
    void removeAll(PickUpType*     type);
    void removeAll(PlayerType*     type);
    void removeAll(TerrainType*    type);
    void removeAll(ZoneObjectType* type);
    void removeAll(ZoneType*       type);

    // Module type removal.
    template <typename TYPE> void release(IResourceUser<TYPE>* user, TYPE* resource) {
      ResourceContainerTraits<TYPE>::get(*this).release(user, resource);
    }

    template <typename TYPE> TreeItemInfo getTreeItemInfo(const TYPE* resource) const {
      return ResourceContainerTraits<TYPE>::get(*this).getTreeItemInfo(resource);
    }

    template <typename TYPE> void forEachEntry(const std::function<void(const TreeItemInfo&)>& f) const {
      ResourceContainerTraits<TYPE>::get(*this).forEachEntry(f);
    }

    template <typename TYPE> bool renderIcon(const std::string& id) const {
      return ResourceContainerTraits<TYPE>::get(*this).renderIcon(id);
    }

    template <typename TYPE> bool isConfigurable(const std::string& id) const {
      return ResourceContainerTraits<TYPE>::get(*this).hasConfiguration(id);
    }

    template <typename TYPE, typename OWNER> TYPE* createDefault(IResourceUser<TYPE>* user, OWNER& owner) {
      return ResourceContainerTraits<TYPE>::get(*this).getDefault(user, owner);
    }

    template <typename TYPE, typename OWNER> TYPE* getResource(IResourceUser<TYPE>* user, const std::string& id, OWNER& owner, IStateListener* listener = nullptr) {
      return ResourceContainerTraits<TYPE>::get(*this).get(user, owner, id, listener);
    }

    template <typename TYPE, typename THING> bool hasReadOnlyReferences(THING* resource) const {
      return ResourceContainerTraits<TYPE>::get(*this).hasReadOnlyReferences(resource);
    }
   
    template <typename TYPE, typename THING> void overrideReadOnlyReferences(THING* resource) {
      ResourceContainerTraits<TYPE>::get(*this).overrideReadOnlyReferences(resource, cProject.getProjectFile());
    }
    

    void physicalObjectTypeChanged(CollisionHandler* handler, const IPhysicalObjectType* oldPhysicalObjectType, const IPhysicalObjectType* newPhysicalObjectType);
    
    // Event handling.
    void added(BoundaryHandler* handler);
    void added(CollisionHandler* handler);
    void added(IBoundaryType* boundaryType);
    void added(IPhysicalObjectType* physicalObjectType);
    void added(Zone* zone);
    void removed(BoundaryHandler* handler);
    void removed(CollisionHandler* handler);
    void removed(IBoundaryType* boundaryType);
    void removed(IPhysicalObjectType* physicalObjectType);
    void removed(Zone* zone);

    // Misc functions.
    std::vector<ConditionElement*> getTerrainStateConditionElements();
    TerrainState* getTerrainState(IBoolean* input);
    
    // Editing functions.
    void setAllThemesInUse(bool inUse);
    void setNextTheme();
    void setPreviousTheme();
    void applyDefaultThemes();

    void bindWorldEditorInputs(WorldEditor& editor);

    // TODO: Replace with local bindings.
    void bind(Alien* alien);
    void bind(Player* player);
    void bind(Wall* wall);
    void bind1(Zone* zone);
    void bind2(Zone* zone);

    /***********************\
     * Scripting Interface *
    \***********************/
    void setPause(bool pause);
    bool isPaused();

    /****************************\
     * Implements IModuleHandle *
    \****************************/
    void publish(ResourcePublisher& publisher) override;
    void updateInputs(unsigned int milliseconds) override;
    void updateRuntime(unsigned int milliseconds) override;
    void updateEditing(unsigned int milliseconds) override;
    void reset() override;
    void input(sf::Event& event) override;
    void resetInput() override;
    bool hasPreferences() const override;
    void definePreferences(IComponentDefiner& definer) override;

    void remove(IWorldEditorTool* resource);
    
    void remove(WorldEditorTool& resource);

    void addZoneBinding(IBinding* binding1, IBinding* binding2, const std::string& id);

    IBinding* getZonePropertyBinding(std::map<std::string, IBinding*>& bindings, const std::string& id);

    IBinding* getBindingPlayer(const std::string& id);
    std::string getBindingIDPlayer(const IBinding* binding) const;
    void getTreeItemsPlayer(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const;

    IBinding* getBindingZone(const std::string& id);
    std::string getBindingIDZone(const IBinding* binding) const;
    void getTreeItemsZone(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const;

    IBinding* getBindingPickUp(const std::string& id);
    std::string getBindingIDPickUp(const IBinding* binding) const;
    void getTreeItemsPickUp(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const;
    
    IBinding* getBindingWallBounce(const std::string& id);
    std::string getBindingIDWallBounce(const IBinding* binding) const;
    void getTreeItemsWallBounce(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const;

    /****************************************\
     * Implements IStateListener<ITexture*> *
    \****************************************/
    void stateChanged(ITexture* resource);

    private:
    void resetWorldEditorControlBindingsToDefaults();

    // Fixed tool names.
    inline static const std::string TOOL_DELETE      = "DeleteTool";
    inline static const std::string TOOL_PROPERTIES  = "PropertiesTool";
    inline static const std::string TOOL_COPY_ZONE   = "ZoneCopyTool";
    inline static const std::string TOOL_MOVE_ZONE   = "ZoneMoveTool";
    inline static const std::string TOOL_DELETE_ZONE = "ZoneDeleteTool";

    inline static const std::string BIND_TO_PLAYER  = "Player";
    inline static const std::string BIND_TO_TERRAIN = "Terrain";
    inline static const std::string BIND_TO_WALL    = "Wall";
    inline static const std::string BIND_TO_ZONE    = "Zone";

    // External interfaces.
    Project& cProject;
    IComponentTypeRegistry& cModule;
    IComponentData& cComponentData;

    const std::map<std::string, DigitalControl*> cWorldEditorDigitalInputsByName;
    DigitalControl cActiveLeft;
    DigitalControl cActiveRight;
    DigitalControl cActiveUp;
    DigitalControl cActiveDown;
    DigitalControl cActiveHigher;
    DigitalControl cActiveLower;
    DigitalControl cActiveSlow;
    DigitalControl cActiveFast;
    DigitalControl cRotatingView;
    DigitalControl cZoomingView;
    DigitalControl cCancel;
    DigitalControl cConfigureTool;
    DigitalControl cNextTheme;
    DigitalControl cNextTool;
    DigitalControl cPreviousTheme;
    DigitalControl cPreviousTool;
    DigitalControl cToolMode;
    DigitalControl cUseTool;
    DigitalControl cExit;

    // Basic world editing tools.
    DeleteTool     cToolDelete;
    PropertiesTool cToolProperties;
    ZoneTool       cToolCopyZone;
    ZoneTool       cToolMoveZone;
    ZoneTool       cToolDeleteZone;
    
    // Equilibria Resources.
    BoundaryTypeRegistry        cBoundaryTypes;
    CameraRegistry              cCameras;
    PhysicalObjectTypeRegistry  cPhysicalObjectTypes;
    SurfacePatternRegistry      cSurfacePatterns;
    WallPatternRegistry         cWallPatterns;
    WorldEditorToolRegistry     cWorldEditorTools;
    ZoneObjectTypeTraitRegistry cZoneObjectTypeTraits;
    ZoneViewTypeRegistry        cZoneViewTypes;

    // Component type definitions.
    ComponentTypeDefinition<Equilibria, AlienType>        cComponentAlien;
    ComponentTypeDefinition<Equilibria, BoundaryHandler>  cComponentBoundaryHandler;
    ComponentTypeDefinition<Equilibria, CollisionHandler> cComponentCollisionHandler;
    ComponentTypeDefinition<Equilibria, LiftType>         cComponentLift;
    ComponentTypeDefinition<Equilibria, ModelCycler>      cComponentModelCycler;
    ComponentTypeDefinition<Equilibria, PickUpType>       cComponentPickUp;
    ComponentTypeDefinition<Equilibria, PlayerType>       cComponentPlayer;
    ComponentTypeDefinition<Equilibria, TerrainType>      cComponentTerrain;
    ComponentTypeDefinition<Equilibria, TerrainState>     cComponentTerrainState;
    ComponentTypeDefinition<Equilibria, ThemeSet>         cComponentThemeSet;
    ComponentTypeDefinition<Equilibria, World>            cComponentWorld;
    ComponentTypeDefinition<Equilibria, WorldView>        cComponentWorldView;
    ComponentTypeDefinition<Equilibria, ZoneType>         cComponentZone;
    ComponentTypeDefinition<Equilibria, ZoneObjectType>   cComponentZoneObject;

    // Runtime data.
    bool cRuntimePaused = false;
    
    class EquilibriaBindingType : public IBindingType {
      public:
      EquilibriaBindingType(const std::string& typeName, const std::string& rootFolder);

      /**************************\
       * Implement IBindingType *
      \**************************/
      std::string getBindingTypeID() const override;
      std::string getBindingTypeRootFolder() const override;

      private:
      std::string cTypeName;
      std::string cRootFolder;
    };

    class EventBindingsPlayerWallBounce : public IEventBindings {
      public:
      EventBindingsPlayerWallBounce(Equilibria& equilibria);

      /*****************************\
       * Implements IEventBindings *
      \*****************************/
      IBinding* getBinding(const std::string& id) override;
      void forEachAvailableTreeItem(std::function<void(const TreeItemInfo&)> getTreeItemInfoFunction) const override;
      void releaseBinding(const IBinding* resource) override;

      private:
      Equilibria& cEquilibria;
    };

    EquilibriaBindingType cBindingTypeTerrainState{"TerrainState", "Equilibria/Terrain States"};

    // Event bindings.
    LuaBinding<Player> cRuntimeParameterPlayer;
    LuaBinding<Wall>   cRuntimeParameterWall;
    LuaBinding<Zone>   cRuntimeParameterZone1;
    LuaBinding<Zone>   cRuntimeParameterZone2;

    // Scripting support.
    LuaBinding<Equilibria> cLuaBinding;
    std::map<std::string, IBinding*> cRuntimeZoneBindings1;
    std::map<std::string, IBinding*> cRuntimeZoneBindings2;

    template <class TYPE> friend struct ResourceContainerTraits;
    template <class TYPE> friend struct ComponentContainerTraits;
  };

  template<> struct ResourceContainerTraits<IBoundaryType>        {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cBoundaryTypes;       }};
  template<> struct ResourceContainerTraits<ICamera>              {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cCameras;             }};
  template<> struct ResourceContainerTraits<IPhysicalObjectType>  {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cPhysicalObjectTypes; }};
  template<> struct ResourceContainerTraits<ISurfacePattern>      {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cSurfacePatterns;     }};
  template<> struct ResourceContainerTraits<IWallPattern>         {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cWallPatterns;        }};
  template<> struct ResourceContainerTraits<IWorldEditorTool>     {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cWorldEditorTools;    }};
  template<> struct ResourceContainerTraits<IZoneObjectTypeTrait> {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cZoneObjectTypeTraits;}};
  template<> struct ResourceContainerTraits<IZoneViewType>        {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cZoneViewTypes;       }};

  template<> struct ComponentContainerTraits<AlienType>          {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentAlien;             }};
  template<> struct ComponentContainerTraits<BoundaryHandler>    {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentBoundaryHandler;   }};
  template<> struct ComponentContainerTraits<CollisionHandler>   {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentCollisionHandler;  }};
  template<> struct ComponentContainerTraits<LiftType>           {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentLift;              }};
  template<> struct ComponentContainerTraits<ModelCycler>        {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentModelCycler;      }};
  template<> struct ComponentContainerTraits<PickUpType>         {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentPickUp;            }};
  template<> struct ComponentContainerTraits<PlayerType>         {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentPlayer;            }};
  template<> struct ComponentContainerTraits<TerrainType>        {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentTerrain;           }};
  template<> struct ComponentContainerTraits<TerrainState>       {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentTerrainState;      }};
  template<> struct ComponentContainerTraits<ThemeSet>           {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentThemeSet;          }};
  template<> struct ComponentContainerTraits<World>              {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentWorld;             }};
  template<> struct ComponentContainerTraits<WorldView>          {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentWorldView;         }};
  template<> struct ComponentContainerTraits<ZoneType>           {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentZone;              }};
  template<> struct ComponentContainerTraits<ZoneObjectType>     {template <typename EQUILIBRIA> static auto& get(EQUILIBRIA& equilibria) {return equilibria.cComponentZoneObject;        }};
}
