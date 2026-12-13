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
#include <string>

namespace IsoRealms {
  class IPropertyManager;
  class IUIStyle;
  
  class IProperty {
    public:
    virtual std::string getPropertyName() const = 0;
    virtual void renderValue(IUIStyle& style, float y, float x, float aspectRatio) const = 0;
    virtual float getValueWidth(IUIStyle& style) const = 0;
    virtual void confirm(IPropertyManager& manager, float y) = 0;
    virtual bool hasConfiguration() const = 0;
    virtual void configure(IPropertyManager& manager) = 0;
    virtual bool isRemovable() const = 0;
    virtual void remove() = 0;
    virtual std::function<void()> extractRemoveCallback() {
      return nullptr;
    }
    virtual std::string getTooltip() const = 0;
    
    virtual ~IProperty() {}
  };
}
