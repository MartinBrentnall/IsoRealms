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

#include <set>

#include "IsoRealms.h"

#include "IsoRealms/Application.h"
#include "Modules/Basics/Resources/Type/ISequenceTrack.h"

namespace IsoRealms::Basics {
  class Sequence;

  template <typename DERIVED, typename EVENT, typename INSTANCE> class SequenceTrackBase : public ISequenceTrack {
    public:
    SequenceTrackBase(IComponentData& owner, Sequence& sequence) :
              cSequence(sequence),
              cOwner(owner),
              cDefName("Unnamed Track") {
    }

    /*****************************\
     * Implements ISequenceTrack *
    \*****************************/
    const std::vector<std::unique_ptr<EVENT>>& getRealEvents() const {
      return cDefEvents;
    }

    unsigned int getDuration() const override {
      return cDefEvents.empty() ? 0 : cDefEvents[cDefEvents.size() - 1]->getTime();
    }

    Sequence& getSequence() const {
      return cSequence;
    }

    void setName(const std::string& name) override {
      cDefName = name;
    }

    std::string getName() const override {
      return cDefName;
    }

    ISequenceTrackEvent* createEvent(IComponentData& owner, unsigned int time) override {
      ISequenceTrackEvent* mTrackSpecificEvent = static_cast<DERIVED*>(this)->getEvent(time);
      if (mTrackSpecificEvent != nullptr) {
        return mTrackSpecificEvent;
      }
      for (unsigned int i = 0; i < cDefEvents.size(); i++) {
        if (cDefEvents[i]->getTime() == time) {
          return cDefEvents[i].get();
        }
      }

      ISequenceTrackEvent* mSource = findPredecessorEvent(time);
      EVENT* mCreated = nullptr;
      for (unsigned int i = 0; i < cDefEvents.size(); i++) {
        if (cDefEvents[i]->getTime() > time) {
          mCreated = cDefEvents.insert(cDefEvents.begin() + i, std::make_unique<EVENT>(*static_cast<DERIVED*>(this), owner, time))->get();
          break;
        }
      }
      if (mCreated == nullptr) {
        mCreated = cDefEvents.emplace_back(std::make_unique<EVENT>(*static_cast<DERIVED*>(this), owner, time)).get();
      }
      initialiseNewEvent(*mCreated, time, mSource);
      return mCreated;
    }

    void deleteEvent(ISequenceTrackEvent* event) override {
      Utils::removeElementUnique(cDefEvents, event);
    }

    void setEventTime(ISequenceTrackEvent* event, unsigned int time) override {
      int mEventIndex = Utils::getIndex(cDefEvents, event);
      int mNewIndex = cDefEvents.size();
      for (unsigned int i = 0; i < cDefEvents.size(); i++) {
        if (cDefEvents[i]->getTime() >= time) {
          mNewIndex = i;
          break;
        }
      }

      std::unique_ptr<EVENT> mEventToMove = nullptr;
      if (mNewIndex < mEventIndex) {
        mEventToMove = std::move(cDefEvents[mEventIndex]);
        cDefEvents.erase(cDefEvents.begin() + mEventIndex);
      } else if (mNewIndex > mEventIndex + 1) {
        mEventToMove = std::move(cDefEvents[mEventIndex]);
        cDefEvents.erase(cDefEvents.begin() + mEventIndex);
        mNewIndex--;
      }

      if (mEventToMove != nullptr) {
        cDefEvents.insert(cDefEvents.begin() + mNewIndex, std::move(mEventToMove));
      }
      event->setTime(time);
    }

    std::vector<ISequenceTrackEvent*> getEvents() override {
      std::vector<ISequenceTrackEvent*> mEvents;
      ISequenceTrackEvent* mTrackStartEvent = static_cast<DERIVED*>(this)->getEvent(0);
      if (mTrackStartEvent != nullptr) {
        mEvents.emplace_back(mTrackStartEvent);
      }
      for (const std::unique_ptr<EVENT>& mEvent : cDefEvents) {
        mEvents.emplace_back(mEvent.get());
      }
      return mEvents;
    }

    std::vector<std::unique_ptr<INSTANCE>>& getInstances() {
      return cInstances ;
    }

    ISequenceTrackInstance* createTrackInstance(SequenceInstance& sequenceInstance) override {
      return cInstances.emplace_back(std::make_unique<INSTANCE>(static_cast<DERIVED&>(*this), sequenceInstance)).get();
    }

    void getBaseProperties(IComponentDefiner& definer) {
      definer.propertyString("name", cDefName);
      definer.array("events", cDefEvents, [](const std::unique_ptr<EVENT>& mEvent) -> EVENT& {return *mEvent;}, [this, &definer](EVENT& event) {
        event.getEventProperties(definer);
      }, [this]() -> EVENT& {
        return *cDefEvents.emplace_back(std::make_unique<EVENT>(*static_cast<DERIVED*>(this), cOwner, 0));
      });
    }

    private:

    ISequenceTrackEvent* findPredecessorEvent(unsigned int time) {
      unsigned int mSourceTime = 0U;
      ISequenceTrackEvent* mSource = nullptr;
      ISequenceTrackEvent* mTrackStart = static_cast<DERIVED*>(this)->getEvent(0U);
      if (mTrackStart != nullptr) {
        const unsigned int mCandidateTime = mTrackStart->getTime();
        if (mCandidateTime < time) {
          mSourceTime = mCandidateTime;
          mSource = mTrackStart;
        }
      }
      for (const std::unique_ptr<EVENT>& mEvent : cDefEvents) {
        const unsigned int mCandidateTime = mEvent->getTime();
        if (mCandidateTime < time && mCandidateTime >= mSourceTime) {
          mSourceTime = mCandidateTime;
          mSource = mEvent.get();
        }
      }
      return mSource;
    }

    void initialiseNewEvent(EVENT& event, unsigned int time, ISequenceTrackEvent* source) {
      if (source == nullptr) {
        return;
      }
      const DERIVED& mTrack = *static_cast<const DERIVED*>(this);
      if (source == static_cast<DERIVED*>(this)->getEvent(0U)) {
        mTrack.copyStartingStateToEvent(event);
      } else {
        Options mHint = IComponentDefiner::resourceMetadataHint(mTrack.getResourceModuleName(), mTrack.getResourceTypeName()) + IComponentDefiner::HINT_INLINE;
        cOwner.getProject().getApplication().copyDefinedProperties(cOwner,
          [&event](IComponentDefiner& definer) { event.getEventProperties(definer); },
          [source](IComponentDefiner& definer) { source->getEventProperties(definer); },
          mHint);
      }
      event.setTime(time);
    }

    // External interfaces.
    Sequence& cSequence;
    IComponentData& cOwner;

    // Definition data.
    std::string cDefName;
    std::vector<std::unique_ptr<EVENT>> cDefEvents;

    // Runtime data.
    std::vector<std::unique_ptr<INSTANCE>> cInstances;
  };
}
