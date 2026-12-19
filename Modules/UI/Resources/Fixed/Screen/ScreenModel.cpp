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
#include "ScreenModel.h"

namespace IsoRealms::UI {
  ScreenModel::ScreenModel(IComponentData& owner) :
            cDefModel(owner),
            cDefModelInstance(cDefModel.createInstance()) {
  }

  void ScreenModel::updateRuntime(unsigned int milliseconds) {
    cDefModelInstance->update(milliseconds);
  }

  void ScreenModel::updateEditing(unsigned int milliseconds) {
    cDefModelInstance->update(milliseconds);
  }

  void ScreenModel::renderScreen(float scale, float aspectRatio) const {
    cDefModelInstance->render();
  }

  bool ScreenModel::renderResourceIcon() const {
    return cDefModel.renderTreeItemIcon();
  }

  void ScreenModel::defineResource(IComponentDefiner& definer) {
    // TODO: If user changes model in editor, how will instance update???
    definer.propertyResource("model", cDefModel);
    definer.onInitialised([this]() {
      cDefModelInstance->set(cDefModel->createModel());
    });
  }
  
  bool ScreenModel::isDefaultConfiguration() const {
    return cDefModel.isDefaultConfigured();
  }

  std::string ScreenModel::getResourceModuleName() const {
    return "UI";
  }

  std::string ScreenModel::getResourceTypeName() const {
    return "ScreenModel";
  }
}
