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
 #include <set>
 #include <queue>
 
 #include "IsoRealms.h"
 
 namespace IsoRealms {
 
   /**
    * Component definition for a digital input.  Each digital input may be bound
    * to multiple physical inputs.  The digital input is implemented as an Input
    * Handler and its state is exposed as a Boolean and via a state notifier.
    *
    * Digital input provides functions to facilitate overriding the defined
    * inputs with user-defined physical input mappings, as well as persistence
    * of the user-defined input mappings.
    *
    * All functions operate on the basis of user-defined physical input mappings
    * when they exist, and default physical input mappings when user-defined
    * physicalinput mappings do not exist.
    */
   class DigitalControl final : public IBoolean {
     public:
     DigitalControl(IComponentData& componentData, std::function<void(bool)> stateChangedCallback = nullptr, std::function<void()> mappingsChangedCallback = nullptr);
     void define(IComponentDefiner& definer);
     void reset();
     bool input(sf::Event& event);
     void resetInput();
 
     /**
      * Add a default physical input binding owned by this control.
      */
     void addDefaultBinding(std::unique_ptr<DigitalInput> input);

     IComponentData& getComponentData();

     /** Create a DigitalInput that notifies this control when its mapping changes. */
     std::unique_ptr<DigitalInput> createBoundDigitalInput();
 
     /**********************\
      * IBoolean Interface *
     \**********************/
     bool getValue() const override;

     /***********************\
      * Scripting Interface *
     \***********************/
     private:
 
     class InputMapping {
       public:
       InputMapping(std::unique_ptr<DigitalInput> input);
 
       bool matches(sf::Event& event) const;
       bool input(sf::Event& event);
       void reset();
       std::string getShortName() const;
       void define(IComponentDefiner& definer, std::function<void()> removeFunction);
 
       private:
       std::unique_ptr<DigitalInput> cInput;
       bool cState = false;
     };
 
     void notifyMappingsChanged();

     // External interfaces.
     IComponentData& cComponentData;
     std::function<void(bool)> cStateChangedCallback;
     std::function<void()> cMappingsChangedCallback;
 
     // Definition data.
     std::vector<std::unique_ptr<InputMapping>> cDefMapping; /// Default input mapping.
 
     // Runtime data.
     std::vector<std::unique_ptr<InputMapping>> cRuntimeMapping; /// User input mapping.
     bool cRuntimeState = false;                                 /// Current state of this input.
   };
 }
 