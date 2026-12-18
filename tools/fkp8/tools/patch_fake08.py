#!/usr/bin/env python3
"""Changes made to fake-08 for the FunKey S single-game OPKs (run once on a clean copy).
1. pause menu: "exit game" quits (no menu / settings carts)
2. _draw can be skipped when the FunKey is running late (__fk_skip), like PICO-8 does
3. cartdata (saves) is written to the card within 2 s of a dset(), not only on exit
4. the log file is off unless built with -DFK_LOG=1"""
import sys, pathlib
root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else 'fake08') / 'source'

def sub(path, old, new, count=1):
    p = root / path; s = p.read_text()
    if new in s: return  # already done
    assert s.count(old) == count, (path, old[:50], s.count(old))
    p.write_text(s.replace(old, new))

sub('p8GlobalLuaFunctions.h',
    '    {"reset cart", __resetcart},\n    {"exit to menu", __loaddefaultcart},\n    {"exit to settings", __loadsettingscart}\n',
    '    {"reset cart", __resetcart},\n    {"exit game", __fk_exit}\n')
sub('p8GlobalLuaFunctions.h',
    '                if _draw then\n                    _draw()\n                    flip()',
    '                if _draw then\n                    if not __fk_skip() then _draw() end\n                    flip()')
sub('p8GlobalLuaFunctions.h', '    t["▥"] = 0x5555.8\n    return t;\n',
    '    t["▥"] = 0x5555.8\n    t.__fk_skip = __fk_skip -- FunKey: the glue code runs in the sandbox\n    return t;\n')
sub('vm.cpp', '#include "p8GlobalLuaFunctions.h"\n',
    '#include "p8GlobalLuaFunctions.h"\n\n// FunKey host (fk_host.cpp)\nint fk_lua_exit(lua_State *L);\nint fk_lua_skip(lua_State *L);\nstatic bool fk_cartdata_dirty = false;\n')
sub('vm.cpp', '    lua_register(luaState, "__resetcart", resetcart);\n',
    '    lua_register(luaState, "__resetcart", resetcart);\n    lua_register(luaState, "__fk_exit", fk_lua_exit);\n    lua_register(luaState, "__fk_skip", fk_lua_skip);\n')
sub('vm.cpp', 'void Vm::vm_dset(uint8_t n, fix32 value){\n    if (n < 64) {\n        vm_poke4(0x5e00 + 4 * n, value);\n',
    'void Vm::vm_dset(uint8_t n, fix32 value){\n    if (n < 64) {\n        vm_poke4(0x5e00 + 4 * n, value);\n        fk_cartdata_dirty = true;\n')
sub('vm.cpp', '    lua_pop(_luaState, 1);\n\n    // Process any queued cart change (from reset, load, etc.)\n',
    '    lua_pop(_luaState, 1);\n\n    // FunKey: write saves soon after dset(), so a flat battery or a crash loses little\n'
    '    if (fk_cartdata_dirty && (_picoFrameCount % 120) == 0 && _currentCartdataKey.length() > 0) {\n'
    '        fk_cartdata_dirty = false;\n        _host->saveCartData(_currentCartdataKey, getSerializedCartData());\n    }\n\n'
    '    // Process any queued cart change (from reset, load, etc.)\n')
sub('logger.cpp', '#define LOGGER_ENABLED true\n\n#define PRINT_TO_CONSOLE true\n',
    '#ifndef FK_LOG\n#define FK_LOG 0\n#endif\n#define LOGGER_ENABLED FK_LOG\n\n#define PRINT_TO_CONSOLE FK_LOG\n')
print('patched', root)
