"""Emit a CPU-only regression of the production one-shot profile request.
Usage: python test_cpu_profile_request.py OUTPUT.cpp; compile and run on Android.
"""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'gfx/vulkan/engine/tests'))
from texture_cache_regression import balanced
s=(root/'android/vulkan_present.cpp').read_text(encoding='utf-8')
helper=balanced(s,s.index('void arm_startup_cpu_profile()'))
assert helper.index('std::remove')<helper.index('xbg_game_profile_cpu(')
harness=r'''
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <string>
#include <unistd.h>
#include <sys/stat.h>
std::string shader_path="/data/local/tmp/d2r-profile-request-tests/shaders";
static unsigned calls;static uint64_t armed_first;static uint32_t armed_count;
void vlog(const char*,...){}
int xbg_game_profile_cpu(uint64_t f,uint32_t n){++calls;armed_first=f;armed_count=n;return 0;}
'''+helper+r'''
int main(){
 const char *dir="/data/local/tmp/d2r-profile-request-tests",*file="/data/local/tmp/d2r-profile-request-tests/gfx-cpu-profile";
 mkdir(dir,0700);unlink(file);arm_startup_cpu_profile();assert(calls==0);
 const char *bad[]={"", "600", "0 60", "1000001 60", "600 0", "600 121", "-1 60", "600 -1", "600 60 extra", "garbage"};
 for(auto text:bad){FILE *f=fopen(file,"wb");assert(f);fputs(text,f);fclose(f);arm_startup_cpu_profile();assert(calls==0 && access(file,F_OK)!=0);}
 FILE *f=fopen(file,"wb");assert(f);fputs("600 60\n",f);fclose(f);
 arm_startup_cpu_profile();assert(calls==1 && armed_first==600 && armed_count==60 && access(file,F_OK)!=0);
 arm_startup_cpu_profile();assert(calls==1);
 f=fopen(file,"wb");assert(f);fputs("1 120 \n",f);fclose(f);arm_startup_cpu_profile();assert(calls==2 && armed_first==1 && armed_count==120);
 f=fopen(file,"wb");assert(f);fputs("600 60",f);fclose(f);chmod(dir,0500);arm_startup_cpu_profile();assert(calls==2 && access(file,F_OK)==0);chmod(dir,0700);unlink(file);
 puts("PASS: production startup profile request bounds, malformed input, consumption, one-shot and no-arm-on-delete-failure");
}
'''
Path(sys.argv[1]).write_text(harness,encoding='utf-8',newline='\n')
print('Profile request CPU regression emitted')
