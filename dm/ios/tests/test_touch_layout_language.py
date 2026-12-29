import json, re, sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'ios/tools'))
import touch_layout as layout

out, _ = layout._custom_page('"name": "VideoOptionsPanel", "name": "OptionsTable"')
page = json.loads(re.sub(r',\s*([}\]])', r'\1', out))
nodes = {}
def walk(node):
    if isinstance(node, dict):
        if 'name' in node:
            assert node['name'] not in nodes, node['name']
            nodes[node['name']] = node
        for child in node.values():
            walk(child)
    elif isinstance(node, list):
        for child in node:
            walk(child)
walk(page)

# （勾选框后缀，控件名后缀，文字键，行号，最小文字框宽）
opts = (('en', 'En', 'dmCustomLangEnOpt', 0, 196), ('pl', 'Pl', 'dmCustomLangPlOpt', 0, 250))
for key, cap, label, _, _ in opts:
    box = nodes['TouchCustom_lang_' + key]
    assert box['type'] == 'ToggleButtonWidget', key
    assert box['fields']['onClickMessage'].endswith('TouchCustom_lang_' + key), key
    assert nodes['TouchCustomLang%s_Text' % cap]['fields']['text'] == '@' + label, key
    assert nodes['TouchCustomLangHint%s' % cap]['fields']['text'] == '@dmCustomLangHint' + cap, key
    assert nodes['TouchCustomLangHint%s' % cap]['fields']['rect']['x'] > 10000, 'hint starts off screen and the host moves it'
# 每项勾选框在前、字在后（字在勾选框右边 10）；同一行从左到右不重叠，全在各行勾选框那一列的右沿（1385）以内
# 文字框宽：实宽按俄语界面真包截图量（中文 99、English 166、Español 178、Русский 188；한국어按字体同比约 136，
# Português 按重音字母同比约 260），框比实宽多 30 不折行（180 宽时 English 折成「Englis h」）
for row in (0, 1):
    right = 0
    for key, cap, _, r, minw in (o for o in opts if o[3] == row):
        t = nodes['TouchCustomLang%s_Text' % cap]['fields']['rect']
        b = nodes['TouchCustom_lang_' + key]['fields']['rect']
        assert t['width'] >= minw, (key, t)
        assert b['x'] >= right, (key, b)
        assert t['x'] == b['x'] + 80, (key, b, t)
        assert t['y'] == b['y'], (key, b, t)
        right = t['x'] + t['width']
    assert right <= 1385, (row, right)
# Both supported languages share one row; removed language widgets must be absent.
for key in ('zh', 'es', 'ru', 'ko', 'pt'):
    assert 'TouchCustom_lang_' + key not in nodes, key
assert nodes['TouchCustom_lang_en']['fields']['rect']['y'] == nodes['TouchCustom_lang_pl']['fields']['rect']['y']
lab = nodes['TouchCustom_lang_Text']['fields']
assert lab['text'] == '' and lab['rect']['x'] == 0 and lab['rect']['width'] >= 1385, lab
host = (root / 'host/dm_custom.c').read_text()
boxes = re.findall(r'"(TouchCustom_lang_[a-z]+)"', re.search(r'k_lang_box\[LANG_N\].*?=\s*\{(.*?)\}', host, re.S)[1])
assert boxes == ['TouchCustom_lang_' + k for k, _, _, _, _ in opts], boxes
hints = re.findall(r'"(TouchCustomLangHint[A-Za-z]+)"', re.search(r'k_lang_hint\[LANG_N\].*?=\s*\{(.*?)\}', host, re.S)[1])
assert hints == ['TouchCustomLangHint' + cap for _, cap, _, _, _ in opts], hints
assert re.search(r'#define LANG_N 2\b', host), 'LANG_N must be 2'
# 自定义页里每个「@键」都要在中英表里，否则游戏显示「丢失字符串」（#235：#224 加了葡语这一项，表里却漏了 dmCustomLangPtOpt 与 dmCustomLangHintPt）
# Every "@key" on the Custom page must be in the string table, or the game shows "missing string" (#235: #224 added the Portuguese option
# but left dmCustomLangPtOpt and dmCustomLangHintPt out of the table)
import dm_i18n
table = {row[0] for row in dm_i18n.rows()}
refs = set(re.findall(r'"@(dm[A-Za-z0-9_]+)"', out))
assert refs and not refs - table, sorted(refs - table)
print('PASS touch layout language row: English/Polish radio in one row, labels, hints, checkbox column and host order; %d Custom page keys all in the string table' % len(refs))
