/**
Author: sascha_lammers@gmx.de
*/

#include "WiFiCallbacks.h"
#include <algorithm>

#if DEBUG_WIFICALLBACKS
#    include <debug_helper_enable.h>
#else
#    include <debug_helper_disable.h>
#endif

#pragma GCC push_options
#pragma GCC optimize("O3")

WiFiCallbacks::CallbackVector WiFiCallbacks::_callbacks;
bool WiFiCallbacks::_locked = false;

WiFiCallbacks::EventType WiFiCallbacks::add(EventType events, Callback callback, CallbackPtr callbackPtr)
{
    __SLDBG_printf("events=%u callbackPtr=%p callback=%p", events, callbackPtr, lambda_target(callback));

    events = EventTypeEnum(events) & EventType::ANY;
    for (auto &callback : _callbacks) {
        if (callbackPtr == callback.callbackPtr) {
            __SLDBG_printf("callbackPtr=%p, changed events from %u to %u", callbackPtr, callback.events, events);
            return callback.events = EventTypeEnum(callback.events) | events;
        }
    }
    __SLDBG_printf("callbackPtr=%p new entry events %d", callbackPtr, events);
    _callbacks.emplace_back(events, callback, callbackPtr);
    return events;
}

WiFiCallbacks::EventType WiFiCallbacks::remove(EventType events, CallbackPtr callbackPtr)
{
    __SLDBG_printf("events=%u callbackPtr=%p", events, callbackPtr);
    for (auto iterator = _callbacks.begin(); iterator != _callbacks.end(); ++iterator) {
        if (callbackPtr == iterator->callbackPtr) {
            // remove the bits of events
            iterator->events = EventTypeEnum(iterator->events) ^ events;
            if (iterator->events == EventType::NONE) {
                if (!_locked) {
                    _callbacks.erase(iterator);
                }
                return EventType::NONE;
            }
            return iterator->events;
        }
    }
    return EventType::CALLBACK_NOT_FOUND;
}

void WiFiCallbacks::callEvent(EventType event, void *payload)
{
    __SLDBG_printf("event=%u payload=%p", event, payload);
    _locked = true;
    for (const auto &entry : _callbacks) {
        if (EventTypeEnum(entry.events) & EventTypeEnum(event)) {
            if (entry.callback) {
                __SLDBG_printf("callback=%p", lambda_target(entry.callback));
                entry.callback(event, payload);
            } else {
                __SLDBG_printf("callbackPtr=%p", entry.callbackPtr);
                entry.callbackPtr(event, payload);
            }
        }
    }
    _callbacks.erase(std::remove(_callbacks.begin(), _callbacks.end(), EventType::NONE), _callbacks.end());
    _callbacks.shrink_to_fit();
    _locked = false;
}

#pragma GCC pop_options
