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
#include "LayoutEditor.h"

#include "Modules/UI/Layout/Layout.h"
#include "Modules/UI/UI.h"

namespace IsoRealms::UI {
LayoutEditor::LayoutEditor(Layout& layout, IDialogManager& dialogManager) :
            cDigitalInputsByName({
              {"PanView",           &cPanView},
              {"CycleSelection",    &cCycleSelection},
              {"DrawComponent",     &cDrawComponentModifier},
              {"ConfigureTool",     &cConfigureTool},
              {"NextTool",          &cNextTool},
              {"PreviousTool",      &cPreviousTool},
              {"PreviousComponent", &cPreviousComponent},
              {"NextComponent",     &cNextComponent},
              {"UseTool",           &cUseTool},
              {"ToolMode",          &cToolMode},
              {"Exit",              &cExit},
            }),
            cPanView(              *this, SignalInputID::PAN_VIEW),
            cCycleSelection(       *this, SignalInputID::CYCLE_SELECTION),
            cDrawComponentModifier(*this, SignalInputID::DRAW_COMPONENT),
            cConfigureTool(        *this, SignalInputID::CONFIGURE_TOOL),
            cNextTool(             *this, SignalInputID::NEXT_TOOL),
            cPreviousTool(         *this, SignalInputID::PREVIOUS_TOOL),
            cPreviousComponent(    *this, SignalInputID::PREVIOUS_COMPONENT),
            cNextComponent(        *this, SignalInputID::NEXT_COMPONENT),
            cUseTool(              *this, SignalInputID::USE_TOOL),
            cToolMode(             *this, SignalInputID::TOOL_MODE),
            cExit(                 *this, SignalInputID::EXIT),
            cSignalConsumed(false),
            cDialogManager(dialogManager),
            cExitAction(nullptr),
            cDrawTool(*this),
            cPropertiesTool(*this),
            cLocationTool(*this),
            cOffsetTool(*this),
            cDeleteTool(*this),
            cOrderingTool(*this),
            cCopyTool(*this),
            cLayout(layout),
            cToolbar( {&cDrawTool, &cPropertiesTool, &cLocationTool, &cOffsetTool, &cDeleteTool, &cOrderingTool, &cCopyTool}, [this](ILayoutTool* tool) {
              cSelectedTool = tool;
            }, [this](ILayoutTool* tool) {
              tool->renderIcon();
            }),
            cSelectedTool(&cDrawTool),
            cCursorSpeedX(0.0f),
            cCursorSpeedY(0.0f),
            cZoomSpeed(0.0f),
            cZoomFactorStep(0),
            cZoomFactor(1.0f),
            cPanX(0.0f),
            cPanY(0.0f),
            cDragging(false),
            cInteractionCursorValid(false),
            cInteractionX(0.0f),
            cInteractionY(0.0f),
            cMouseDragHandle(Handle::NONE),
            cMouseResizingHorizontal(false),
            cMouseResizingFixedHorizontal(0.0f),
            cMouseResizingVertical(false),
            cMouseResizingFixedVertical(0.0f),
            cMouseMovingComponent(false),
            cAspectRatio(1.0f / layout.getUI().getProject().getApplication().getScreenAspectRatio()),
            cEditingProperties(false),
            cPropertiesUI(layout.getUI().getProject(), *this, [this]() {
              cEditingProperties = false;
            }, [](IEditable* editor) {
              std::cout << "WARNING: LayoutEditor::LayoutEditor: This UI does not support editables." << std::endl;
            }),
            cComponentEditor(layout.getUI().getProject().getApplication(), cPropertiesUI),
            cFont(nullptr),
            cFontSize(0.03f),
            cDrawingStarted(false),
            cGridX(0.025f),
            cGridY(0.025f),
            cHandleLocationFunctions{
              {Handle::WEST,      [this]() {return Point2D(cSelectedComponentLeft  - cEditHandleRadius,               (cSelectedComponentBottom + cSelectedComponentTop) / 2.0f);}},
              {Handle::EAST,      [this]() {return Point2D(cSelectedComponentRight + cEditHandleRadius,               (cSelectedComponentBottom + cSelectedComponentTop) / 2.0f);}},
              {Handle::SOUTH,     [this]() {return Point2D((cSelectedComponentLeft + cSelectedComponentRight) / 2.0f, cSelectedComponentBottom - cEditHandleRadius);}},
              {Handle::NORTH,     [this]() {return Point2D((cSelectedComponentLeft + cSelectedComponentRight) / 2.0f, cSelectedComponentTop    + cEditHandleRadius);}},
              {Handle::NORTHWEST, [this]() {return Point2D(cSelectedComponentLeft  - cEditHandleRadius,               cSelectedComponentTop    + cEditHandleRadius);}},
              {Handle::SOUTHWEST, [this]() {return Point2D(cSelectedComponentLeft  - cEditHandleRadius,               cSelectedComponentBottom - cEditHandleRadius);}},
              {Handle::SOUTHEAST, [this]() {return Point2D(cSelectedComponentRight + cEditHandleRadius,               cSelectedComponentBottom - cEditHandleRadius);}},
              {Handle::NORTHEAST, [this]() {return Point2D(cSelectedComponentRight + cEditHandleRadius,               cSelectedComponentTop    + cEditHandleRadius);}},
              {Handle::CENTER,    [this]() {return Point2D((cSelectedComponentLeft + cSelectedComponentRight) / 2.0f, (cSelectedComponentBottom + cSelectedComponentTop) / 2.0f);}},
            } {
    cToolbar.selectToolRelative(0);
  }

  void LayoutEditor::renderScreen(float scale, float aspectRatio) const {
    glPushMatrix();    
    glScalef(cZoomFactor.animation(), cZoomFactor.animation(), 0.0f);
    glTranslatef(cPanX.animation(), cPanY.animation(), 0.0f);

    // Grid
    glColor3f(0.8f, 0.8f, 0.8f);
    glBegin(GL_POINTS);
    renderGrid(-1.0f * cAspectRatio, -0.5f * cAspectRatio);
    renderGrid( 0.0f,                -0.5f * cAspectRatio);
    renderGrid( 0.0f,                 0.5f * cAspectRatio);
    renderGrid( 1.0f * cAspectRatio,  0.5f * cAspectRatio);
    glEnd();

    // Guidelines
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 255);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-1.0f * cAspectRatio, -1.0f);
    glVertex2f(-1.0f * cAspectRatio,  1.0f);
    glVertex2f( 1.0f * cAspectRatio,  1.0f);
    glVertex2f( 1.0f * cAspectRatio, -1.0f);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(-1.0f * cAspectRatio,  0.0f);
    glVertex2f( 1.0f * cAspectRatio,  0.0f);
    glVertex2f( 0.0f,                -1.0f);
    glVertex2f( 0.0f,                 1.0f);
    glEnd();
    
    // Editing bounds
    glColor3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-5.0f, -5.0f);
    glVertex2f(-5.0f,  5.0f);
    glVertex2f( 5.0f,  5.0f);
    glVertex2f( 5.0f, -5.0f);
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    // Render the layout itself.
    glPushMatrix();    
    cLayout.renderEditing(cZoomFactor.animation(), cAspectRatio);
    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);

    // Render controller cursor.
    glColor3f(1.0f, 1.0f, 1.0f);
    Utils::renderCircle(-cPanX.animation(), -cPanY.animation(), 0.02f / cZoomFactor.animation());
    glColor3f(1.0f, 0.0f, 0.2f);
    Utils::renderCircle(-cPanX.animation(), -cPanY.animation(), 0.015f / cZoomFactor.animation());

    // Render selection highlight (if there is one).
    if (cSelectedComponent != nullptr) {
      glEnable(GL_LINE_STIPPLE);
      glLineStipple(1, 255);
      glLineWidth(6.0f);
      glBegin(GL_LINE_LOOP);
      glColor3f(0.0f, 1.0f, 0.0f);
      glVertex2f(cSelectedComponentLeft,  cSelectedComponentBottom);
      glVertex2f(cSelectedComponentRight, cSelectedComponentBottom);
      glVertex2f(cSelectedComponentRight, cSelectedComponentTop);
      glVertex2f(cSelectedComponentLeft,  cSelectedComponentTop);
      glEnd();
      glDisable(GL_LINE_STIPPLE);
      glLineWidth(1.0f);

      cSelectedComponent->renderSelectionHighlight(cAspectRatio);
    }
    cSelectedTool->renderSelection();
    glPopMatrix();
    
    // Render preview of new component boundaries.
    if (cDrawingStarted) {
      glColor3f(0.0f, 1.0f, 1.0f);
      glEnable(GL_LINE_STIPPLE);
      glLineStipple(1, 255);
      glBegin(GL_LINE_LOOP);
      glVertex2f(cDrawingStartX, cDrawingStartY);
      glVertex2f(cDrawingStartX, cDrawingEndY);
      glVertex2f(cDrawingEndX,   cDrawingEndY);
      glVertex2f(cDrawingEndX,   cDrawingStartY);
      glEnd();
      glDisable(GL_LINE_STIPPLE);
    }
    
    // Render overlays.
    cToolbar.render(aspectRatio);
    cPropertiesUI.render(aspectRatio);
  }

  void LayoutEditor::updateScreen(unsigned int milliseconds) {
    for (std::pair<std::string, EditorDigitalInput<LayoutEditor, SignalInputID>*> mPair : cDigitalInputsByName) {
      if (mPair.second->triggerOnChange()) {
        cSignalConsumed = true;
      }
    }
    if (cCursorSpeedX != 0.0f || cCursorSpeedY != 0) {
      cPanX = std::clamp(cPanX.value() + -cCursorSpeedX / cZoomFactor.animation(), -5.0f, 5.0f);
      cPanY = std::clamp(cPanY.value() + -cCursorSpeedY / cZoomFactor.animation(), -5.0f, 5.0f);
    }
    if (cZoomSpeed != 0.0f) {
      cZoomFactorStep = std::clamp(cZoomFactorStep + cZoomSpeed, ZOOM_LIMIT_MINIMUM, ZOOM_LIMIT_MAXIMUM);
      cZoomFactor = std::pow(2.0f, cZoomFactorStep / 5.0f);
    }
    cZoomFactor.update(milliseconds);
    cEditHandleRadius = EDIT_HANDLE_RADIUS / cZoomFactor.animation();
    float mShortestDistance = 0.05f / cZoomFactor.animation();
    cSelectedComponentClosestHandle = Handle::NONE;
    float mCursorX = cInteractionCursorValid ? cInteractionX : -cPanX.animation();
    float mCursorY = cInteractionCursorValid ? cInteractionY : -cPanY.animation();
    for (std::pair<Handle, std::function<Point2D()>>& mPair : cHandleLocationFunctions) {
      Point2D mHandleLocation = mPair.second();
      float mDistance = Utils::distance(mCursorX, mCursorY, mHandleLocation.getX(), mHandleLocation.getY());

      if (mDistance < mShortestDistance) {
        mShortestDistance = mDistance;
        cSelectedComponentClosestHandle = mPair.first;
      }
    }

    cPanX.update(milliseconds);
    cPanY.update(milliseconds);
    cPropertiesUI.update(milliseconds);
    cToolbar.update(milliseconds);
    cSelectedTool->update(milliseconds);
    cSignalConsumed = false;
  }

  void LayoutEditor::setDigitalInput(const std::string& name, IBoolean* input) {
    cDigitalInputsByName.find(name)->second->set(input);
  }

  bool LayoutEditor::signal(SignalInputID id) {
    if (cHasFocus) {
      if (!cSignalConsumed) {
        if (cSelectedTool->inputTool(id)) {
          return true;
        }

        switch (id) {
          case SignalInputID::CONFIGURE_TOOL: {
            openProperties();
            return true;
          }

          case SignalInputID::NEXT_TOOL: {
            cToolbar.selectToolRelative(1);
            return true;
          }

          case SignalInputID::PREVIOUS_TOOL: {
            cToolbar.selectToolRelative(-1);
            return true;
          }

          case SignalInputID::PREVIOUS_COMPONENT: {
            selectComponent(cLayout.pickPreviousComponent(-cPanX.animation(), -cPanY.animation(), cZoomFactor.animation(), cAspectRatio, cSelectedComponent));
            return true;
          }

          case SignalInputID::NEXT_COMPONENT: {
            selectComponent(cLayout.pickNextComponent(-cPanX.animation(), -cPanY.animation(), cZoomFactor.animation(), cAspectRatio, cSelectedComponent));
            return true;
          }

          case SignalInputID::EXIT: {
            if (!cEditingProperties) {
              if (cExitAction != nullptr) {
                cExitAction->execute();
              }
            }
            return true;
          }

          default: {
            break;
          }
        }
      }
    }
    return false;
  }

  bool LayoutEditor::input(sf::Event& event) {
    if (cHasFocus) {
      if (cEditingProperties) {
        return cPropertiesUI.input(event);
      } else if (cToolbar.input(event)) {
        cSignalConsumed = true;
        return true;
      } else if (cSelectedTool->input(event)) {
        cSignalConsumed = true;
        return true;
      } else switch (event.type) {
        case sf::Event::MouseButtonPressed: {
          switch (event.mouseButton.button) {
            case sf::Mouse::Button::Left: {
              if (cDrawComponentModifier.get()) {
                Application& mApplication = cLayout.getUI().getProject().getApplication();
                Point2D mLocation = mApplication.normalise(event.mouseButton.x, event.mouseButton.y);
                float mX = mLocation.getX() / cZoomFactor.animation() - cPanX.animation();
                float mY = mLocation.getY() / cZoomFactor.animation() - cPanY.animation();
                cDrawingStarted = true;
                cDrawingStartX = snapX(mX);
                cDrawingStartY = snapY(mY);
              } else if (!cPanView.get()) {
                Application& mApplication = cLayout.getUI().getProject().getApplication();
                Point2D mLocation = mApplication.normalise(event.mouseButton.x, event.mouseButton.y);
                float mX = mLocation.getX() / cZoomFactor.animation() - cPanX.animation();
                float mY = mLocation.getY() / cZoomFactor.animation() - cPanY.animation();
                if (cCycleSelection.get()) {
                  selectComponent(cLayout.pickNextComponent(mX, mY, cZoomFactor.animation(), cAspectRatio, cSelectedComponent));
                } else if (cSelectedComponent != nullptr && pickHandleAt(mX, mY)) {
                  beginMouseHandleDrag();
                  cDragging = true;
                  cPreviousMouseX = event.mouseButton.x;
                  cPreviousMouseY = event.mouseButton.y;
                } else {
                  selectComponent(cLayout.pickComponent(mX, mY, cZoomFactor.animation(), cAspectRatio));
                }
              }
              if (cSelectedComponent == nullptr || cPanView.get() || cDrawComponentModifier.get()) {
                cDragging = true;
                cPreviousMouseX = event.mouseButton.x;
                cPreviousMouseY = event.mouseButton.y;
              }
              return true;
            }

            default: {
              break;
            }
          }
          break;
        }

        case sf::Event::MouseButtonReleased: {
          if (cDrawingStarted) {
            if (cDrawingStartX != cDrawingEndX && cDrawingStartY != cDrawingEndY) {
              cLayout.createComponent(cDrawingStartX, cDrawingStartY, cDrawingEndX, cDrawingEndY, cAspectRatio);
            }
            cDrawingStarted = false;
          }
          cDragging = false;
          endMouseHandleDrag();
          return true;
        }

        case sf::Event::MouseWheelScrolled: {
          switch (event.mouseWheelScroll.wheel) {
            case sf::Mouse::VerticalWheel: {
              Application& mApplication = cLayout.getUI().getProject().getApplication();
              Point2D mLocation = mApplication.normalise(event.mouseWheelScroll.x, event.mouseWheelScroll.y);
              Point2D mBeforeLocation = transform(mLocation);
              cZoomFactorStep = std::clamp(std::round(cZoomFactorStep) + static_cast<int>(std::ceil(event.mouseWheelScroll.delta)), ZOOM_LIMIT_MINIMUM, ZOOM_LIMIT_MAXIMUM);
              cZoomFactor = std::pow(2.0f, cZoomFactorStep / 5.0f);
              Point2D mAfterLocation  = transform(mLocation);
              cPanX -= mBeforeLocation.getX() - mAfterLocation.getX();
              cPanY -= mBeforeLocation.getY() - mAfterLocation.getY();
              return true;
            }

            default : {
              break;
            }
          }
          break;
        }

        case sf::Event::MouseMoved: {
          {
            Application& mApplication = cLayout.getUI().getProject().getApplication();
            Point2D mLocation = mApplication.normalise(event.mouseMove.x, event.mouseMove.y);
            cInteractionX = mLocation.getX() / cZoomFactor.animation() - cPanX.animation();
            cInteractionY = mLocation.getY() / cZoomFactor.animation() - cPanY.animation();
            cInteractionCursorValid = true;
          }
          if (cDragging) {
            Application& mApplication = cLayout.getUI().getProject().getApplication();
            Point2D mLocation = mApplication.normalise(event.mouseMove.x, event.mouseMove.y);
            float mX = mLocation.getX() / cZoomFactor.animation() - cPanX.animation();
            float mY = mLocation.getY() / cZoomFactor.animation() - cPanY.animation();
            float mXSnap = snapX(mX);
            float mYSnap = snapY(mY);
            if (cDrawingStarted) {
              cDrawingEndX = mXSnap;
              cDrawingEndY = mYSnap;
            } else if (cMouseDragHandle != Handle::NONE) {
              applyMouseHandleDrag(mXSnap, mYSnap);
            } else if (!cPanView.get() && cSelectedComponent != nullptr) {
              // Nothing to do.
            } else {
              Application& mApplication = cLayout.getUI().getProject().getApplication();
              float mXPan = mApplication.normalise(event.mouseMove.x - cPreviousMouseX);
              float mYPan = mApplication.normalise(event.mouseMove.y - cPreviousMouseY);
              cPanX = std::clamp(cPanX.value() + mXPan / cZoomFactor.value(), -5.0f, 5.0f);
              cPanY = std::clamp(cPanY.value() - mYPan / cZoomFactor.value(), -5.0f, 5.0f);
              cPreviousMouseX = event.mouseMove.x;
              cPreviousMouseY = event.mouseMove.y;
            }
          }
          return true;
        }

        case sf::Event::JoystickMoved: {
          float mAmount = std::abs(event.joystickMove.position) < ANALOGUE_INPUT_DEAD_ZONE ? 0 : (event.joystickMove.position - (event.joystickMove.position < 0 ? -ANALOGUE_INPUT_DEAD_ZONE : ANALOGUE_INPUT_DEAD_ZONE)) * (100.0f / (100.0f - ANALOGUE_INPUT_DEAD_ZONE));
          switch (event.joystickMove.axis) {
            case 0: {
              cCursorSpeedX = mAmount / 5000.0;
              break;
            }
            
            case 1: {
              cCursorSpeedY = mAmount / -5000.0;
              break;
            }
            
            case 5: {
              cZoomSpeed = mAmount / -500.0f;
              break;
            }

            default: {
              break;
            }
          }
          return true;
        }

        default: {
          break;
        }
      }
    }
    return false;
  }

  void LayoutEditor::resetInput() {
    // Nothing to do.
  }

  void LayoutEditor::notifyVisible() {
    // Nothing to do.
  }
  
  void LayoutEditor::notifyHidden() {
    // Nothing to do.
  }
  
  void LayoutEditor::notifyLostFocus() {
    cHasFocus = false;
  }

  void LayoutEditor::notifyGainedFocus() {
    cHasFocus = true;
  }

  void LayoutEditor::setExitAction(IAction* action) {
    cExitAction = action;
  }

  void LayoutEditor::setAppearance(IFont* font, float scale) {
    cFont = font;
    cFontSize = scale;
  }

  IScreen* LayoutEditor::screen() {
    return this;
  }
  
  IFont* LayoutEditor::getFont() const {
    return cFont;
  }
  
  float LayoutEditor::getFontSize() const {
    return cFontSize;;
  }
  
  IFont* LayoutEditor::getCodeFont() const {
    return nullptr;
  }
  
  float LayoutEditor::getCodeFontSize() const {
    return 0.0f;
  }
  
  Project& LayoutEditor::getProject() const {
    return cLayout.getUI().getProject();
  }
  
  Point2D LayoutEditor::transform(const Point2D& normalisedLocation) const {
    return Point2D(normalisedLocation.getX() / cZoomFactor.value() - cPanX.value(), normalisedLocation.getY() / cZoomFactor.value() - cPanY.value());
  }
  
  float LayoutEditor::snapX(float x) const {
    return x < -0.5f * cAspectRatio ? Utils::round(std::min(  x, -0.5f * cAspectRatio - cGridX / 2.0f) + 1.0f * cAspectRatio,                cGridX, 0.0) - 1.0f * cAspectRatio
         : x >  0.5f * cAspectRatio ? Utils::round(std::max(  x,  0.5f * cAspectRatio + cGridX / 2.0f) - 1.0f * cAspectRatio,                cGridX, 0.0) + 1.0f * cAspectRatio
         :                            Utils::round(std::clamp(x, -0.5f * cAspectRatio + cGridX / 2.0f, 0.5f * cAspectRatio - cGridX / 2.0f), cGridX, 0.0);
  }
  
  float LayoutEditor::snapY(float y) const {
    return y < -0.5f ? Utils::round(std::min(  y,  -0.5f - cGridY / 2.0f) + 1.0f,                cGridY, 0.0) - 1.0f
         : y >  0.5f ? Utils::round(std::max(  y,   0.5f + cGridY / 2.0f) - 1.0f,                cGridY, 0.0) + 1.0f
         :             Utils::round(std::clamp(y,  -0.5f + cGridY / 2.0f, 0.5f - cGridY / 2.0f), cGridY, 0.0);
  }
  
  void LayoutEditor::renderGrid(float fromY, float toY, float x) const {
    bool mForward = toY > fromY;
    for (float y = fromY; mForward ? y < toY : y > toY; y += (mForward ? cGridY : -cGridY)) {
      glVertex2f(x, y);
    }
  }

  void LayoutEditor::renderGrid(float fromX, float toX) const {
    bool mForward = toX > fromX;
    for (float x = fromX; mForward ? x < toX : x > toX; x += (mForward ? cGridX : -cGridX)) {
      renderGrid(-1.0f, -0.5f, x);
      renderGrid( 0.0f, -0.5f, x);
      renderGrid( 0.0f,  0.5f, x);
      renderGrid( 1.0f,  0.5f, x);
    }
  }

  void LayoutEditor::openProperties() {
    if (cSelectedComponent != nullptr) {
      cDialogManager.getProject().updateLater([this]() {
        cPropertiesUI.openUI(std::make_unique<PropertiesMenu>(cPropertiesUI, *this, cComponentEditor, cLayout.getComponentData(), [this](IComponentDefiner& definer) {
          cSelectedComponent->define(definer);
          cEditingProperties = true;
          cCursorSpeedX = 0.0f;
          cCursorSpeedY = 0.0f;
          cZoomSpeed = 0.0f;
        }), cSelectedComponent->getName() + " Configuration:");
      });
    }
  }

  void LayoutEditor::deleteSelectedComponent() {
    if (cSelectedComponent != nullptr) {
      cLayout.deleteComponent(cSelectedComponent);
      selectComponent(nullptr);
    }
  }
  
  void LayoutEditor::moveSelectedComponentToBack() {
    if (cSelectedComponent != nullptr) {
      cLayout.moveComponentToBack(cSelectedComponent);
    }
  }

  void LayoutEditor::moveSelectedComponentToFront() {
    if (cSelectedComponent != nullptr) {
      cLayout.moveComponentToFront(cSelectedComponent);
    }
  }
  
  bool LayoutEditor::pickHandleAt(float x, float y) {
    if (cSelectedComponent == nullptr) {
      cSelectedComponentClosestHandle = Handle::NONE;
      return false;
    }
    updateSelectedComponentEdges();
    cSelectedComponentClosestHandle = Handle::NONE;
    for (std::pair<Handle, std::function<Point2D()>>& mPair : cHandleLocationFunctions) {
      Point2D mHandleLocation = mPair.second();
      if (CollisionUtils::contains(x, y, mHandleLocation.getX() - cEditHandleRadius, mHandleLocation.getX() + cEditHandleRadius, mHandleLocation.getY() - cEditHandleRadius, mHandleLocation.getY() + cEditHandleRadius)) {
        cSelectedComponentClosestHandle = mPair.first;
        return true;
      }
    }
    return false;
  }

  void LayoutEditor::beginMouseHandleDrag() {
    cMouseDragHandle = cSelectedComponentClosestHandle;
    cMouseResizingHorizontal = false;
    cMouseResizingVertical = false;
    cMouseMovingComponent = false;
    switch (cMouseDragHandle) {
      case Handle::WEST:      cMouseResizingHorizontal = true; cMouseResizingFixedHorizontal = cSelectedComponentRight;  break;
      case Handle::EAST:      cMouseResizingHorizontal = true; cMouseResizingFixedHorizontal = cSelectedComponentLeft;   break;
      case Handle::SOUTH:     cMouseResizingVertical = true;   cMouseResizingFixedVertical = cSelectedComponentTop;     break;
      case Handle::NORTH:     cMouseResizingVertical = true;   cMouseResizingFixedVertical = cSelectedComponentBottom;  break;
      case Handle::SOUTHWEST: cMouseResizingHorizontal = true; cMouseResizingVertical = true; cMouseResizingFixedHorizontal = cSelectedComponentRight;  cMouseResizingFixedVertical = cSelectedComponentTop;    break;
      case Handle::SOUTHEAST: cMouseResizingHorizontal = true; cMouseResizingVertical = true; cMouseResizingFixedHorizontal = cSelectedComponentLeft;   cMouseResizingFixedVertical = cSelectedComponentTop;    break;
      case Handle::NORTHWEST: cMouseResizingHorizontal = true; cMouseResizingVertical = true; cMouseResizingFixedHorizontal = cSelectedComponentRight;  cMouseResizingFixedVertical = cSelectedComponentBottom; break;
      case Handle::NORTHEAST: cMouseResizingHorizontal = true; cMouseResizingVertical = true; cMouseResizingFixedHorizontal = cSelectedComponentLeft;   cMouseResizingFixedVertical = cSelectedComponentBottom; break;
      case Handle::CENTER:    cMouseMovingComponent = true;                                                                                              break;
      case Handle::NONE:      break;
    }
  }

  void LayoutEditor::applyMouseHandleDrag(float x, float y) {
    if (cOffsetTool.isTool(cSelectedTool)) {
      if (cMouseResizingHorizontal) {
        offsetComponentHorizontal(cMouseResizingFixedHorizontal, x);
      }
      if (cMouseResizingVertical) {
        offsetComponentVertical(cMouseResizingFixedVertical, y);
      }
      if (cMouseMovingComponent) {
        offfsetComponent(cMouseDragHandle, x, y);
      }
    } else {
      if (cMouseResizingHorizontal) {
        resizeComponentHorizontal(cMouseResizingFixedHorizontal, x);
      }
      if (cMouseResizingVertical) {
        resizeComponentVertical(cMouseResizingFixedVertical, y);
      }
      if (cMouseMovingComponent) {
        moveComponent(cMouseDragHandle, x, y);
      }
    }
  }

  void LayoutEditor::endMouseHandleDrag() {
    cMouseDragHandle = Handle::NONE;
    cMouseResizingHorizontal = false;
    cMouseResizingVertical = false;
    cMouseMovingComponent = false;
  }

  void LayoutEditor::renderEditingHandles() {
    if (cSelectedComponent != nullptr) {
      for (std::pair<Handle, std::function<Point2D()>>& mPair : cHandleLocationFunctions) {
        Point2D mHandleLocation = mPair.second();
        if (mPair.first == cSelectedComponentClosestHandle) {
          glColor3f(0.0f, 1.0f, 1.0f);
        } else {
          glColor3f(1.0f, 1.0f, 1.0f);
        }
        glBegin(GL_QUADS);
        glVertex2f(mHandleLocation.getX() - cEditHandleRadius, mHandleLocation.getY() - cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() + cEditHandleRadius, mHandleLocation.getY() - cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() + cEditHandleRadius, mHandleLocation.getY() + cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() - cEditHandleRadius, mHandleLocation.getY() + cEditHandleRadius);
        glEnd();

        if (mPair.first == cSelectedComponentClosestHandle) {
          glColor3f(0.0f, 0.0f, 1.0f);
        } else {
          glColor3f(1.0f, 0.0f, 0.0f);
        }
        glLineWidth(3.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(mHandleLocation.getX() - cEditHandleRadius, mHandleLocation.getY() - cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() + cEditHandleRadius, mHandleLocation.getY() - cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() + cEditHandleRadius, mHandleLocation.getY() + cEditHandleRadius);
        glVertex2f(mHandleLocation.getX() - cEditHandleRadius, mHandleLocation.getY() + cEditHandleRadius);
        glEnd();
        glLineWidth(1.0f);
      }
    }
  }  
  
  void LayoutEditor::selectComponent(LayoutComponent* component) {
    cSelectedComponent = component;
    if (cSelectedComponent != nullptr) {
      updateSelectedComponentEdges();
    }
  }

  void LayoutEditor::resizeComponentHorizontal(float fixed, float x) {
    cSelectedComponent->setLeftEdgeLocation( std::min(fixed, x), cAspectRatio);
    cSelectedComponent->setRightEdgeLocation(std::max(fixed, x), cAspectRatio);
    updateSelectedComponentEdges();
  }

  void LayoutEditor::resizeComponentVertical(float fixed, float y) {
    cSelectedComponent->setBottomEdgeLocation(std::min(fixed, y));
    cSelectedComponent->setTopEdgeLocation(   std::max(fixed, y));
    updateSelectedComponentEdges();
  }

  void LayoutEditor::moveComponent(Handle handle, float x, float y) {
    float mWidth = cSelectedComponentRight - cSelectedComponentLeft;
    float mHeight = cSelectedComponentTop - cSelectedComponentBottom;

    if (handle == Handle::WEST || handle == Handle::NORTHWEST || handle == Handle::SOUTHWEST) {
      cSelectedComponent->setLeftEdgeLocation( x,          cAspectRatio);
      cSelectedComponent->setRightEdgeLocation(x + mWidth, cAspectRatio);
    } else if (handle == Handle::EAST || handle == Handle::NORTHEAST || handle == Handle::SOUTHEAST) {
      cSelectedComponent->setLeftEdgeLocation( x - mWidth, cAspectRatio);
      cSelectedComponent->setRightEdgeLocation(x,          cAspectRatio);
    } else {
      cSelectedComponent->setLeftEdgeLocation( x - mWidth / 2.0f, cAspectRatio);
      cSelectedComponent->setRightEdgeLocation(x + mWidth / 2.0f, cAspectRatio);
    }
    
    if (handle == Handle::SOUTH || handle == Handle::SOUTHWEST || handle == Handle::SOUTHEAST) {
      cSelectedComponent->setBottomEdgeLocation(y);
      cSelectedComponent->setTopEdgeLocation(   y + mHeight);
    } else if (handle == Handle::NORTH || handle == Handle::NORTHWEST || handle == Handle::NORTHEAST) {
      cSelectedComponent->setBottomEdgeLocation(y - mHeight);
      cSelectedComponent->setTopEdgeLocation(   y);
    } else {
      cSelectedComponent->setBottomEdgeLocation(y - mHeight / 2.0f);
      cSelectedComponent->setTopEdgeLocation(   y + mHeight / 2.0f);
    }
    updateSelectedComponentEdges();
  }

  void LayoutEditor::offsetComponentHorizontal(float fixed, float x) {
    cSelectedComponent->setLeftEdgeOffset(  std::min(fixed, x), cAspectRatio);
    cSelectedComponent->setRightEdgeOffset( std::max(fixed, x), cAspectRatio);
    updateSelectedComponentEdges();
  }

  void LayoutEditor::offsetComponentVertical(float fixed, float y) {
    cSelectedComponent->setBottomEdgeOffset(std::min(fixed, y));
    cSelectedComponent->setTopEdgeOffset(   std::max(fixed, y));
    updateSelectedComponentEdges();
  }

  void LayoutEditor::offfsetComponent(Handle handle, float x, float y) {
    float mWidth = cSelectedComponentRight - cSelectedComponentLeft;
    float mHeight = cSelectedComponentTop - cSelectedComponentBottom;

    if (handle == Handle::WEST || handle == Handle::NORTHWEST || handle == Handle::SOUTHWEST) {
      cSelectedComponent->setLeftEdgeOffset( x,          cAspectRatio);
      cSelectedComponent->setRightEdgeOffset(x + mWidth, cAspectRatio);
    } else if (handle == Handle::EAST || handle == Handle::NORTHEAST || handle == Handle::SOUTHEAST) {
      cSelectedComponent->setLeftEdgeOffset( x - mWidth, cAspectRatio);
      cSelectedComponent->setRightEdgeOffset(x,          cAspectRatio);
    } else {
      cSelectedComponent->setLeftEdgeOffset( x - mWidth / 2.0f, cAspectRatio);
      cSelectedComponent->setRightEdgeOffset(x + mWidth / 2.0f, cAspectRatio);
    }
    
    if (handle == Handle::SOUTH || handle == Handle::SOUTHWEST || handle == Handle::SOUTHEAST) {
      cSelectedComponent->setBottomEdgeOffset(y);
      cSelectedComponent->setTopEdgeOffset(   y + mHeight);
    } else if (handle == Handle::NORTH || handle == Handle::NORTHWEST || handle == Handle::NORTHEAST) {
      cSelectedComponent->setBottomEdgeOffset(y - mHeight);
      cSelectedComponent->setTopEdgeOffset(   y);
    } else {
      cSelectedComponent->setBottomEdgeOffset(y - mHeight / 2.0f);
      cSelectedComponent->setTopEdgeOffset(   y + mHeight / 2.0f);
    }
    updateSelectedComponentEdges();
  }

  void LayoutEditor::updateSelectedComponentEdges() {
    if (cSelectedComponent != nullptr) {
      cSelectedComponentLeft   = cSelectedComponent->getLeft(cAspectRatio);
      cSelectedComponentRight  = cSelectedComponent->getRight(cAspectRatio);
      cSelectedComponentBottom = cSelectedComponent->getBottom();
      cSelectedComponentTop    = cSelectedComponent->getTop();
    }
  }

  float LayoutEditor::getHandleXOffset(Handle handle) const {
    return handle == Handle::SOUTHWEST || handle == Handle::WEST || handle == Handle::NORTHWEST ?  EDIT_HANDLE_RADIUS / cZoomFactor.animation()
         : handle == Handle::SOUTHEAST || handle == Handle::EAST || handle == Handle::NORTHEAST ? -EDIT_HANDLE_RADIUS / cZoomFactor.animation()
         : 0.0;
  }

  float LayoutEditor::getHandleYOffset(Handle handle) const {
    return handle == Handle::SOUTHWEST || handle == Handle::SOUTH || handle == Handle::SOUTHEAST ?  EDIT_HANDLE_RADIUS / cZoomFactor.animation()
         : handle == Handle::NORTHWEST || handle == Handle::NORTH || handle == Handle::NORTHEAST ? -EDIT_HANDLE_RADIUS / cZoomFactor.animation()
         : 0.0;
  }

  LayoutEditor::DrawTool::DrawTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::DrawTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::DrawTool::inputTool(SignalInputID id) {
    return false;
  }
  
  void LayoutEditor::DrawTool::update(unsigned int milliseconds) {
    bool mUseTool = cParent.cUseTool.get();
    if (mUseTool && !cUseToolPressed) {
      cPinnedX = cParent.snapX(-cParent.cPanX.animation());
      cPinnedY = cParent.snapY(-cParent.cPanY.animation());
      cPinSet = true;
      cUseToolPressed = true;
    } else if (!mUseTool && cUseToolPressed) {
      float mEndX = cParent.snapX(-cParent.cPanX.animation());
      float mEndY = cParent.snapY(-cParent.cPanY.animation());
      if (cPinnedX != mEndX && cPinnedY != mEndY) {
        cParent.cLayout.createComponent(cPinnedX, cPinnedY, mEndX, mEndY, cParent.cAspectRatio);
      }
      cPinSet = false;
      cUseToolPressed = false;
    }
  }

  void LayoutEditor::DrawTool::renderSelection() const {
    if (cPinSet) {
      float mEndX = cParent.snapX(-cParent.cPanX.animation());
      float mEndY = cParent.snapY(-cParent.cPanY.animation());
      glColor3f(0.0f, 1.0f, 1.0f);
      glEnable(GL_LINE_STIPPLE);
      glLineStipple(1, 255);
      glLineWidth(3.0f);
      glBegin(GL_LINE_LOOP);
      glVertex2f(cPinnedX, cPinnedY);
      glVertex2f(cPinnedX, mEndY);
      glVertex2f(mEndX,    mEndY);
      glVertex2f(mEndX,    cPinnedY);
      glEnd();
      glDisable(GL_LINE_STIPPLE);
      glLineWidth(1.0f);
    }
  }
  
  void LayoutEditor::DrawTool::renderIcon() const {
    Utils::renderIconCustom();
  }
  
  bool LayoutEditor::DrawTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }
  
  LayoutEditor::PropertiesTool::PropertiesTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::PropertiesTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::PropertiesTool::inputTool(SignalInputID id) {
    switch (id) {
      case SignalInputID::USE_TOOL: {
        cParent.openProperties();
        return true;
      }

      default: {
        break;
      }
    }
    return false;
  }
  
  void LayoutEditor::PropertiesTool::update(unsigned int milliseconds) {
    // Nothing to do.
  }

  void LayoutEditor::PropertiesTool::renderSelection() const {
    // Nothing to do.
  }
  
  void LayoutEditor::PropertiesTool::renderIcon() const {
    Utils::renderIconLeaf();
  }
  
  bool LayoutEditor::PropertiesTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }

  LayoutEditor::LocationTool::LocationTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::LocationTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::LocationTool::inputTool(SignalInputID id) {
    return false;
  }
  
  void LayoutEditor::LocationTool::update(unsigned int milliseconds) {
    bool mUseTool = cParent.cUseTool.get();
    if (mUseTool && !cUseToolPressed) {
      switch (cParent.cSelectedComponentClosestHandle) {
        case Handle::WEST:      cResizingHorizontal = true;                            cResizingFixedHorizontal = cParent.cSelectedComponentRight;                                                            break;
        case Handle::EAST:      cResizingHorizontal = true;                            cResizingFixedHorizontal = cParent.cSelectedComponentLeft;                                                             break;
        case Handle::SOUTH:                                  cResizingVertical = true;                                                             cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::NORTH:                                  cResizingVertical = true;                                                             cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::SOUTHWEST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentRight; cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::SOUTHEAST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentLeft;  cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::NORTHWEST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentRight; cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::NORTHEAST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentLeft;  cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::CENTER:                                                                                                                                                                                  break;
        case Handle::NONE:                                                                                                                                                                                    break;
      }
      cUseToolPressed = true;
    } else if (!mUseTool && cUseToolPressed) {
      cResizingHorizontal = false;
      cResizingVertical   = false;
      cUseToolPressed = false;
    }

    bool mToolMode = cParent.cToolMode.get();
    if (mToolMode && !cToolModePressed) {
      cMovingHandle = cParent.cSelectedComponentClosestHandle;
      cToolModePressed = true;
    } else if (!mToolMode && cToolModePressed) {
      cMovingHandle = Handle::NONE;
      cToolModePressed = false;
    }

    if (cResizingHorizontal) {
      float mX = cParent.snapX(-cParent.cPanX.animation() + cParent.getHandleXOffset(-cParent.cPanX.animation() < cResizingFixedHorizontal ? Handle::WEST : Handle::EAST));
      cParent.resizeComponentHorizontal(cResizingFixedHorizontal, mX);
    } 
    if (cResizingVertical) {
      float mY = cParent.snapY(-cParent.cPanY.animation() + cParent.getHandleYOffset(-cParent.cPanY.animation() < cResizingFixedVertical ? Handle::SOUTH : Handle::NORTH));
      cParent.resizeComponentVertical(cResizingFixedVertical, mY);
    }

    if (cMovingHandle != Handle::NONE) {
      float mX = cParent.snapX(-cParent.cPanX.animation() + cParent.getHandleXOffset(cMovingHandle));
      float mY = cParent.snapY(-cParent.cPanY.animation() + cParent.getHandleYOffset(cMovingHandle));
      cParent.moveComponent(cMovingHandle, mX, mY);
    }
  }

  void LayoutEditor::LocationTool::renderSelection() const {
    cParent.renderEditingHandles();
  }
  
  void LayoutEditor::LocationTool::renderIcon() const {
    Utils::renderIconBranch();
  }
  
  bool LayoutEditor::LocationTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }
  
  LayoutEditor::OffsetTool::OffsetTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::OffsetTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::OffsetTool::inputTool(SignalInputID id) {
    return false;
  }
  
  void LayoutEditor::OffsetTool::update(unsigned int milliseconds) {
    bool mUseTool = cParent.cUseTool.get();
    if (mUseTool && !cUseToolPressed) {
      switch (cParent.cSelectedComponentClosestHandle) {
        case Handle::WEST:      cResizingHorizontal = true;                            cResizingFixedHorizontal = cParent.cSelectedComponentRight;                                                            break;
        case Handle::EAST:      cResizingHorizontal = true;                            cResizingFixedHorizontal = cParent.cSelectedComponentLeft;                                                             break;
        case Handle::SOUTH:                                  cResizingVertical = true;                                                             cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::NORTH:                                  cResizingVertical = true;                                                             cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::SOUTHWEST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentRight; cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::SOUTHEAST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentLeft;  cResizingFixedVertical = cParent.cSelectedComponentTop;    break;
        case Handle::NORTHWEST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentRight; cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::NORTHEAST: cResizingHorizontal = true;  cResizingVertical = true; cResizingFixedHorizontal = cParent.cSelectedComponentLeft;  cResizingFixedVertical = cParent.cSelectedComponentBottom; break;
        case Handle::CENTER:                                                                                                                                                                                  break;
        case Handle::NONE:                                                                                                                                                                                    break;
      }
      cUseToolPressed = true;
    } else if (!mUseTool && cUseToolPressed) {
      cResizingHorizontal = false;
      cResizingVertical   = false;
      cUseToolPressed = false;
    }

    bool mToolMode = cParent.cToolMode.get();
    if (mToolMode && !cToolModePressed) {
      cMovingHandle = cParent.cSelectedComponentClosestHandle;
      cToolModePressed = true;
    } else if (!mToolMode && cToolModePressed) {
      cMovingHandle = Handle::NONE;
      cToolModePressed = false;
    }

    if (cResizingHorizontal) {
      float mX = cParent.snapX(-cParent.cPanX.animation() + cParent.getHandleXOffset(-cParent.cPanX.animation() < cResizingFixedHorizontal ? Handle::WEST : Handle::EAST));
      cParent.offsetComponentHorizontal(cResizingFixedHorizontal, mX);
    }
    if (cResizingVertical) {
      float mY = cParent.snapY(-cParent.cPanY.animation() + cParent.getHandleYOffset(-cParent.cPanY.animation() < cResizingFixedVertical ? Handle::SOUTH : Handle::NORTH));
      cParent.offsetComponentVertical(cResizingFixedVertical, mY);
    }

    if (cMovingHandle != Handle::NONE) {
      float mX = cParent.snapX(-cParent.cPanX.animation() + cParent.getHandleXOffset(cMovingHandle));
      float mY = cParent.snapY(-cParent.cPanY.animation() + cParent.getHandleYOffset(cMovingHandle));
      cParent.offfsetComponent(cMovingHandle, mX, mY);
    }
  }

  void LayoutEditor::OffsetTool::renderSelection() const {
    cParent.renderEditingHandles();
  }
  
  void LayoutEditor::OffsetTool::renderIcon() const {
    Utils::renderIconBranch();
  }
  
  bool LayoutEditor::OffsetTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }
  
  LayoutEditor::DeleteTool::DeleteTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::DeleteTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::DeleteTool::inputTool(SignalInputID id) {
    switch (id) {
      case SignalInputID::USE_TOOL: {
        cParent.deleteSelectedComponent();
        return true;
      }

      default: {
        break;
      }
    }
    return false;
  }
  
  void LayoutEditor::DeleteTool::update(unsigned int milliseconds) {
    // Nothing to do.
  }

  void LayoutEditor::DeleteTool::renderSelection() const {
    if (cParent.cSelectedComponent != nullptr) {
      glColor4f(1.0f, 0.0f, 0.0f, 0.5f);
      glEnable(GL_BLEND);
      glBegin(GL_QUADS);
      glVertex2f(cParent.cSelectedComponentLeft,  cParent.cSelectedComponentBottom);
      glVertex2f(cParent.cSelectedComponentRight, cParent.cSelectedComponentBottom);
      glVertex2f(cParent.cSelectedComponentRight, cParent.cSelectedComponentTop);
      glVertex2f(cParent.cSelectedComponentLeft,  cParent.cSelectedComponentTop);
      glEnd();
      glDisable(GL_BLEND);

      glLineWidth(6.0f);
      glColor3f(1.0f, 0.0f, 0.0f);
      glBegin(GL_LINES);
      glVertex2f(cParent.cSelectedComponentLeft,  cParent.cSelectedComponentBottom);
      glVertex2f(cParent.cSelectedComponentRight, cParent.cSelectedComponentTop);
      glVertex2f(cParent.cSelectedComponentRight, cParent.cSelectedComponentBottom);
      glVertex2f(cParent.cSelectedComponentLeft,  cParent.cSelectedComponentTop);
      glEnd();
      glLineWidth(1.0f);
    }
  }
  
  void LayoutEditor::DeleteTool::renderIcon() const {
    Utils::renderIconNone();
  }
  
  bool LayoutEditor::DeleteTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }
  
  LayoutEditor::OrderingTool::OrderingTool(LayoutEditor& parent) :
            cParent(parent) {
  }
  
  bool LayoutEditor::OrderingTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::OrderingTool::inputTool(SignalInputID id) {
    switch (id) {
      case SignalInputID::USE_TOOL: {
        cParent.moveSelectedComponentToFront();
        return true;
      }

      case SignalInputID::TOOL_MODE: {
        cParent.moveSelectedComponentToBack();
        return true;
      }

      default: {
        break;
      }
    }
    return false;
  }

  void LayoutEditor::OrderingTool::update(unsigned int milliseconds) {
    // Nothing to do.
  }

  void LayoutEditor::OrderingTool::renderSelection() const {
    // Nothing to do.
  }
  
  void LayoutEditor::OrderingTool::renderIcon() const {
    Utils::renderIconTick();
  }
  
  bool LayoutEditor::OrderingTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }

  LayoutEditor::CopyTool::CopyTool(LayoutEditor& parent) :
            cParent(parent) {
  }

  bool LayoutEditor::CopyTool::input(sf::Event& event) {
    return false;
  }

  bool LayoutEditor::CopyTool::inputTool(SignalInputID id) {
    switch (id) {
      case SignalInputID::USE_TOOL: {
        LayoutComponent* mSource = cParent.cSelectedComponent;
        if (mSource != nullptr) {
          const float mAspectRatio = cParent.cAspectRatio;
          LayoutComponent* mComponentCopy = cParent.cLayout.createComponent(mSource->getLeft(mAspectRatio), mSource->getBottom(), mSource->getRight(mAspectRatio), mSource->getTop(), mAspectRatio);
          Application& mApplication = cParent.cLayout.getUI().getProject().getApplication();
          IComponentData& mComponentData = cParent.cLayout.getComponentData();
          mApplication.copyDefinedProperties(mComponentData,
            [mComponentCopy](IComponentDefiner& definer) { mComponentCopy->defineProperties(definer); },
            [mSource](IComponentDefiner& definer) { mSource->defineProperties(definer); });

          float mPreviousLeft = mComponentCopy->getLeft(mAspectRatio);
          float mPreviousRight = mComponentCopy->getRight(mAspectRatio);
          float mPreviousTop = mComponentCopy->getTop();
          float mPreviousBottom = mComponentCopy->getBottom();
          float mNewLeft = cParent.snapX(mPreviousLeft + cParent.cGridX * 2.0f);
          float mNewTop = cParent.snapY(mPreviousTop - cParent.cGridY * 2.0f);
          float mNewRight = mPreviousRight + (mNewLeft - mPreviousLeft);
          float mNewBottom = mPreviousBottom - (mPreviousTop - mNewTop);
          mComponentCopy->setLeftEdgeLocation(mNewLeft, mAspectRatio);
          mComponentCopy->setRightEdgeLocation(mNewRight, mAspectRatio);
          mComponentCopy->setBottomEdgeLocation(mNewBottom);
          mComponentCopy->setTopEdgeLocation(mNewTop);

          cParent.cSelectedComponent = mComponentCopy;
          cParent.updateSelectedComponentEdges();
        }
        return true;
      }

      default: {
        break;
      }
    }
    return false;
  }

  void LayoutEditor::CopyTool::update(unsigned int milliseconds) {
    // Nothing to do.
  }

  void LayoutEditor::CopyTool::renderSelection() const {
    // Nothing to do.
  }

  void LayoutEditor::CopyTool::renderIcon() const {
    Utils::renderIconTick();
  }

  bool LayoutEditor::CopyTool::isTool(ILayoutTool* tool) const {
    return this == tool;
  }
}
