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

#include "IsoRealms/Editing/IComponentAccessManager.h"
#include "IsoRealms/IComponentDefiner.h"

#include "ModuleMetadata.h"
#include "Metadata.h"

namespace IsoRealms {
  class Application;
  class Condition;
  class ConditionElement;
  class IComponentData;
  class IDialogManager;
  class IEditable;
  class IOptionalObject;
  class IPropertyManager;
  class ITreeSelectorObject;
  class Project;
  class PropertyData;

  class ComponentEditor : public IComponentDefiner,
                          public IComponentAccessManager {
    public:
    ComponentEditor(Application& application, IDialogManager& dialogManager);

    void refreshMetadata(Project& project);
    void openMenu(IPropertyManager& properties);
    void closeMenu();
    void refreshOpenMenus();

    void confirmUserAction(const std::string& message, std::function<void()> onConfirm, std::function<void()> onCancel = nullptr) override;
    void refreshPropertyUI() override;

    const Metadata& getApplicationMetadata(const std::string& section) const;
    const Metadata& getParentMenuMetadata() const;

    void propertyAdd(             const std::string& key, const std::string& value, std::function<void()> addPropertyFunction, const Options& hint = Options::EMPTY) override;
    void propertyBoolean(         const std::string& key, std::function<bool()>         getter, std::function<void(bool)>               setter, bool               defaultValue, std::function<void()> removeFunction, PropertyBooleanConfirmCallback confirmCustom = nullptr) override;
    void propertyCode(            const std::string& key, std::function<std::string()>  getter, std::function<void(const std::string&)> setter,             std::function<void()> removeFunction = nullptr) override;
    void propertyColourChannel(   const std::string& key, std::function<float()> valueFunction, float* minRed, float* minGreen, float* minBlue, float* minAlpha, float* maxRed, float* maxGreen, float* maxBlue, float* maxAlpha, std::function<void(const float)> confirmationCallback) override;
    void propertyColourHue(       const std::string& key, std::function<float()> valueFunction, float* saturation, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) override;
    void propertyColourLightness( const std::string& key, std::function<float()> valueFunction, float* hue, float* saturation, float* alpha, std::function<void(const float)> confirmationCallback) override;
    void propertyColourSaturation(const std::string& key, std::function<float()> valueFunction, float* hue, float* lightness, float* alpha, std::function<void(const float)> confirmationCallback) override;
    void propertyCondition(       const std::string& key, std::vector<ConditionElement*> availableElements, std::function<std::optional<Condition>&()> getter, std::function<void(std::optional<Condition>&)> setter, const Options& hint = Options::EMPTY) override;
    void propertyEditor(          const std::string& key, IEditable* editable) override;
    void propertyFloat(           const std::string& key, std::function<float()>        getter, std::function<void(float)>              setter, float              defaultValue, std::function<bool(float)>              validityChecker, std::function<void()> removeFunction) override;
    void propertyInteger(         const std::string& key, std::function<int()>          getter, std::function<void(int)>                setter, int                defaultValue, std::function<bool(int)>                validityChecker, std::function<void()> removeFunction, const Options& hint = Options::EMPTY) override;
    void propertyKey(             const std::string& key, std::function<std::string()>  getter, std::function<void(sf::Keyboard::Key)>  setter,             std::function<void()> removeFunction = nullptr) override;
    void propertyList(            const std::string& key, const std::vector<std::string>& options, std::function<std::string()> getter, std::function<void(const std::string& value)> setter, const std::string& defaultValue, std::function<void()> removeFunction) override;
    void propertyOptional(        const std::string& key, IOptionalObject& optionalSource, const std::string& noneLabel, std::function<bool()> noneIcon, std::function<void(const std::string&)> choiceCallback, std::function<std::string()> valueGetter = nullptr, const Options& hint = Options::EMPTY) override;
    void propertyResource(        const std::string& key, ITreeSelectorObject& item, const Options& hint = Options::EMPTY, std::function<void()> removeFunction = nullptr) override;
    void propertyString(          const std::string& key, std::function<std::string()>  getter, std::function<void(const std::string&)> setter, const std::string& defaultValue, std::function<bool(const std::string&)> validityChecker, std::function<void()> removeFunction, PropertyConfirmCallback confirmCustom, const Options& hint = Options::EMPTY) override;
    void propertyUnsignedInteger( const std::string& key, std::function<unsigned int()> getter, std::function<void(unsigned int)>       setter, unsigned int       defaultValue, std::function<bool(unsigned int)>       validityChecker, std::function<void()> removeFunction, const Options& options = Options::EMPTY) override;
    
    void scopeModule(Module& module, std::function<void()> removeFunction) override;
    void scope(const std::string& key, const std::string& value, std::function<void()> subProperties, std::function<void()> removeFunction = nullptr, const Options& hint = Options::EMPTY, std::function<bool()> icon = nullptr) override;
    void spacer(float height) override;

    void keyedArray(const std::string& key, const std::string& addKey, IKeyedArraySource& source, const Options& hint = Options::EMPTY) override;
    void scopeComponents(const std::string& key, const std::string& addKey, IComponentKeyedArraySource& source, std::function<void(IComponent& component)> scopeMember, const Options& hint = Options::EMPTY) override;
    void scopeModules(const std::string& key, const std::string& addKey, IModuleKeyedArraySource& source, std::function<void(Module& module)> scopeMember, const Options& hint = Options::EMPTY) override;
    void scopeOwnedKeyedArray(const std::string& key, const std::string& addKey, IOwnedKeyedArraySource& source, std::function<void(IOwnedKeyedMember& member)> scopeMember, const Options& hint = Options::EMPTY) override;
    void arraySource(const std::string& key, const std::string& addKey, IArraySource& source, const Options& hint, const std::function<void()>& defineNewMember) override;
    void fixedArray(const std::string& key, IFixedArraySource& source, const Options& hint = Options::EMPTY) override;
    void scopeModulePreferences(Module& module) override;

    /*************************************\
     * Implements IComponentAccessManager *
    \*************************************/
    void confirm(const std::string& message, std::function<void()> confirm, std::function<void()> cancel) override;
    bool isComponentReadOnly() const override;
    void promoteComponentToProject() override;

    void pushComponentTypeMetadata(const Metadata& metadata);
    const Metadata& resolveResourceMetadata(const std::string& moduleName, const std::string& resourceType) const;

    private:
    Application& cApplication;
    IDialogManager& cDialogManager;
    std::vector<IPropertyManager*> cPropertyManagers;
    std::map<std::string, std::unique_ptr<Metadata>> cApplicationMetadata;
    std::map<std::string, std::unique_ptr<ModuleMetadata>> cModuleMetadata;

    static PropertyData mergePropertyMetadata(const PropertyData& metadata, const Options& hint);
    void applyResourceMetadataFromHint(const Options& hint);

    IComponentData& getParent() const;
    IPropertyManager& getProperties() const;
    const Metadata& getCurrentMetadata() const;
  };
}
