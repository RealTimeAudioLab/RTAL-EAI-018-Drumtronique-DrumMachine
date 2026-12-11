#!/usr/bin/env python3
"""Static SEQ geometry check, not a real LVGL render. All rects in panel coordinates."""
from pathlib import Path
import re
src=(Path(__file__).resolve().parents[1]/'DT_SeqUI.cpp').read_text()
def get(name):
    return src.split(name,1)[1]
def coords(fragment,parent):
    # Only literal button/label rectangles; repetitive root controls checked below.
    pattern=r'\b(btn|repeatBtn|label)\('+parent+r',"([^"]*)",\s*(\d+),\s*(\d+),\s*(\d+)(?:,\s*(\d+))?'
    return [(name,int(x),int(y),int(w),int(h) if kind in ('btn','repeatBtn') else 17) for kind,name,x,y,w,h in re.findall(pattern,fragment)]
def verify(items,name):
    for title,x,y,w,h in items:
        assert x>=0 and y>=0 and x+w<=480 and y+h<=272, (name,title,x,y,w,h)
    for i,(a,x,y,w,h) in enumerate(items):
        for b,X,Y,W,H in items[i+1:]:
            assert not (x<X+W and X<x+w and y<Y+H and Y<y+h), (name,a,b)
    print('PASS:',name,len(items),'control/label rectangles within display, no pairwise overlap')
root=src.split('void dtSeqUIOpen(lv_obj_t*root)',1)[1].split('bool dtSeqUIRefresh()',1)[0]
items=coords(root,'panel')
assert '5+i*47,71,43,32' in root and '5+i*42,107,38,27' in root and '5+(i%8)*59,138+(i/8)*44,55,40' in root
items += [(f'Track {i}',5+i*47,71,43,32) for i in range(10)]
items += [(f'Var {i}',5+i*42,107,38,27) for i in range(4)]
items += [(f'Step {i}',5+(i%8)*59,138+(i//8)*44,55,40) for i in range(16)]
verify(items,'SEQ root')
# The complete navigation is centered in the gap D..MUTE (169..295).
left=next(x for title,x,y,w,h in items if title=='<')
right=next(x+w for title,x,y,w,h in items if title=='>')
assert left-169==295-right==13
assert 'label(panel,"",210,113,44)' in root
assert 'lv_obj_set_style_text_align(pageLabel,LV_TEXT_ALIGN_CENTER,0)' in root
print('PASS: page navigation centered, equal 13 px outer gaps, centered label')
# Option panels have separate branches; title uses a ternary expression, so add explicitly.
opts=src.split('void openSeqOptions(uint8_t mode){',1)[1].split('void mainEvent(',1)[0]
common=[('title',7,8,265,17),('BACK',380,3,95,31)]
menu=opts.split('if(mode==3){',1)[1].split('return;}',1)[0]
verify(common+coords(menu,'seqOptions'),'SEQ MENU')
body=opts.split('if(mode==1){',1)[1]
setup,step=body.split(' }else{',1)
common += [('PLAY',280,3,95,31),('status',7,228,466,17)]
verify(common+coords(setup,'seqOptions'),'SEQ SETUP')
verify(common+coords(step.split(' }\n optNotice',1)[0],'seqOptions'),'STEP EDIT')

# Song browser: dedicated full-width preview above slot and actions.
song=src.split('void openSong(){',1)[1].split('void managerEvent',1)[0]
assert '72+i*31,210,28' in song
verify(coords(song,'songPanel')+[(f'Song row {i}',5,72+i*31,210,28) for i in range(4)],'SONG browser')

manager=src.split('void openMgr(){',1)[1].split('const char *lockNames',1)[0]
verify(coords(manager,'mgr'),'PATTERN MANAGER')
for panel,fragment,callback in [('mgr',manager,'patternBrowseEvent'),('songPanel',song,'songBrowseEvent')]:
    for arrow,direction in [('<',-1),('>',1)]:
        assert re.search(r'repeatBtn\('+panel+r',"'+arrow+r'",[\d,]+,'+callback+','+str(direction)+r'\)',fragment), (panel,arrow)
print('PASS: all four browse arrows use press/repeat helper')
