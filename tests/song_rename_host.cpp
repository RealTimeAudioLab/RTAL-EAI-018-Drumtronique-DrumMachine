// Focused UI callback regression using fake LVGL objects, not a touch-driver test.
#include <cassert>
#include <map>
#include <string>
#include <vector>
#include <SD.h>
#include "../DT_SeqUI.cpp"
uint32_t mockMicros=0; FakeSD SD{};
namespace Board {bool sdReady(){return true;} void suppressTouchUntilReleased(uint32_t){} }
struct Obj {std::string text;std::vector<lv_obj_t*> children;};
static std::map<lv_obj_t*,Obj> objs;
static DTSystemView fakeSystem;static bool panicCalled=false;
void dtSystemView(DTSystemView &v){v=fakeSystem;}
void dtSystemReset(){fakeSystem.stats=DTPerfStats{};fakeSystem.audioDrops=fakeSystem.rtDrops=0;}
void dtPanic(bool hard){panicCalled=hard;}
static lv_event_code_t evtCode; static intptr_t evtId;
static lv_obj_t* make(lv_obj_t*p){auto o=new lv_obj_t;objs[o];if(p)objs[p].children.push_back(o);return o;}
#define MAKE(x) lv_obj_t*x(lv_obj_t*p){return make(p);}
MAKE(lv_obj_create) MAKE(lv_btn_create) MAKE(lv_label_create) MAKE(lv_textarea_create) MAKE(lv_keyboard_create)
#undef MAKE
lv_obj_t*lv_obj_get_child(lv_obj_t*o,int32_t i){return objs[o].children.at(i);}
lv_event_code_t lv_event_get_code(lv_event_t*){return evtCode;}void*lv_event_get_user_data(lv_event_t*){return (void*)evtId;}
const char*lv_textarea_get_text(lv_obj_t*o){return objs[o].text.c_str();}lv_color_t lv_color_hex(uint32_t c){return c;}lv_color_t lv_color_white(){return 0xffffff;}
const char* lv_label_get_text(const lv_obj_t*o){return objs[const_cast<lv_obj_t*>(o)].text.c_str();}
void lv_label_set_text(lv_obj_t*o,const char*s){objs[o].text=s;}void lv_textarea_set_text(lv_obj_t*o,const char*s){objs[o].text=s;}
void lv_obj_set_pos(lv_obj_t*,int,int){}void lv_obj_set_size(lv_obj_t*,int,int){}void lv_obj_set_width(lv_obj_t*,int){}void lv_obj_set_align(lv_obj_t*,int){}void lv_obj_clear_flag(lv_obj_t*,int){}void lv_obj_add_flag(lv_obj_t*,int){}void lv_obj_del_async(lv_obj_t*){}void lv_obj_center(lv_obj_t*){}void lv_obj_add_event_cb(lv_obj_t*,lv_event_cb_t,lv_event_code_t,void*){}
void lv_label_set_long_mode(lv_obj_t*,int){}void lv_textarea_set_one_line(lv_obj_t*,bool){}void lv_textarea_set_max_length(lv_obj_t*,uint32_t){}void lv_keyboard_set_textarea(lv_obj_t*,lv_obj_t*){}
#define STYLE(x) void lv_obj_set_style_##x(lv_obj_t*,int,int){}
STYLE(pad_all) STYLE(border_width) STYLE(radius) STYLE(bg_color) STYLE(bg_opa) STYLE(text_color) STYLE(shadow_width)
#undef STYLE
static void event(lv_event_cb_t cb,lv_event_code_t code,intptr_t id=0){lv_event_t e{};evtCode=code;evtId=id;cb(&e);}
static void editName(const char*n){event(songEvent,LV_EVENT_CLICKED,16);assert(input);lv_textarea_set_text(input,n);}
int main(int argc,char**argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();dtSongEdit(0,7,-1);dtSongEdit(0,10,1);dtSongEdit(0,13);mgr=make(nullptr);openSong();DTSongView v{};dtSongView(v);assert(!strcmp(v.name,"INIT SONG"));
 editName("FIRST SONG");event(renameDone,LV_EVENT_CLICKED,1);dtSongView(v);assert(!input&&v.nameDirty&&!strcmp(v.name,"FIRST SONG")&&objs[songTitle].text.find("S000* FIRST SONG")!=std::string::npos);
 editName("CANCELLED");event(renameDone,LV_EVENT_CANCEL);dtSongView(v);assert(!input&&!strcmp(v.name,"FIRST SONG"));
 editName("");event(renameDone,LV_EVENT_READY);assert(input&&objs[renameTitle].text.find("NAME REQUIRED")!=std::string::npos);lv_textarea_set_text(input,"KEYBOARD OK");event(renameDone,LV_EVENT_READY);assert(!input);
 dtSongEdit(0,0);dtSeqPlay();editName("PLAYING SONG");event(renameDone,LV_EVENT_CLICKED,1);dtSongView(v);assert(v.running&&!input&&v.nameDirty&&!strcmp(v.name,"PLAYING SONG"));dtSeqStop();
 dtSongRequest(true,42);editName("AFTER SAVE");event(renameDone,LV_EVENT_CLICKED,1);assert(input&&objs[renameTitle].text.find("BUSY")!=std::string::npos);dtSeqService();dtSongView(v);assert(!v.nameDirty&&v.slot==42&&!strcmp(v.name,"PLAYING SONG"));event(renameDone,LV_EVENT_CLICKED,1);dtSongView(v);assert(!input&&v.nameDirty&&!strcmp(v.name,"AFTER SAVE"));
 dtSongRequest(false,42);dtSeqService();dtSongView(v);assert(!v.nameDirty&&!strcmp(v.name,"PLAYING SONG")&&v.enabled&&!v.running);
 dtSongRename("UNSAVED");dtSongRequest(false,41);dtSeqService();dtSongView(v);assert(v.nameDirty&&!strcmp(v.name,"UNSAVED"));
 event(songEvent,LV_EVENT_CLICKED,24);assert(songSetup);event(setupEvent,LV_EVENT_CLICKED,10);dtSongView(v);auto initial=v.song.settings.bpm();event(setupEvent,LV_EVENT_CLICKED,110);dtSongView(v);assert(v.song.settings.tempoMode==2&&v.song.settings.bpm()==(initial>40?initial-1:40));event(setupEvent,LV_EVENT_CLICKED,0);assert(!songSetup);
 // Song browser preview is separate from active song and storage status.
 dtSeqStop();dtSongRename("PREVIEW TEST");dtSongRequest(true,43);dtSeqService();
 dtSongRename("SECOND PREVIEW");dtSongRequest(true,44);dtSeqService();
 dtSongRename("CURRENT EDIT");dtSongView(v);assert(v.slot==44&&v.nameDirty);
 songBrowse=42;event(songBrowseEvent,LV_EVENT_PRESSED,1);refreshSong();
 assert(objs[songPreviewLabel].text=="SELECT S043  READING...");
 char before[64],after[64];dtSeqStorageStatus(before,sizeof(before));
 for(int i=0;i<3;i++)dtSeqService();refreshSong();
 assert(objs[songPreviewLabel].text=="SELECT S043  PREVIEW TEST");
 dtSeqStorageStatus(after,sizeof(after));assert(!strcmp(before,after));
 dtSongView(v);assert(v.slot==44&&v.nameDirty&&!strcmp(v.name,"CURRENT EDIT"));
 event(songBrowseEvent,LV_EVENT_PRESSED,1);event(songBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,1);
 dtSeqService();refreshSong();assert(objs[songPreviewLabel].text=="SELECT S045  EMPTY");
 event(songBrowseEvent,LV_EVENT_PRESSED,-1);dtSeqService();refreshSong();
 assert(objs[songPreviewLabel].text=="SELECT S044  SECOND PREVIEW");
 // Browse a saved song during PLAY; no referenced patterns are opened.
 dtSongEdit(0,0);dtSongView(v);if(v.enabled)dtSongEdit(0,0);dtSeqPlay();dtSongView(v);assert(v.running);
 unsigned opens=SD.opens;event(songBrowseEvent,LV_EVENT_PRESSED,-1);dtSeqService();refreshSong();
 assert(SD.opens==opens+1&&objs[songPreviewLabel].text=="SELECT S043  PREVIEW TEST");
 dtSongView(v);assert(v.running&&v.slot==44&&!strcmp(v.name,"CURRENT EDIT"));dtSeqStop();
 // Corrupt a separate slot and verify no stale name leaks into the preview.
 {auto f=SD.open("/RTAL_DRUMTRONIQUE/SONGS/S046.rts",FILE_WRITE);assert(f);uint8_t bad[16]{};assert(f.write(bad,sizeof(bad))==sizeof(bad));f.close();}
 songBrowse=45;event(songBrowseEvent,LV_EVENT_PRESSED,1);dtSeqService();refreshSong();
 assert(objs[songPreviewLabel].text=="SELECT S046  FORMAT ERROR");
 songBrowse=127;event(songBrowseEvent,LV_EVENT_PRESSED,1);assert(songBrowse==0);event(songBrowseEvent,LV_EVENT_PRESSED,-1);assert(songBrowse==127);
 puts("PASS: song preview UI, missing/corrupt slot, rapid browse, wrap, unchanged active song/status, one metadata file read during PLAY");
 // Actual contextual-help callbacks: threshold, wraparound, close, no song edit.
 panel=make(nullptr);const char *help="REC AUTO: record parameter locks.\nSAVE keeps changes.";
 mockMicros=0xffff0000u;event(helpEvent,LV_EVENT_PRESSED,(intptr_t)help);mockMicros+=1499999;event(helpEvent,LV_EVENT_PRESSING,(intptr_t)help);assert(!helpPanel);++mockMicros;event(helpEvent,LV_EVENT_PRESSING,(intptr_t)help);assert(helpPanel&&objs[helpPanel].children.size()==4);assert(objs[objs[helpPanel].children[1]].text=="REC AUTO: record parameter locks.");event(closeHelp,LV_EVENT_CLICKED);assert(!helpPanel);
 fakeSystem.cpuMHz=240;fakeSystem.stats.record(1000,2000,5800,false,5805);fakeSystem.audioDrops=2;openSystem();assert(sysPanel&&objs[sysRows[4]].text=="DSP avg 1000 us"&&objs[sysRows[10]].text=="Drops A 2 / RT 0 / USB TX 0");event(systemEvent,LV_EVENT_CLICKED,1);assert(objs[sysRows[4]].text=="DSP avg 0 us"&&fakeSystem.audioDrops==0);event(systemEvent,LV_EVENT_CLICKED,2);assert(panicCalled);event(systemEvent,LV_EVENT_CLICKED,0);assert(!sysPanel);
 puts("PASS: 1.5 s help callback including micros wrap, monitor render/reset and panic dispatch with fake LVGL");
 puts("PASS: SONG setup callback and tempo editing");
 puts("PASS: SONG rename OK/READY/CANCEL, empty name, during playback, busy retry, immediate title, name dirty, save/load, failed load");
}
