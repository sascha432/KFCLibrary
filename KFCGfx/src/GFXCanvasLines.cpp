/**
* Author: sascha_lammers@gmx.de
*/

#if HAVE_KFCGFXLIB

#include <Arduino_compat.h>
#include "GFXCanvasConfig.h"
#include "HeapSelector.h"

#if DEBUG_GFXCANVAS
#include <debug_helper_enable.h>
#else
#include <debug_helper_disable.h>
#endif

#include "GFXCanvasLines.h"
#include "GFXCanvasStats.h"

// O3 for the code of this file only, not for the headers above
#pragma GCC push_options
#if !DEBUG_GFXCANVAS
#pragma GCC optimize ("O3")
#endif

using namespace GFXCanvas;

Lines::Lines() : _height(0), _lines(nullptr)
{
}

Lines::Lines(uHeightType height) : _height(height) //, _lines(new LineBuffer[height]())
{
    SELECT_IRAM();
    _lines = new LineBuffer[height]();
    assert(_lines != nullptr);
    #if DEBUG_GFXCANVAS_STATS_DETAILS
        if (_lines != nullptr) {
            stats.malloc++;
        }
    #endif
}

Lines::Lines(const Lines &lines) : Lines(lines._height)
{
    std::copy(lines.begin(), lines.end(), begin());
}

Lines::~Lines()
{
    if (_lines) {
        __DBG_ASTATS(
            stats.free++;
        );
        delete[] _lines;
    }
}

#pragma GCC pop_options

#endif
