#!/usr/bin/env python3
"""Emit a native regression for the production startup-mode selection.
Compile the result for Android and execute it on the target device.
"""
from pathlib import Path
import sys

source = Path(__file__).resolve().parents[2] / "host/hle_oe.c"
text = source.read_text(encoding="utf-8")
start = text.index("int dm_opmode(void)")
end = text.index("\n// ----------", start)
body = text[start:end]
harness = r'''#include <stdatomic.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
static _Atomic int g_opmode = -1;
static int handheld;
int dm_custom_get(const char *key) { (void)key; return handheld; }
''' + body + r'''
int main(void) {
 unsetenv("DM_OPMODE"); handheld=0; assert(dm_opmode()==1);
 handheld=1; assert(dm_opmode()==1);
 g_opmode=-1; assert(dm_opmode()==0);
 setenv("DM_OPMODE","1",1);g_opmode=-1;assert(dm_opmode()==1);
 setenv("DM_OPMODE","0",1);handheld=0;g_opmode=-1;assert(dm_opmode()==0);
 puts("display mode: default, restart latch, handheld and explicit override PASS");
}
'''
Path(sys.argv[1]).write_text(harness, encoding="utf-8")
