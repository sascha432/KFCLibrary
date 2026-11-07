/**
  Author: sascha_lammers@gmx.de
*/

#pragma once

#define DEBUG_LOOP_FUNCTIONS          0
#define DEBUG_LOOP_FUNCTIONS_MAX_TIME 20

// #if DEBUG_LOOP_FUNCTIONS
// #define DEBUG_LOOP_FUNCTIONS            0
// #include <debug_helper_enable.h>
// #endif

#include <Arduino_compat.h>
#if ESP8266
#    include <Schedule.h>
#elif ESP32
#    include <EventScheduler.h>
#endif
#include <functional>
#include <vector>

#if defined(ESP32)
bool IRAM_ATTR schedule_function(const std::function<void(void)> &fn);
void run_scheduled_functions();
#endif

#if DEBUG_LOOP_FUNCTIONS
#    define LOOP_FUNCTION_ADD_ARG(callback, arg) LoopFunctions::add(callback, arg, __BASENAME_FILE__, __LINE__)
#    define LOOP_FUNCTION_ADD(callback)          LoopFunctions::add(callback, __BASENAME_FILE__, __LINE__)
#    define LOOP_FUNCTIONS_DEBUG_ARGS            , const char *source, uint32_t line
#    define LOOP_FUNCTIONS_DEBUG_ARGS_PASS       , source, line
#else
#    define LOOP_FUNCTION_ADD_ARG(callback, arg) LoopFunctions::add(callback, arg)
#    define LOOP_FUNCTION_ADD(callback)          LoopFunctions::add(callback)
#    define LOOP_FUNCTIONS_DEBUG_ARGS
#    define LOOP_FUNCTIONS_DEBUG_ARGS_PASS
#endif

class LoopFunctions {
public:
    class Entry;

    using Callback = std::function<void(void)>;
    using CallbackPtr = void(*)(void);
    using FunctionsVector = std::vector<Entry>;

    struct CallbackId {
        constexpr CallbackId() : _id(nullptr) {}

        CallbackId(const void *id) : _id(id) {}
        CallbackId(const uint32_t id) : _id(reinterpret_cast<const void *>(id)) {}
        CallbackId(const CallbackPtr id) : _id(reinterpret_cast<const void *>(id)) {}

        operator CallbackPtr() const {
            return reinterpret_cast<CallbackPtr>(_id);
        }

        operator uint32_t() const {
            return reinterpret_cast<uint32_t>(_id);
        }

        operator int32_t() const {
            return reinterpret_cast<int32_t>(_id);
        }

        bool operator==(const void *value) const {
            return _id == value;
        }

        bool operator!=(const void *value) const {
            return _id != value;
        }

        bool operator==(const int value) const {
            return _id == reinterpret_cast<const void *>(value);
        }

        bool operator!=(const int value) const {
            return _id != reinterpret_cast<const void *>(value);
        }

    private:
        const void *_id;
    };

    class Entry {
    public:
        Entry(Callback pCallback, CallbackPtr pCallbackPtr, bool pDeleteCallback) : callback(pCallback), callbackPtr(pCallbackPtr), deleteCallback(pDeleteCallback) {}

        bool operator==(CallbackPtr value) const {
            return callbackPtr == value;
        }

        bool operator==(CallbackId value) const {
            return callbackPtr == value;
        }

        Callback callback;
        CallbackPtr callbackPtr;
        bool deleteCallback;

        #if DEBUG_LOOP_FUNCTIONS
            String _source;
            uint32_t _line;
        #endif
    };

    inline __attribute__((__always_inline__))
    static void clear() {
        _functions.clear();
    }

    static void add(Callback callback, CallbackPtr callbackPtr LOOP_FUNCTIONS_DEBUG_ARGS);  // for lambda functions, use any unique pointer as id

    inline __attribute__((__always_inline__))
    static void add(Callback callback, CallbackId id LOOP_FUNCTIONS_DEBUG_ARGS) {
        add(callback, static_cast<CallbackPtr>(id) LOOP_FUNCTIONS_DEBUG_ARGS_PASS);
    }

    inline __attribute__((__always_inline__))
    static void add(CallbackPtr callbackPtr LOOP_FUNCTIONS_DEBUG_ARGS) {  // for function pointers, the address of the function is used as id
        add(callbackPtr, callbackPtr LOOP_FUNCTIONS_DEBUG_ARGS_PASS);
    }

    // add(), remove(), size() and empty() are in LoopFunctions.cpp, the std::find() of each caller
    // was a separate copy
    static void remove(CallbackPtr callbackPtr);

    inline __attribute__((__always_inline__))
    static void remove(CallbackId id) {
        remove(static_cast<CallbackPtr>(id));
    }

    static size_t size();
    static bool empty();

    inline __attribute__((__always_inline__))
    static FunctionsVector &getVector() {
        return _functions;
    }

    inline __attribute__((__always_inline__))
    static bool callOnce(Callback callback) {
        return schedule_function(callback);
    }

private:
    static FunctionsVector _functions;
};

#if ESP32

extern std::vector<std::function<void(void)>> scheduled_functions;

inline void run_scheduled_functions()
{
    for(auto fn: scheduled_functions) {
        fn();
        #if defined(CONFIG_HEAP_POISONING_COMPREHENSIVE)
            heap_caps_check_integrity_all(true);
        #endif
    }
    scheduled_functions.clear();
}

#endif

#include <debug_helper_disable.h>
