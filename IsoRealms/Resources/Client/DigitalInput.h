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

#include "IsoRealms/Resources/Type/IDigitalInput.h"
#include "IsoRealms/IComponentData.h"

#include "Resource.h"

namespace IsoRealms {
  class DigitalInput : public Resource<DigitalInput, IDigitalInput, IComponentData> {
    public:
    DigitalInput(IComponentData& owner, std::function<void()> mappingChangedListener = nullptr);

    void copyMappingFrom(DigitalInput& source);
    void setMappingChangedListener(std::function<void()> mappingChangedListener);

    void stateChanged() override;

    std::string getTreeItemLabel() const override;

    void defineTreeItem(IComponentDefiner& definer) override;

    void notifyResourceChanged(const IDigitalInput* oldResource, const IDigitalInput* newResource);

    private:
    void wireConfigurationChangeListener(IDigitalInput& resource);

    std::function<void()> cMappingChangedListener;
  };
}
 