#ifndef THE_BUGGER_SYMBOL_DISCOVERY_INTERNAL_H
#define THE_BUGGER_SYMBOL_DISCOVERY_INTERNAL_H

#include "symbol/discovery.h"
#include "symbol/protocol.h"

TbSymbolOutcome_e tb_symbol_discovery_build_header(const unsigned char *input, size_t bytes,
    TbSymbolDiscoveryBuild_t *request);
TbSymbolOutcome_e tb_symbol_discovery_window_decode(const unsigned char *input, size_t bytes,
    TbSymbolDiscoveryWindow_t *request);
bool tb_symbol_discovery_receipt_encode(const TbSymbolDiscoveryReceipt_t *receipt, unsigned char *output);

#endif // THE_BUGGER_SYMBOL_DISCOVERY_INTERNAL_H
