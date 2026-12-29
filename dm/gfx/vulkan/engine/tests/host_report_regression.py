"""Emit a CPU regression using production report/epoch code; no GPU or game data.
Usage: python host_report_regression.py OUTPUT.cpp; compile and run OUTPUT.cpp.
"""
from pathlib import Path
import re,sys
from texture_cache_regression import balanced
root=Path(__file__).resolve().parent.parent
s=(root/'xbg_game.cpp').read_text(encoding='utf-8')
retire=balanced(s,s.index('void retire_slot('))
assert retire.index('vkWaitForFences') < retire.index('if(r.ts)') < retire.index('r.ts_known=true') < retire.index('resolve_known_reports()')
report=balanced(s,s.index('case OP_REPORT_COUNTER:'))
host=balanced(report,report.index('if(!timestamp_bits)'))
assert 'host_report_sync || ab_off("hostreports")' in host
assert 'pending_reports.push_back' in host and '&slot,VK_NULL_HANDLE,0,0,false' in host
assert host.index('end_occlusion_query()') < host.index('pending_reports.push_back')
assert 'timestamp_query(' not in host and 'vkCmdWriteTimestamp' not in host
state=s[s.index('struct EpochQuery {'):s.index('// Timestamp-less queues')]
functions='\n'.join(balanced(s,re.search(r'^void '+name+r'\([^;]*?\)\s*\{',s,re.M).start()) for name in ('write_report','resolve_known_reports'))
nvn=(root/'../../nvn/include/nvn.h').resolve().read_text(encoding='utf-8')
data=re.search(r'typedef struct\s*\{[^{}]*\}\s*NVNcounterData;',nvn)[0]
harness=r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <vector>
#include <algorithm>
using VkQueryPool=uint64_t;
constexpr unsigned NVN_COUNTER_TYPE_TIMESTAMP=0,NVN_COUNTER_TYPE_SAMPLES_PASSED=1;
unsigned timestamp_bits=0;
struct {struct {double timestampPeriod=2.0;} limits;} properties;
uint64_t samples_reports=0,samples_reported=0,clock_ns=0;
uint64_t timing_clock(){return clock_ns+=625;}
void snapshot_invalidate(uint64_t,size_t){}
namespace evguard {struct EngineRead {EngineRead(void*,size_t){}};}
'''+data+'\n'+state+'\n'+functions+r'''
int main(){
 int a=1,b=2;NVNcounterData ra{111,222},rb{333,444};
 epochs[0].q.push_back({&a,0,0,5,false});
 epochs[0].q.push_back({&b,0,1,7,false});
 pending_reports.push_back({uint64_t(&ra),1,0,1,&a,0,0,0,false});
 pending_reports.push_back({uint64_t(&rb),1,0,2,&b,0,0,0,false});
 resolve_known_reports();assert(ra.counter==111 && rb.counter==333 && clock_ns==0);
 // Later slot finishes first: publication must still wait for the earlier report.
 epochs[0].q[1].known=true;pending_reports[1].ts_known=true;
 resolve_known_reports();assert(ra.counter==111 && rb.counter==333 && clock_ns==0);
 epochs[0].q[0].known=true;pending_reports[0].ts_known=true;
 resolve_known_reports();
 assert(ra.counter==5 && rb.counter==12);
 assert(ra.timestamp==12 && rb.timestamp==24);
 assert(pending_reports.empty() && epochs[0].q.empty());
 assert(samples_reports==2 && samples_reported==17);
 // A new epoch must not discard an older pending report.
 NVNcounterData rc{91,92};counter_epoch=1;
 epochs[1].q.push_back({&a,0,0,3,false});
 pending_reports.push_back({uint64_t(&rc),1,1,1,&a,0,0,0,false});
 counter_epoch=2;resolve_known_reports();assert(epochs.count(1) && rc.counter==91);
 epochs[1].q[0].known=true;pending_reports[0].ts_known=true;resolve_known_reports();
 assert(rc.counter==3 && rc.timestamp==36 && !epochs.count(1));
 // Hardware timestamp masking/conversion still uses the GPU value, not the host clock.
 timestamp_bits=8;NVNcounterData rt{91,92};uint64_t before=clock_ns;
 write_report({uint64_t(&rt),0,2,0,&a,1,0,0x1ff,true});
 assert(rt.counter==0 && rt.timestamp==9 && clock_ns==before);
 puts("PASS: production report FIFO, late slot completion, real occlusion prefixes, epoch lifetime, host timestamps and hardware conversion");
}
'''
Path(sys.argv[1]).write_text(harness,encoding='utf-8',newline='\n')
print('PASS: report recording/retirement source gates; emitted CPU regression')
