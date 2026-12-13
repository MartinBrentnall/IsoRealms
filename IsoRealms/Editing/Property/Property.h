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
#include <iostream>
#include <string>

#include "IsoRealms/Editing/IComponentAccessManager.h"
#include "IsoRealms/Editing/PropertyData.h"

#include "IProperty.h"

namespace IsoRealms {
  class Property : public IProperty {
    public:
    Property(const PropertyData& data, IComponentAccessManager& resourceAccessManager, std::function<void()> removeFunction);
    void confirmAccess(std::function<void()> confirm, std::function<void()> cancel);

    /************************\
     * Implements IProperty *
    \************************/
    std::string getPropertyName() const override;
    bool isRemovable() const override;
    void remove() override;
    std::function<void()> extractRemoveCallback() override;
    std::string getTooltip() const override;

    private:
    PropertyData cData;
    IComponentAccessManager& cConfirmationManager;
    std::function<void()> cRemoveFunction;
  };
}
