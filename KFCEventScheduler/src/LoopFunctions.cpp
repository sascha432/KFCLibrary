/**
  Author: sascha_lammers@gmx.de
*/

#include "LoopFunctions.h"
#include <algorithm>

#if DEBUG_LOOP_FUNCTIONS
#    include <debug_helper_enable.h>
#else
#    include <debug_helper_disable.h>
#endif

#pragma GCC push_options
#pragma GCC optimize("O3")

LoopFunctions::FunctionsVector LoopFunctions::_functions;

void LoopFunctions::add(Callback callback, CallbackPtr callbackPtr LOOP_FUNCTIONS_DEBUG_ARGS)
{
    auto iterator = std::find(_functions.begin(), _functions.end(), callbackPtr);
    if (iterator == _functions.end()) {
        _functions.emplace_back(callback, callbackPtr, false);
        #if DEBUG_LOOP_FUNCTIONS
            _functions.back()._source = source;
            _functions.back()._line = line;
        #endif
        return;
    }
    iterator->deleteCallback = false;
}

void LoopFunctions::remove(CallbackPtr callbackPtr)
{
    auto iterator = std::find(_functions.begin(), _functions.end(), callbackPtr);
    if (iterator != _functions.end()) {
        iterator->deleteCallback = true;
    }
}

size_t LoopFunctions::size()
{
    return std::count_if(_functions.begin(), _functions.end(), [](const Entry &entry) { return entry.deleteCallback == false; });
}

bool LoopFunctions::empty()
{
    return _functions.empty() || (std::find_if(_functions.begin(), _functions.end(), [](const Entry &entry) { return entry.deleteCallback == false; }) == _functions.end());
}

#if ESP32

#include <vector>

#define SCHEDULED_FN_MAX_COUNT 32

std::vector<std::function<void(void)>> scheduled_functions;

bool IRAM_ATTR schedule_function (const std::function<void(void)> &fn)
{
    if (fn) {
        if (scheduled_functions.size() < SCHEDULED_FN_MAX_COUNT) {
            scheduled_functions.emplace_back(fn);
            return true;
        }
    }
    return false;
}

#endif

#pragma GCC pop_options
