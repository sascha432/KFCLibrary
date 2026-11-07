/**
 * Author: sascha_lammers@gmx.de
 */

#pragma once

#include <Arduino_compat.h>
#include <Print.h>
// #include <StreamWrapper.h>
#include <vector>
#include "section_defines.h"

#define __DEBUG_FUNCTION__                                  __FUNCTION__

#ifndef DEBUG_VT100_SUPPORT
#define DEBUG_VT100_SUPPORT                                 1
#endif

// file name without the path, GCC folds __builtin_strrchr on a string literal at compile time
constexpr const char *debug_helper_basename(const char *path) noexcept
{
    const char *base = path;
    if (const char *ptr = __builtin_strrchr(base, '/')) {
        base = ptr + 1;
    }
    if (const char *ptr = __builtin_strrchr(base, '\\')) {
        base = ptr + 1;
    }
    return base;
}

// offset of the file name in the path, the last '/' or '\'
constexpr size_t debug_helper_basename_offset(const char *path) noexcept
{
    size_t offset = 0;
    for (size_t i = 0; path[i]; i++) {
        if (path[i] == '/' || path[i] == '\\') {
            offset = i + 1;
        }
    }
    return offset;
}

#if defined(ESP8266)
// The file name in PROGMEM: debug_helper_basename(__FILE__) leaves a string literal in .rodata, which
// is DRAM on the ESP8266 (~1.3 KB for all files). The offset is a compile time constant and GCC only
// stores the file name of the PSTR(). Print it with "%s" (printf_P), it is not a RAM string.
#   define __BASENAME_FILE__                                (__extension__({ static constexpr size_t __basename_offset = debug_helper_basename_offset(__FILE__); PSTR(__FILE__) + __basename_offset; }))
#else
#   define __BASENAME_FILE__                                debug_helper_basename(__FILE__)
#endif

// prints the source position and invokes panic()
extern int ___debug_panic_at(const char *filename, int line, const char *function);

#define __DBG_panic_at()                                    ___debug_panic_at(__BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__)

#if DEBUG

extern const char ___debugPrefix[] PROGMEM;

enum class ValidatePointerType {
    P_HEAP = 0x01,
    P_STACK = 0x02,
    P_PROGMEM = 0x04,
    P_ALIGNED = 0x08,
    P_NULL = 0x10,
    P_NOSTRING = 0x20,
    P_HS = P_HEAP|P_STACK,
    P_HSU = P_HEAP|P_STACK|P_NOSTRING,
    P_HP = P_HEAP|P_PROGMEM,
    P_HPS = P_HEAP|P_STACK|P_PROGMEM,
    P_NPS = P_STACK|P_PROGMEM,
    P_NHS = P_HEAP|P_STACK|P_NULL,
    P_NHP = P_HEAP|P_PROGMEM|P_NULL,
    P_NHPS = P_HEAP|P_STACK|P_PROGMEM|P_NULL,
    P_ANPS = P_STACK|P_PROGMEM|P_NULL|P_ALIGNED,
    P_AHS = P_HEAP|P_STACK|P_ALIGNED,
    P_AHP = P_HEAP|P_PROGMEM|P_ALIGNED,
    P_AHPS = P_HEAP|P_STACK|P_PROGMEM|P_ALIGNED,
    P_APS = P_STACK|P_PROGMEM|P_ALIGNED,
    P_ANHS = P_HEAP|P_STACK|P_NULL|P_ALIGNED,
    P_ANHP = P_HEAP|P_PROGMEM|P_NULL|P_ALIGNED,
    P_ANHPS = P_HEAP|P_STACK|P_PROGMEM|P_NULL|P_ALIGNED,
};

void *__validatePointer(const void *ptr, ValidatePointerType type, const char *file, int line, const char *func);
String &__validatePointer(const String &str, ValidatePointerType type, const char *file, int line, const char *func);

template<typename _Ta>
inline _Ta *__validatePointer(const _Ta *ptr, ValidatePointerType type, const char *file, int line, const char *func) {
    return reinterpret_cast<_Ta *>(__validatePointer(reinterpret_cast<const void *>(ptr), type, file, line, func));
}

#define VP_HS                                       ValidatePointerType::P_HS
#define VP_HSU                                      ValidatePointerType::P_HSU
#define VP_HP                                       ValidatePointerType::P_HP
#define VP_HPS                                      ValidatePointerType::P_HPS
#define VP_PS                                       ValidatePointerType::P_PS
#define VP_NHS                                      ValidatePointerType::P_NHS
#define VP_NHP                                      ValidatePointerType::P_NHP
#define VP_NHPS                                     ValidatePointerType::P_NHPS
#define VP_NPS                                      ValidatePointerType::P_NPS
#define __DBG_validatePointer(ptr, type)            __validatePointer(ptr, type, __BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__)
#define __DBG_validatePointerCheck(ptr, type)       __validatePointer(ptr, type, __BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__)

// call in setup, after initializing the output stream
#define DEBUG_HELPER_INIT()                                 DebugContext::__state = DEBUG_HELPER_STATE_DEFAULT;
#define DEBUG_HELPER_SILENT()                               DebugContext::__state = DEBUG_HELPER_STATE_DISABLED;
#define DEBUG_HELPER_PUSH_STATE()                           auto __debug_helper_state = DebugContext::__state;
#define DEBUG_HELPER_POP_STATE()                            DebugContext::__state = __debug_helper_state;

#ifndef DEBUG_HELPER_STATE_DEFAULT
#define DEBUG_HELPER_STATE_DEFAULT                          DEBUG_HELPER_STATE_ACTIVE
#endif

#define DEBUG_HELPER_STATE_DISABLED                         0
#define DEBUG_HELPER_STATE_ACTIVE                           1

#if DEBUG_INCLUDE_SOURCE_INFO
#define DEBUG_HELPER_POSITION                               __BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__
#else
#define DEBUG_HELPER_POSITION
#endif

#if DEBUG_VT100_SUPPORT

#define __vt100_code_reset                                  "m"
#define __vt100_code_bold                                   "1;"
#define __vt100_code_yellow                                 "33m"
#define __vt100_code_bold_red                               "1;31m"
#define __vt100_code_bold_green                             "1;32m"
#define __vt100_code_bold_cyan                              "1;36m"

#define _VT100_STR(name)                                    __vt100_code_##name
#define _VT100(name)                                        "\033[" _VT100_STR(name)

#else

#define _VT100(...)                                         ""

#endif

#define __DBG_newline                                       "\n"

// the debug prints and asserts call one function each (debug_helper.cpp) that prints the prefix, the
// message and flushes the output - inlined at every call site it was ~75 byte per print and ~230 byte
// per assert. The arguments are only evaluated if the debug output is active
#if DEBUG_INCLUDE_SOURCE_INFO
#   define ___DEBUG_PRINT_POS                               __BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__
#else
#   define ___DEBUG_PRINT_POS                               nullptr, 0, nullptr
#endif

int ___debug_prefix_at(const char *file, int line, const char *function);
int ___debug_print_at(const char *file, int line, const char *function, const __FlashStringHelper *message);
int ___debug_printf_at(const char *file, int line, const char *function, const char *format, ...) __attribute__((format(printf, 4, 5)));
int ___debug_printf_P_at(const char *file, int line, const char *function, PGM_P format, ...) __attribute__((format(printf, 4, 5)));
bool ___debug_assert_at(const char *file, int line, const char *function, const __FlashStringHelper *condition);
bool ___debug_assertf_at(const char *file, int line, const char *function, const __FlashStringHelper *condition, PGM_P format, ...) __attribute__((format(printf, 5, 6)));

// regular debug functions
#define __DBG_print(arg)                                    (isDebugContextActive() ? ___debug_print_at(___DEBUG_PRINT_POS, F(arg __DBG_newline)) : 0)
#define __DBG_printf(fmt, ...)                              debug_printf(PSTR(fmt __DBG_newline), ##__VA_ARGS__)
#define __DBG_printf_E(fmt, ...)                            debug_printf(PSTR(_VT100(bold_red) fmt _VT100(reset) __DBG_newline), ##__VA_ARGS__)
#define __DBG_printf_W(fmt, ...)                            debug_printf(PSTR(_VT100(yellow) fmt _VT100(reset) __DBG_newline), ##__VA_ARGS__)
#define __DBG_printf_N(fmt, ...)                            debug_printf(PSTR(_VT100(bold_green) fmt _VT100(reset) __DBG_newline), ##__VA_ARGS__)
#define __DBG_println()                                     (isDebugContextActive() ? ___debug_print_at(___DEBUG_PRINT_POS, F(__DBG_newline)) : 0)
#define __DBG_panic(fmt, ...)                               (DEBUG_OUTPUT.printf_P(PSTR(_VT100(bold_red) fmt _VT100(reset) __DBG_newline), ##__VA_ARGS__) && __DBG_panic_at())
#define __DBG_assert(cond)                                  (!(cond) ? (isDebugContextActive() && ___debug_assert_at(___DEBUG_PRINT_POS, F(_STRINGIFY(cond)))) : false)
#define __DBG_assertf(cond, fmt, ...)                       (!(cond) ? (isDebugContextActive() && ___debug_assertf_at(___DEBUG_PRINT_POS, F(_STRINGIFY(cond)), PSTR(fmt), ##__VA_ARGS__)) : false)
#define __DBG_assert_panic(cond, fmt, ...)                  (__DBG_assert(cond) ? __DBG_panic(fmt, ##__VA_ARGS__) : false)
#define __DBG_print_result(result)                          debug_print_result(result)
#define __DBG_printf_result(result, fmt, ...)               debug_printf_result(result, PSTR(fmt __DBG_newline), ##__VA_ARGS__)
#define __DBG_prints_result(result, to_string)              debug_prints_result(result, to_string)
#define __DBG_IF(...)                                       __VA_ARGS__
#define __DBG_N_IF(...)
#define __DBG_S_IF(a, b)                                    __DBG_IF(a)__DBG_N_IF(b)
#define __DBG_CALL(...) \
        __DBG_printf("calling '%s'", PSTR(_STRINGIFY(__VA_ARGS__))); \
        __VA_ARGS__; \
        __DBG_printf("returned '%s'", PSTR(_STRINGIFY(__VA_ARGS__)));

// memory management

#include "DebugContext.h"

// validate pointers from alloc
#if defined(ESP8266)

#include <mmu_iram.h>

#define ___IsValidStackPointer(ptr)                         ((uint32_t)ptr >= SECTION_HEAP_END_ADDRESS && (uint32_t)ptr <= SECTION_STACK_END_ADDRESS)
#define ___IsValidHeapPointer(ptr)                          ((uint32_t)ptr >= SECTION_HEAP_START_ADDRESS && (uint32_t)ptr < SECTION_DRAM_END_ADDRESS)
#define ___IsValidDRAMPointer(ptr)                          (mmu_is_dram(ptr))
// static RAM (data/rodata/bss) below the heap, it is valid RAM but neither heap nor stack.
// the window ends where the heap starts and the heap ends below the stack, so it never
// overlaps the stack region (dram0_0_seg = 0x3FFE8000..0x3FFFC000, the stacks are above it)
#define ___IsValidStaticRAMPointer(ptr)                     ((uint32_t)ptr >= SECTION_DRAM_START_ADDRESS && (uint32_t)ptr < SECTION_HEAP_START_ADDRESS)
#define ___IsValidIRAMPointer(ptr)                          (mmu_is_iram(ptr))
#define ___IsValidPROGMEMPointer(ptr)                       ((uint32_t)ptr >= SECTION_FLASH_START_ADDR(irom0_text) && (uint32_t)ptr < SECTION_FLASH_END_ADDR(irom0_text))
#define ___IsValidPointer(ptr)                              (___IsValidHeapPointer(ptr) || ___IsValidPROGMEMPointer(ptr))
#define ___isValidPointerAlignment(ptr)                     (((uint32_t)ptr & 0x03) == 0)

#else

#define ___IsValidStackPointer(ptr)                         true
#define ___IsValidHeapPointer(ptr)                          true
#define ___IsValidDRAMPointer(ptr)                          true
#define ___IsValidStaticRAMPointer(ptr)                     true
#define ___IsValidIRAMPointer(ptr)                          true
#define ___IsValidPROGMEMPointer(ptr)                       true
#define ___IsValidPointer(ptr)                              true
#define ___isValidPointerAlignment(ptr)                     true

#endif

#define __DBG_check_alloc(ptr, allow_null)                  __DBG_assertf((allow_null && ptr == nullptr) || (!allow_null && ptr != nullptr && ___IsValidHeapPointer(ptr)), "alloc=%08x", ptr)
#define __DBG_check_alloc_no_null(ptr)                      __DBG_check_alloc(ptr, false)
#define __DBG_check_alloc_null(ptr)                         __DBG_check_alloc(ptr, true)
#define __DBG_check_alloc_aligned(ptr)                      __DBG_assertf((ptr != nullptr) && ___isValidPointerAlignment(ptr), "not aligned=%08x", ptr)

// validate pointers to RAM or PROGMEM

#define __DBG_check_ptr_no_null(ptr)                        __DBG_assertf((ptr != nullptr) && ___IsValidPointer(ptr), "pointer=%08x", ptr)
#define __DBG_check_ptr_null(ptr)                           __DBG_assertf((ptr == nullptr) || ___IsValidPointer(ptr), "pointer=%08x", ptr)
#define __DBG_check_ptr(ptr, allow_null)                    __DBG_assertf((allow_null && ptr == nullptr) || (!allow_null && ptr != nullptr && ___IsValidPointer(ptr)), "pointer=%08x", ptr)

#define __DBG_function()                                    DebugContext::Guard guard(DebugContext_ctor());
#define __DBG_function_printf(fmt, ...)                     DebugContext::Guard guard(DebugContext_ctor(), PSTR(fmt), ##__VA_ARGS__);

// local functions that need to be activated by including debug_helper_[enable|disable].h
#define __LDBG_IF(...)
#define __LDBG_N_IF(...)                                    __VA_ARGS__
#define __LDBG_S_IF(a, b)                                   __LDBG_IF(a)__LDBG_N_IF(b)
#define __LDBG_panic(...)                                   __LDBG_IF(__DBG_panic(__VA_ARGS__))
#define __LDBG_printf(...)                                  __LDBG_IF(__DBG_printf(__VA_ARGS__))
#define __LDBG_printf_E(...)                                __LDBG_IF(__DBG_printf_E(__VA_ARGS__))
#define __LDBG_printf_W(...)                                __LDBG_IF(__DBG_printf_W(__VA_ARGS__))
#define __LDBG_printf_N(...)                                __LDBG_IF(__DBG_printf_N(__VA_ARGS__))
#define __LDBG_print(...)                                   __LDBG_IF(__DBG_print(__VA_ARGS__))
#define __LDBG_println(...)                                 __LDBG_IF(__DBG_println(__VA_ARGS__))
#define __LDBG_assert(...)                                  __LDBG_IF(__DBG_assert(__VA_ARGS__))
#define __LDBG_assertf(cond, fmt, ...)                      __LDBG_IF(__DBG_assertf(cond, fmt, ##__VA_ARGS__))
#define __LDBG_assert_panic(cond, fmt, ...)                 __LDBG_IF(__DBG_assert_panic(cond, fmt, ##__VA_ARGS__))
#define __LDBG_print_result(result, ...)                    __LDBG_S_IF(__DBG_print_result(result, ##__VA_ARGS__), result)
#define __LDBG_function()                                   __LDBG_IF(__DBG_function())
#define __LDBG_function_printf(fmt, ...)                    __LDBG_IF(__DBG_function_printf(fmt, ##__VA_ARGS__))

#define __LDBG_check_alloc(...)                             __LDBG_IF(__DBG_check_alloc(__VA_ARGS__))
#define __LDBG_check_alloc_no_null(...)                     __LDBG_IF(__DBG_check_alloc_no_null(__VA_ARGS__))
#define __LDBG_check_alloc_null(...)                        __LDBG_IF(__DBG_check_alloc_null(__VA_ARGS__))
#define __LDBG_check_alloc_aligned(...)                     __LDBG_IF(__DBG_check_alloc_aligned(__VA_ARGS__))
#define __LDBG_check_ptr(...)                               __LDBG_IF(__DBG_check_ptr(__VA_ARGS__))
#define __LDBG_check_ptr_no_null(...)                       __LDBG_IF(__DBG_check_ptr_no_null(__VA_ARGS__))
#define __LDBG_check_ptr_null(...)                          __LDBG_IF(__DBG_check_ptr_null(__VA_ARGS__))

// deprecated functions below

#if DEBUG_INCLUDE_SOURCE_INFO
#   if ESP32 && defined(CONFIG_HEAP_POISONING_COMPREHENSIVE)
#       define                                              __debug_prefix(stream, file, line) (stream.printf_P(___debugPrefix, millis(), file, line, ESP.getFreeHeap(), can_yield(), __DEBUG_FUNCTION__) + heap_caps_check_integrity_all(true))
#   else
#       define                                              __debug_prefix(stream, file, line) stream.printf_P(___debugPrefix, millis(), file, line, ESP.getFreeHeap(), can_yield(), __DEBUG_FUNCTION__)
#   endif
#else
#   define                                                  __debug_prefix(stream, file, line) stream.print(FPSTR(___debugPrefix))
#endif
#define debug_prefix()                                      debug_prefix_args(__BASENAME_FILE__, __LINE__)
#if DEBUG_INCLUDE_SOURCE_INFO
#   define debug_prefix_args(file, line)                    ___debug_prefix_at(file, line, __DEBUG_FUNCTION__)
#else
#   define debug_prefix_args(file, line)                    ___debug_prefix_at(nullptr, 0, nullptr)
#endif


static inline int DEBUG_OUTPUT_flush() {
    DEBUG_OUTPUT.flush();
    return 1;
}

#define isDebugContextActive()                              DebugContext::isActive(__BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__)
#define DebugContext_ctor()                                 DebugContext(DEBUG_HELPER_POSITION)
#define DebugContext_prefix(...)                            { if (isDebugContextActive()) { debug_prefix(); __VA_ARGS__; } }

// debug_print* macros return 0 if debugging is disabled or >=1, basically the length of the data that was sent + 1
#define debug_print(msg)                                    (isDebugContextActive() ? (debug_prefix() + DEBUG_OUTPUT.print(msg) + DEBUG_OUTPUT_flush()) : 0)
#define debug_println(...)                                  (isDebugContextActive() ? (debug_prefix() + DEBUG_OUTPUT.println(__VA_ARGS__) + DEBUG_OUTPUT_flush()) : 0)
#define debug_printf(fmt, ...)                              (isDebugContextActive() ? ___debug_printf_at(___DEBUG_PRINT_POS, fmt, ##__VA_ARGS__) : 0)
#define debug_printf_P(fmt, ...)                            (isDebugContextActive() ? ___debug_printf_P_at(___DEBUG_PRINT_POS, fmt, ##__VA_ARGS__) : 0)

// Print::println(result) must be possible
#define debug_print_result(result)                          DebugContext_ctor().printResult(result)
// to_string needs to convert result to a value that can be passed to (const String &) ...
#define debug_prints_result(result, to_string)              DebugContext_ctor().printsResult(result, to_string(result))
#define debug_printf_result(result, fmt, ...)               DebugContext_ctor().printfResult(result, fmt, #__VA_ARGS__)

#define __DBG_store_position()                              DebugContext::__store_pos(std::move(DebugContext_ctor()))

#define __SDBG_printf(fmt, ...)                             ::printf(PSTR(fmt "\n"), ##__VA_ARGS__);

#define IF_DEBUG(...)                                       __DBG_IF(__VA_ARGS__)
#define _IF_DEBUG(...)                                      __LDBG_IF(__VA_ARGS__)

#define _debug_print(...)                                   _IF_DEBUG(debug_print(__VA_ARGS__))
#define _debug_println(...)                                 _IF_DEBUG(debug_println(__VA_ARGS__))
#define _debug_printf(...)                                  _IF_DEBUG(debug_printf(__VA_ARGS__))
#define _debug_printf_P(...)                                _IF_DEBUG(debug_printf_P(__VA_ARGS__))
#define _debug_print_result(result)                         _IF_DEBUG(debug_print_result(result))
#define __SLDBG_printf(...)                                 _IF_DEBUG(__SDBG_printf(__VA_ARGS__))
#define __SLDBG_panic(...)                                  _IF_DEBUG(__SDBG_printf(__VA_ARGS__); panic();)

#if DEBUG_INCLUDE_SOURCE_INFO
#define DEBUG_SOURCE_ARGS                                   const char *_debug_filename, int _debug_lineno, const char *_debug_function,
#define DEBUG_SOURCE_ADD_ARGS                               __BASENAME_FILE__, __LINE__, __DEBUG_FUNCTION__,
#define DEBUG_SOURCE_PASS_ARGS                              _debug_filename, _debug_lineno, _debug_function,
#define DEBUG_SOURCE_APPEND_ARGS                            , _debug_filename, _debug_lineno, _debug_function
#define DEBUG_SOURCE_FORMAT                                 " (%s:%u@%s)"
#else
#define DEBUG_SOURCE_ARGS
#define DEBUG_SOURCE_ADD_ARGS
#define DEBUG_SOURCE_PASS_ARGS
#define DEBUG_SOURCE_APPEND_ARGS
#define DEBUG_SOURCE_FORMAT
#endif


#else

#define __DBG_validatePointer(ptr, ...)                     ptr
#define __DBG_validatePointerCheck(ptr, ...)                ;

// call in setup, after initializing the output stream

#define DEBUG_HELPER_INIT()                                 ;
#define DEBUG_HELPER_SILENT()                               ;
#define DEBUG_HELPER_PUSH_STATE()                           ;
#define DEBUG_HELPER_POP_STATE()                            ;
#define debug_print(...)                                    ;
#define debug_println(...)                                  ;
#define debug_printf(...)                                   ;
#define debug_printf_P(...)                                 ;
#define debug_wifi_diag()                                   ;
#define debug_prefix(...)                                   ;
#define debug_print_result(result)                          result
#define IF_DEBUG(...)
#define _IF_DEBUG(...)
#define _debug_print_result(result)                         result
#define DEBUG_SOURCE_ARGS
#define DEBUG_SOURCE_ADD_ARGS
#define DEBUG_SOURCE_PASS_ARGS
#define DEBUG_SOURCE_APPEND_ARGS
#define DEBUG_SOURCE_FORMAT

// new functions

#define isDebugContextActive()                              false
#define DebugContext_prefix(...)

#define __DBG_print(...)                                    ;
#define __DBG_printf(...)                                   ;
#define __DBG_println()                                     ;
#define __DBG_printf_E(...)                                 ;
#define __DBG_printf_W(...)                                 ;
#define __DBG_printf_N(...)                                 ;
#define __DBG_panic(...)                                    ;
#define __DBG_assert(...)                                   ;
#define __DBG_assertf(...)                            ;
#define __DBG_assert_panic(...)                             ;
#define __DBG_print_result(result, ...)                     result
#define __DBG_IF(...)

#define __LDBG_IF(...)
#define __LDBG_N_IF(...)                                    __VA_ARGS__
#define __LDBG_S_IF(a, b)                                   b
#define __LDBG_panic(...)                                   ;
#define __LDBG_printf(...)                                  ;
#define __LDBG_print(...)                                   ;
#define __LDBG_println(...)                                 ;
#define __LDBG_printf_E(...)                                ;
#define __LDBG_printf_W(...)                                ;
#define __LDBG_printf_N(...)                                ;
#define __LDBG_assert(...)                                  ;
#define __LDBG_assertf(...)                           ;
#define __LDBG_assert_panic(...)                            ;
#define __LDBG_print_result(result, ...)                    result

#define __LDBG_check_alloc(...)                             ;
#define __LDBG_check_alloc_no_null(...)                     ;
#define __LDBG_check_alloc_null(...)                        ;
#define __LDBG_check_alloc_aligned(...)                     ;
#define __LDBG_check_ptr(...)                               ;
#define __LDBG_check_ptr_no_null(...)                       ;
#define __LDBG_check_ptr_null(...)                          ;

#define __SLDBG_printf(...)                                 ;
#define __SLDBG_panic(...)                                  ;

#define __DBG_CALL(...)                                      __VA_ARGS__;

#endif

// measure time and print duration when the scope is exited
struct DebugMeasureTimer {
    DebugMeasureTimer(PGM_P name) : _name(name), _start(micros()) {
    }
    ~DebugMeasureTimer() {
        uint32_t dur = micros() - _start;
        DEBUG_OUTPUT.printf_P(PSTR("D%09u %s: %uus\n"), millis(), _name, dur);
    }
    PGM_P _name;
    uint32_t _start;
};

#include "debug_helper_enable.h"
