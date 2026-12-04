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

#include "IsoRealms/Project/Registry/IResourceProvider.h"
#include "IsoRealms/Utils.h"

namespace IsoRealms {
  class Project;

  template <typename OWNER, typename BASE, typename TYPE> class ResourceInstanced : public IResourceProvider<OWNER, BASE> {
    public:
    TYPE* create(OWNER& owner) {
      std::unique_ptr<TYPE> mObject = std::make_unique<TYPE>(owner);
      cInstances.emplace_back(std::move(mObject));
      return cInstances.back().get();
    }

    BASE* getResource(OWNER& owner) override {
      return create(owner);
    }

    void releaseResource(const BASE* resource) override {
      Utils::removeElementUnique(cInstances, resource);
    }
    
    bool hasConfiguration() const override {
      return true; // TODO! Some sequence tracks don't have configuration because events are configured separately.
    }
    
    bool renderResourceProviderIcon() const override {
      return false;
    }

    bool isHiddenProvider() const override {
      return false;
    }

    typename std::vector<std::unique_ptr<TYPE>>::iterator begin() {
      return cInstances.begin();
    }

    typename std::vector<std::unique_ptr<TYPE>>::iterator end() {
      return cInstances.end();
    }

    typename std::vector<std::unique_ptr<TYPE>>::const_iterator begin() const {
      return cInstances.begin();
    }

    typename std::vector<std::unique_ptr<TYPE>>::const_iterator end() const {
      return cInstances.end();
    }

    typename std::vector<std::unique_ptr<TYPE>>::const_iterator cbegin() const {
      return cInstances.cbegin();
    }

    typename std::vector<std::unique_ptr<TYPE>>::const_iterator cend() const {
      return cInstances.cend();
    }
    
    private:
    mutable std::vector<std::unique_ptr<TYPE>> cInstances;
  };
}
