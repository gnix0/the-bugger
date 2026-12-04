#ifndef THE_BUGGER_SYMBOL_ADAPTERS_H
#define THE_BUGGER_SYMBOL_ADAPTERS_H

#include "model/symbol_browser.h"
#include "model/native_watch.h"
#include "model/memory.h"
#include "model/code.h"
#include "model/breakpoints.h"

/* Metadata-only adapters over an explicitly established native main-image
 * profile. Empty/unavailable evidence fails closed. They add no operation,
 * expression fallback, automatic refresh or general Memory permission. Browser
 * callback ownership outlives each active consumer and its retired requests. */
TbNativeWatchAdapter_t tb_symbol_native_watch_adapter(TbSymbolBrowser_t *browser);
TbMemoryNativeAdapter_t tb_symbol_native_memory_adapter(TbSymbolBrowser_t *browser);
TbNativeCodeAdapter_t tb_symbol_native_code_adapter(TbSymbolBrowser_t *browser);
TbNativeBreakAdapter_t tb_symbol_native_break_adapter(TbSymbolBrowser_t *browser);

#endif // THE_BUGGER_SYMBOL_ADAPTERS_H
