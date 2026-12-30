#!/usr/bin/env python3
"""Emit a native regression for the production handheld-resolution policy."""
from pathlib import Path
import sys
text = (Path(__file__).resolve().parents[1] / "front_android.c").read_text(encoding="utf-8")
start = text.index("static uint64_t handheld_game_res(")
end = text.index("\nuint64_t front_game_res(", start)
body = text[start:end]
harness = r'''#include <stdint.h>
#include <math.h>
#include <assert.h>
#include <stdio.h>
''' + body + r'''
static void check(double a,int full,unsigned w,unsigned h){uint64_t r=handheld_game_res(a,full);assert((unsigned)r==w);assert((unsigned)(r>>32)==h);}
int main(void){
 check(5.0/3,1,1280,768);check(4.0/3,1,1280,960);check(16.0/9,1,1280,720);
 check(20.0/9,1,1600,720);check(5.0/3,0,1280,720);check(20.0/9,0,1600,720);
 check(0,1,1280,720);check(NAN,1,1280,720);
 puts("Handheld UI minimum, aspect preservation and unchanged wide/letterbox modes PASS");
}
'''
Path(sys.argv[1]).write_text(harness, encoding="utf-8")
