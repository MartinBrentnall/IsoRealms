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

#include <functional>
#include <memory>
#include <vector>
#include <string>

#include "IsoRealms/IComponentData.h"

namespace IsoRealms {
  class IEditable;
  class IProperty;
  class IPropertyEditor;
  class IComponentDefiner;
  class IUIStyle;
  class Metadata;

  class IPropertyManager {
    public:
    virtual void addProperty(std::unique_ptr<IProperty> property) = 0;
    virtual void addRemover(const std::string& name, std::function<void()> removeFunction) = 0;
    virtual void addSpacer(float height) = 0;
    virtual void pushIndent() = 0;
    virtual void popIndent() = 0;
    virtual void openProperties(IComponentData& owner, const std::string& name, std::function<void(IComponentDefiner&)> propertyFetcher) = 0;
    virtual void edit(std::unique_ptr<IPropertyEditor> editor) = 0;
    virtual void edit(IEditable* editor) = 0;
    virtual void refreshProperties() = 0;
    virtual void requestRefreshPropertiesAfterEditing() {}
    virtual IUIStyle& getPropertyStyle() = 0;
    virtual IComponentData& getOwner() = 0;
    virtual void setMetadata(const Metadata& metadata) = 0;
    virtual const Metadata& getMetadata() const = 0;
  };
}
