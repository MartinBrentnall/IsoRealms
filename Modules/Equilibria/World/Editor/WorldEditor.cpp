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
#include "WorldEditor.h"

#include "Modules/Equilibria/Equilibria.h"
#include "Modules/Equilibria/World/Object/Zone/Zone.h"

namespace IsoRealms::Equilibria {
  WorldEditor::WorldEditor(Project& project, World& world, IDialogManager& dialogManager) :
            cAnalogueInputsByName({
              {"MoveViewIn",      &cDistanceInSpeed},
              {"MoveViewOut",     &cDistanceOutSpeed},
              {"MoveCursorX",     &cXSpeed},
              {"MoveCursorY",     &cYSpeed},
              {"MoveCursorZ",     &cZSpeed},
              {"RotateViewPitch", &cPitchSpeed},
              {"RotateViewYaw",   &cYawSpeed}
            }),
            cDigitalInputsByName({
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
            cActiveLeft(   world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_LEFT);    }),
            cActiveRight(  world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_RIGHT);   }),
            cActiveUp(     world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_FORWARD); }),
            cActiveDown(   world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_BACKWARD);}),
            cActiveHigher( world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_UP);      }),
            cActiveLower(  world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_DOWN);    }),
            cActiveSlow(   world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_SLOWER);  }),
            cActiveFast(   world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_CURSOR_FASTER);  }),
            cRotatingView( world.getComponentData(), [this](bool state) {signal(SignalInputID::ROTATE_VIEW);         }),
            cZoomingView(  world.getComponentData(), [this](bool state) {signal(SignalInputID::MOVE_VIEW);           }),
            cCancel(       world.getComponentData(), [this](bool state) {signal(SignalInputID::CANCEL);              }),
            cConfigureTool(world.getComponentData(), [this](bool state) {signal(SignalInputID::CONFIGURE_TOOL);      }),
            cNextTheme(    world.getComponentData(), [this](bool state) {signal(SignalInputID::NEXT_THEME);          }),
            cNextTool(     world.getComponentData(), [this](bool state) {signal(SignalInputID::NEXT_TOOL);           }),
            cPreviousTheme(world.getComponentData(), [this](bool state) {signal(SignalInputID::PREVIOUS_THEME);      }),
            cPreviousTool( world.getComponentData(), [this](bool state) {signal(SignalInputID::PREVIOUS_TOOL);       }),
            cToolMode(     world.getComponentData(), [this](bool state) {signal(SignalInputID::TOOL_MODE);           }),
            cUseTool(      world.getComponentData(), [this](bool state) {signal(SignalInputID::USE_TOOL);            }),
            cExit(         world.getComponentData(), [this](bool state) {signal(SignalInputID::EXIT);                }),
            cHasFocus(true),
            cExitAction(nullptr),
            cScreenYaw(&cRotation),
            cScreenPitch(&cTilt),
            cHatHandler(world.getEquilibria().getProject().getApplication().getHatHandler()),
            cSelectedTool(nullptr),
            cPreviousX(0),
            cPreviousY(0),
            cWorld(world),
            cToolbar(world.createToolSet(*this, world.getComponentData()), [this](IWorldEditorToolInstance* tool) {
              if (cSelectedTool != nullptr) {
                cSelectedTool->processCursorMovement(&cLocation, nullptr);
              }
              cSelectedTool = tool;
              cSelectedTool->processCursorMovement(nullptr, &cLocation);
            }, [this](IWorldEditorToolInstance* tool) {
              tool->renderIcon(cScreenYaw.getValue());
            }),
            cProxyScreen(nullptr) {
    cDefAnalogueSensitivity = 10;
    cPaletteSelectionX.init(0.0f);
    resetEditingView();
    cLocation.x = -1.0f;
    IWorldEditorTool* mDefaultTool = world.getDefaultWorldEditorTool();
    cToolbar.selectInstance(mDefaultTool);

    // TODO: Set default mappings for the digital controls.
    IsoRealms::IComponentData& mComponentData = cWorld.getComponentData();
    cCancel.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "Escape"));
    cCancel.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 1));
    cConfigureTool.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "F3"));
    cConfigureTool.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 2));
    cActiveDown.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "ArrowDown"));
    cActiveLower.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "PageDown"));
    cActiveLower.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 4));
    cActiveFast.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "LeftControl"));
    cActiveUp.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "ArrowUp"));
    cActiveLeft.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "ArrowLeft"));
    cActiveRight.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "ArrowRight"));
    cActiveSlow.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "LeftShift"));
    cActiveHigher.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "PageUp"));
    cActiveHigher.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 5));
    cZoomingView.addDefaultBinding(MouseButton::createDigitalInput(mComponentData, "Right"));
    cNextTheme.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "End"));
    cNextTheme.addDefaultBinding(GameControllerHat::createDigitalInput(mComponentData, "Up"));
    cNextTool.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "F2"));
    cNextTool.addDefaultBinding(GameControllerHat::createDigitalInput(mComponentData, "Right"));
    cPreviousTheme.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "Home"));
    cPreviousTheme.addDefaultBinding(GameControllerHat::createDigitalInput(mComponentData, "Down"));
    cPreviousTool.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "F1"));
    cPreviousTool.addDefaultBinding(GameControllerHat::createDigitalInput(mComponentData, "Left"));
    cRotatingView.addDefaultBinding(MouseButton::createDigitalInput(mComponentData, "Left"));
    cToolMode.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "Tab"));
    cToolMode.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 3));
    cUseTool.addDefaultBinding(KeyboardKey::createDigitalInput(mComponentData, "Space"));
    cUseTool.addDefaultBinding(GameControllerButton::createDigitalInput(mComponentData, 0));

    // TODO: I think 'project' is wrong... should be local resources, not the whole project.
    cScreenYawNotifier   = project.add<IFloat>(&cScreenYaw,   "EditorYaw",   "System");
    cScreenPitchNotifier = project.add<IFloat>(&cScreenPitch, "EditorPitch", "System");
    project.add<IScreen>(this, "Editor", "External"); // TODO: Should have a unique name in case multple instances
    cProxyScreen = world.getEquilibria().getProject().getScreenProxy(this);
  }

  bool WorldEditor::isMovingNorth() {
    if (isCursorLocked()) {
      return false;
    }
    float mCameraAngle = getAngle();
    return mCameraAngle >=   40.0f && mCameraAngle <= 130.0f ? cActiveLeft.getState()
         : mCameraAngle >=  -50.0f && mCameraAngle <=  40.0f ? cActiveUp.getState()
         : mCameraAngle >= -140.0f && mCameraAngle <= -50.0f ? cActiveRight.getState()
         :                                                     cActiveDown.getState();
  }

  bool WorldEditor::isMovingEast() {
    if (isCursorLocked()) {
      return false;
    }
    float mCameraAngle = getAngle();
    return mCameraAngle >=   40.0f && mCameraAngle <= 130.0f ? cActiveUp.getState()
         : mCameraAngle >=  -50.0f && mCameraAngle <=  40.0f ? cActiveRight.getState()
         : mCameraAngle >= -140.0f && mCameraAngle <= -50.0f ? cActiveDown.getState()
         :                                                     cActiveLeft.getState();
  }

  bool WorldEditor::isMovingSouth() {
    if (isCursorLocked()) {
      return false;
    }
    float mCameraAngle = getAngle();
    return mCameraAngle >=   40.0f && mCameraAngle <= 130.0f ? cActiveRight.getState()
         : mCameraAngle >=  -50.0f && mCameraAngle <=  40.0f ? cActiveDown.getState()
         : mCameraAngle >= -140.0f && mCameraAngle <= -50.0f ? cActiveLeft.getState()
         :                                                     cActiveUp.getState();
  }

  bool WorldEditor::isMovingWest() {
    if (isCursorLocked()) {
      return false;
    }
    float mCameraAngle = getAngle();
    return mCameraAngle >=   40.0f && mCameraAngle <= 130.0f ? cActiveDown.getState()
         : mCameraAngle >=  -50.0f && mCameraAngle <=  40.0f ? cActiveLeft.getState()
         : mCameraAngle >= -140.0f && mCameraAngle <= -50.0f ? cActiveUp.getState()
         :                                                     cActiveRight.getState();
  }

  float WorldEditor::getMovementSpeed() {
    return isCursorLocked()                       ? 0.0f
         : cActiveSlow.getState() && cActiveFast.getState() ? SPEED_NORMAL
         : cActiveFast.getState()                           ? SPEED_FAST
         : cActiveSlow.getState()                           ? SPEED_SLOW
         :                                                    SPEED_NORMAL;
  }

  void WorldEditor::resetEditingView() {
    cXDirection = 0;
    cYDirection = 0;
    cZDirection = 0;
    cLocation.x = 0.0;
    cLocation.y = 0.0;
    cLocation.z = 0.0;
    cMomentum.x = 0.0;
    cMomentum.y = 0.0;
    cMomentum.z = 0.0;
    cDistance   = -20.0;
    cRotation   = 315.0;
    cTilt       = -50.0;
    cRoll       = 0.0;
  }

  float WorldEditor::getAngle() {
    float mAngle = cRotation;
    if (mAngle > 180.0f) {
      mAngle -= 360.0f;
    }
    return mAngle;
  }

  void WorldEditor::setNextTheme() {
    Zone* mZone = cWorld.getZone(getCursorCell());
    if (mZone != nullptr) {
      mZone->setNextTheme();
    } else {
      cWorld.getEquilibria().setNextTheme();
    }
  }

  void WorldEditor::setPreviousTheme() {
    Zone* mZone = cWorld.getZone(getCursorCell());
    if (mZone != nullptr) {
      mZone->setPreviousTheme();
    } else {
      cWorld.getEquilibria().setPreviousTheme();
    }
  }

  TerrainBrush& WorldEditor::getTerrainBrush() {
    return cTerrainBrush;
  }

  WorldEditorCursorCell WorldEditor::getCursorCell() {
    return WorldEditorCursorCell(std::round(cLocation.x), std::round(cLocation.y), std::round(cLocation.z));
  }

  LiteralVertex& WorldEditor::getCursorLocation() {
    return cLocation;
  }

  float WorldEditor::getCursorX() const {
    return cLocation.x;
  }

  float WorldEditor::getCursorY() const {
    return cLocation.y;
  }

  float WorldEditor::getCursorZ() const {
    return cLocation.z;
  }
  
  void WorldEditor::removeTool(IWorldEditorTool* tool) {
    cToolbar.removeTool(tool);
  }
  
  IFont* WorldEditor::getFont() const {
    return cFont;
  }

  float WorldEditor::getFontSize() const {
    return cFontSize;
  }

  bool WorldEditor::input(sf::Event& event) {
    if (cHasFocus) {
      for (std::pair<std::string, DigitalControl*> mPair : cDigitalInputsByName) {
        if (mPair.second->input(event)) {
          return true;
        }
      }

      if (cSelectedTool != nullptr && cSelectedTool->inputTool(event)) {
        return true;
      } else if (cToolbar.input(event)) {
        return true;
      } else switch (event.type) {
        case sf::Event::MouseMoved: {
          if (cRotatingView.getState()) {
            rotate(event.mouseMove.x - cPreviousX, event.mouseMove.y - cPreviousY);
          } else if (cZoomingView.getState()) {
            move(cPreviousY - event.mouseMove.y);
          }
          cPreviousX = event.mouseMove.x;
          cPreviousY = event.mouseMove.y;
          return true;
        }

        default: {
          break;
        }
      }
    }
    return false;
  }

  void WorldEditor::resetInput() {
    // Nothing to do.
  }

  void WorldEditor::updateScreen(unsigned int milliseconds) {
    rotate(cYawSpeed.get() * 5.0f, -cPitchSpeed.get() * 5.0f);
    if (isMovingWest())           {cMomentum.x -= getMovementSpeed(); cXDirection = -1;}
    if (isMovingEast())           {cMomentum.x += getMovementSpeed(); cXDirection =  1;}
    if (isMovingSouth())          {cMomentum.y -= getMovementSpeed(); cYDirection = -1;}
    if (isMovingNorth())          {cMomentum.y += getMovementSpeed(); cYDirection =  1;}
    if (cActiveLower.getState())  {cMomentum.z -= getMovementSpeed(); cZDirection = -1;}
    if (cActiveHigher.getState()) {cMomentum.z += getMovementSpeed(); cZDirection =  1;}
    cMomentum.x *= 0.5f;
    cMomentum.y *= 0.5f;
    cMomentum.z *= 0.5f;
    double mMovementDirection = atan2(cYSpeed.get(), cXSpeed.get()) + 90.0f * (M_PI / 180.f);
    double mMovementSpeed = isCursorLocked() ? 0.0f : Utils::distance(0.0, 0.0, cXSpeed.get() * 0.15, cYSpeed.get() * 0.15);
    double mXSpeed = std::sin(cRotation * (M_PI / 180.0f) + mMovementDirection) * mMovementSpeed;
    double mYSpeed = std::cos(cRotation * (M_PI / 180.0f) + mMovementDirection) * mMovementSpeed;
    LiteralVertex mPreviousLocation = cLocation;
    move(cMomentum.x + mXSpeed, cMomentum.y + mYSpeed, cMomentum.z + cZSpeed.get());
    move(cDistanceInSpeed.get() - cDistanceOutSpeed.get());

    if (isCursorLocked() || (std::abs(cMomentum.x) < STOP_THRESHOLD && !cActiveLeft.getState() && !cActiveRight.getState())) {
      cMomentum.x = 0.0;
      cXDirection = 0;
    }
    if (isCursorLocked() || (std::abs(cMomentum.y) < STOP_THRESHOLD && !cActiveUp.getState() && !cActiveDown.getState())) {
      cMomentum.y = 0.0;
      cYDirection = 0;
    }
    if (isCursorLocked() || (std::abs(cMomentum.z) < STOP_THRESHOLD && !cActiveHigher.getState() && !cActiveLower.getState())) {
      cMomentum.z = 0.0;
      cZDirection = 0;
    }

    if (cSelectedTool != nullptr) {
      cSelectedTool->processCursorMovement(&mPreviousLocation, &cLocation);
      cSelectedTool->updateUI(milliseconds);
    }

    Zone* mZone = cWorld.getZone(getCursorCell());
    if (mZone != nullptr) {
      mZone->setDefaultTheme();
    }

    cPaletteSelectionX.update(milliseconds);
    cTerrainBrush.update(milliseconds, cScreenYaw.getValue(), cXSpeed.get(), cYSpeed.get());
    cToolbar.update(milliseconds);
  }

  void WorldEditor::renderScreen(float scale, float aspectRatio) const {
    cWorld.getEquilibria().applyDefaultThemes();
    glPushMatrix();
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluPerspective(45.0, aspectRatio, 0.3, 800.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTranslatef(0.0, 0.0, cDistance);
    glRotatef(cTilt,     1.0, 0.0, 0.0);
    glRotatef(cRotation, 0.0, 0.0, 1.0);
    glTranslatef(-cLocation.x, -cLocation.y, -cLocation.z * 0.5f);

    glBegin(GL_QUADS);
    for (int x = cLocation.getX() - 64; x <= cLocation.getX() + 64; x++) {
      for (int y = cLocation.getY() - 64; y <= cLocation.getY() + 64; y++) {
        double mDistance = Utils::distance(cLocation.getX(), cLocation.getY(), x, y);
        float mShade = -(mDistance / 64.0f) + 1.0f;
        int mWest = std::floor((cLocation.x + 0.5f) / 8.0f) * 8;
        int mEast = mWest + 7;
        int mSouth = std::floor((cLocation.y + 0.5f) / 8.0f) * 8;
        int mNorth = mSouth + 7;
        if (x >= mWest && x <= mEast && y >= mSouth && y <= mNorth) {
          if ((x + y) % 2 == 0) {
            glColor3f(0.2f * mShade, 0.4f * mShade, 0.6f * mShade);
          } else {
            glColor3f(0.175f * mShade, 0.35f * mShade, 0.5f * mShade);
          }
        } else {
          if ((x + y) % 2 == 0) {
            glColor3f(0.4f * mShade, 0.4f * mShade, 0.4f * mShade);
          } else {
            glColor3f(0.35f * mShade, 0.35f * mShade, 0.35f * mShade);
          }
        }
        glVertex3f(x - 0.5f, y - 0.5f, std::round(cLocation.getZ() * 0.5f / 8.0f) * 8.0f - 0.5f);
        glVertex3f(x + 0.5f, y - 0.5f, std::round(cLocation.getZ() * 0.5f / 8.0f) * 8.0f - 0.5f);
        glVertex3f(x + 0.5f, y + 0.5f, std::round(cLocation.getZ() * 0.5f / 8.0f) * 8.0f - 0.5f);
        glVertex3f(x - 0.5f, y + 0.5f, std::round(cLocation.getZ() * 0.5f / 8.0f) * 8.0f - 0.5f);
      }
    }
    glEnd();
    glColor3f(1.0f, 1.0f, 1.0f);
    cWorld.renderEditing(this);

    glLineWidth(1.0);
    glPushMatrix();
    if (cSelectedTool != nullptr) {
      cSelectedTool->renderEditingPreview();
    } else {
      glTranslatef(cLocation.x, cLocation.y, cLocation.z * 0.5f);
      glBegin(GL_LINES);
      glColor3f(0.5f, 1.0f, 0.5f);
      Utils::renderVolumeLines(-0.5f, 0.5f, -0.5f, 0.5f, -0.5f, 0.0f);
      glEnd();
    }
    glPopMatrix();
    glLineWidth(1.0);
    glBegin(GL_LINES);
    glColor3f(0.5f, 1.0f, 0.5f);
    glVertex3f(cLocation.x, cLocation.y, (cLocation.z) * 0.5f);
    glVertex3f(cLocation.x, cLocation.y, -1.0f         * 0.5f);
    glEnd();
    glLineWidth(1.0);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex3f(cLocation.x, cLocation.y, (cLocation.z) * 0.5f);
    glVertex3f(cLocation.x, cLocation.y, -1.0f         * 0.5f);
    glEnd();
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    for (IVisualElement* mEditingVisual : cEditingVisuals) {
      mEditingVisual->render();
    }
    
    cToolbar.render(aspectRatio);

    if (cSelectedTool != nullptr) {
      cSelectedTool->renderUI(aspectRatio);
    }

    glLoadIdentity();
    glPushAttrib(GL_TRANSFORM_BIT);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
  }

  void WorldEditor::notifyVisible() {
    cWorld.getEquilibria().setAllThemesInUse(true);
  }
  
  void WorldEditor::notifyHidden() {
    cWorld.getEquilibria().setAllThemesInUse(false);
  }

  void WorldEditor::notifyLostFocus() {
    cHasFocus = false;
  }

  void WorldEditor::notifyGainedFocus() {
    cHasFocus = true;
  }

  void WorldEditor::setExitAction(IAction* action) {
    cExitAction = action;
  }

  bool WorldEditor::signal(SignalInputID id) {
    if (cHasFocus) {
      if (cSelectedTool != nullptr) {
        if (cSelectedTool->inputTool(id, getAngle())) {
          return true;
        }
      }

      switch (id) {
        case SignalInputID::NEXT_THEME:     setNextTheme();                                       return true;
        case SignalInputID::PREVIOUS_THEME: setPreviousTheme();                                   return true;
        case SignalInputID::EXIT:           if (cExitAction != nullptr) {cExitAction->execute();} return true;
        default:                                                                                  break;
      }
    }
    return false;
  }

  void WorldEditor::setAppearance(IFont* font, float scale) {
    cFont = font;
    cFontSize = scale;
  }

  const IFloat* WorldEditor::getYaw() const {
    return &cScreenYaw;
  }

  const IFloat* WorldEditor::getPitch() const {
    return &cScreenPitch;
  }

  void WorldEditor::move(float amount) {
    cDistance += amount * 0.3f;
    if (cDistance > -5.0f) {
      cDistance = -5.0f;
    } else if (cDistance < -500.0f) {
      cDistance = -500.0f;
    }
  }

  void WorldEditor::move(float x, float y, float z) {
    LiteralVertex mNewLocation;
    mNewLocation.x = std::clamp(cLocation.x + x, static_cast<double>(cWorld.getMinX()), static_cast<double>(cWorld.getMaxX()));
    mNewLocation.y = std::clamp(cLocation.y + y, static_cast<double>(cWorld.getMinY()), static_cast<double>(cWorld.getMaxY()));
    mNewLocation.z = std::clamp(cLocation.z + z, static_cast<double>(cWorld.getMinZ()), static_cast<double>(cWorld.getMaxZ()));
    double mSnapInterval = cSelectedTool != nullptr ? cSelectedTool->getSnapInterval() : 1.0;
    if (isCursorLocked() || (std::abs(x) < STOP_THRESHOLD && !cActiveLeft.getState() && !cActiveRight.getState())) {
      mNewLocation.x = Utils::round(mNewLocation.x, mSnapInterval, cXDirection);
    }
    if (isCursorLocked() || (std::abs(y) < STOP_THRESHOLD && !cActiveUp.getState() && !cActiveDown.getState())) {
      mNewLocation.y = Utils::round(mNewLocation.y, mSnapInterval, cYDirection);
    }
    if (isCursorLocked() || (std::abs(z) < STOP_THRESHOLD && !cActiveHigher.getState() && !cActiveLower.getState())) {
      mNewLocation.z = Utils::round(mNewLocation.z, mSnapInterval, cZDirection);
    }
    cLocation = mNewLocation;
  }

  void WorldEditor::rotate(float rotate, float tilt) {
    cTilt += tilt * 0.3f;
    cRotation += rotate * 0.3f;
    if (cRotation >= 360.0) {
      cRotation -= 360.0;
    } else if (cRotation < 0.0) {
      cRotation += 360.0;
    }
    if (cTilt < -90.0f) {
      cTilt = -90.0f;
    } else if (cTilt > 0.0f) {
      cTilt = 0.0f;
    }
    if (rotate != 0.0f) {
      cScreenYawNotifier->stateChanged();
    }
    if (tilt != 0.0f) {
      cScreenPitchNotifier->stateChanged();
    }
  }

  bool WorldEditor::isCursorLocked() const {
    return !cHasFocus || (cSelectedTool != nullptr ? cSelectedTool->isCursorLocked() : false);
  }

  World& WorldEditor::getWorld() const {
    return cWorld;
  }

  WorldEditor::ScreenFloat::ScreenFloat(double* value) :
            cValue(value) {
  }

  float WorldEditor::ScreenFloat::getValue() const {
    return *cValue;
  }

  IScreen* WorldEditor::screen() {
    return cProxyScreen;
  }
}
