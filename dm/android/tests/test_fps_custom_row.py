from pathlib import Path
import ast,re,types
root=Path(__file__).resolve().parents[2]
c=(root/'host/dm_custom.c').read_text(encoding='utf-8')
layout=(root/'ios/tools/touch_layout.py').read_text(encoding='utf-8')
assignment=next(n for n in ast.parse(layout).body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='_CUSTOM_KEYS' for t in n.targets))
for voice in (False,True):
    def active(body):
        return re.sub(r'#if VOICE_ROW(.*?)#endif',lambda m:m[1] if voice else '',body,flags=re.S)
    keys=re.findall(r'"([^"\n]+)"',active(re.search(r'k_keys\[\] = \{(.*?)\};',c,re.S)[1]))
    defaults=list(map(int,re.findall(r'\b\d+\b',active(re.search(r'k_def\[NK\] = \{(.*?)\};',c,re.S)[1]))))
    env=types.SimpleNamespace(environ={'MOVIE_FFMPEG':'1'} if voice else {})
    rows=eval(compile(ast.Expression(assignment.value),'<custom rows>','eval'),{'os':env})
    assert keys==['lang',*rows] and len(keys)==len(defaults)
    assert keys[20+voice]=='handheld' and keys[21+voice]=='fps_hud'
    assert defaults[21+voice]==0
print('PASS custom row/key/default alignment, existing row indices and both voice configurations')
