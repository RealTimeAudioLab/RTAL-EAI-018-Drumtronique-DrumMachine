// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#include "DT_SeqUI.h"
#include "DT_Seq.h"
#include "DT_MidiConfig.h"
#include "DT_PerfStats.h"
#include "DT_UI.h"
#include "Board.h"
#include <stdio.h>
#include <Arduino.h>
#include <stdint.h>
namespace {
lv_obj_t *advanced=nullptr,*advHead,*advValues[5],*advNotice[3],*advTabs[3],*advPanels[3],*advVars[4];
lv_obj_t *lockLabel[4],*lockToggle[4],*lockSlider[4],*lockValue[4],*lockPageLabel,*lockScopeBtn,*lockClearBtn;
uint8_t lockScope=0; // 0 step, 1 track/current variation, 2 track/all variations
char lockFeedback[80]{};
lv_obj_t *songPanel=nullptr,*songRows[4],*songTitle,*songStatus,*songModeBtn,*songLoopBtn,*songPlayBtn;uint8_t songPage=0,songRow=0,songBrowse=0; bool songRename=false; lv_obj_t *songSlotLabel=nullptr,*songPreviewLabel=nullptr; int songConfirm=-1;
lv_obj_t *songSetup=nullptr,*ssKitMode,*ssKit,*ssRowKit,*ssTempoMode,*ssBpm,*ssRowBpm,*ssSwingMode,*ssSwing,*ssRow,*ssSwitch;
uint8_t advTab=0,lockPage=0;bool updatingLocks=false;uint32_t advKitRevision=0;
int advConfirm=-1;
lv_obj_t *midiPanel=nullptr,*midiCh,*midiOut,*midiPerf,*midiParam,*midiLearnBtn,*midiNotice,*midiMonitor,*midiClockInfo,*midiRecall;uint8_t midiParamIndex=0;bool midiResetConfirm=false;
lv_obj_t *perfPanel=nullptr,*perfRoll[10],*perfRate,*perfPlay,*perfInfo;
lv_obj_t *panel=nullptr,*mgr=nullptr,*renamePanel=nullptr,*input=nullptr,*keyboard=nullptr,*renameTitle=nullptr;
lv_obj_t *head,*play,*timingSummary,*stepEditButton,*rec,*pagePrev,*pageLabel,*pageNext,*mute,*solo,*info,*tracks[10],*steps[16],*vars[4],*browser,*msg,*confirm;
uint8_t track=0,page=0,browse=0,target=0;int action=0;bool force=true;
DTSeqView prev{};char prevMsg[64]{};
const char *names[]={"BD","SD","CP","CH","OH","LT","MT","HT","RS","CY"};
// GUI task only; shared edit channel is the source of truth.
void syncEditTrack(uint8_t selected){
 if(selected>=10||selected==track)return;
 track=selected;DTSeqView w{};dtSeqView(track,page,w);
 if(w.cursor>=w.trackLength){dtSeqCursor(0);page=0;}else page=w.cursor/16;
 advConfirm=-1;lockFeedback[0]=0;force=true;
}
void selectEditTrack(uint8_t selected){dtSelect(selected);syncEditTrack(selected);}
const uint32_t colors[]={0xFF713C,0xFFC632,0xF4D83B,0xB7F02D,0x43D7C2,0x62B7FF,0x6B9CFF,0xA7D7FF,0xB991FF,0xF26DAB};
void flat(lv_obj_t *p,int x,int y,int w,int h){lv_obj_set_pos(p,x,y);lv_obj_set_size(p,w,h);lv_obj_set_style_pad_all(p,0,0);lv_obj_set_style_border_width(p,0,0);lv_obj_set_style_radius(p,0,0);lv_obj_set_style_bg_color(p,lv_color_hex(0x111a18),0);lv_obj_set_style_bg_opa(p,LV_OPA_COVER,0);lv_obj_clear_flag(p,LV_OBJ_FLAG_SCROLLABLE);}
lv_obj_t *label(lv_obj_t*p,const char*s,int x,int y,int w){auto o=lv_label_create(p);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);lv_label_set_long_mode(o,LV_LABEL_LONG_DOT);lv_obj_set_style_text_color(o,lv_color_white(),0);lv_label_set_text(o,s);return o;}
void stableText(lv_obj_t*o,const char*s){const char *old=lv_label_get_text(o);if(!old||strcmp(old,s))lv_label_set_text(o,s);}
void txt(lv_obj_t*b,const char*s){stableText(lv_obj_get_child(b,0),s);}
void color(lv_obj_t*b,uint32_t rgb,bool /*dark*/=false){lv_obj_set_style_bg_color(b,lv_color_hex(rgb),0);lv_obj_set_style_text_color(lv_obj_get_child(b,0),lv_color_hex(((299*((rgb>>16)&255)+587*((rgb>>8)&255)+114*(rgb&255))>=150000)?0x101614:0xffffff),0);}
lv_obj_t* btn(lv_obj_t*p,const char*s,int x,int y,int w,int h,lv_event_cb_t cb,intptr_t id,lv_event_code_t code=LV_EVENT_CLICKED){auto b=lv_btn_create(p);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);lv_obj_set_style_radius(b,4,0);lv_obj_set_style_pad_all(b,0,0);lv_obj_set_style_shadow_width(b,0,0);auto l=lv_label_create(b);lv_label_set_text(l,s);lv_obj_center(l);color(b,0x344b45);lv_obj_add_event_cb(b,cb,code,(void*)id);return b;}
// Match KIT Manager: one step on press, then LVGL repeats while held.
// Do not also register CLICKED: releasing a held arrow must not add a step.
lv_obj_t* repeatBtn(lv_obj_t*p,const char*s,int x,int y,int w,int h,lv_event_cb_t cb,intptr_t dir){
 auto b=btn(p,s,x,y,w,h,cb,dir,LV_EVENT_PRESSED);
 lv_obj_add_event_cb(b,cb,LV_EVENT_LONG_PRESSED_REPEAT,(void*)dir);
 return b;
}
bool browseRepeatEvent(lv_event_t*e){
 const auto code=lv_event_get_code(e);
 return code==LV_EVENT_PRESSED||code==LV_EVENT_LONG_PRESSED_REPEAT;
}
void patternBrowseEvent(lv_event_t*e){
 if(!mgr||songPanel||renamePanel||!browseRepeatEvent(e))return;
 const intptr_t dir=(intptr_t)lv_event_get_user_data(e);
 if(dir!=-1&&dir!=1)return;
 browse=(browse+128+dir)%128;
 action=0; // A new selection invalidates an armed LOAD/SAVE/COPY/CLEAR.
 dtSeqPreview(browse); // Latest slot request only; SD remains in the control task.
 force=true;
}
void songBrowseEvent(lv_event_t*e){
 if(!songPanel||songSetup||renamePanel||!browseRepeatEvent(e))return;
 const intptr_t dir=(intptr_t)lv_event_get_user_data(e);
 if(dir!=-1&&dir!=1)return;
 songBrowse=(songBrowse+128+dir)%128;
 songConfirm=-1;
 dtSongPreview(songBrowse); // Existing generation-checked preview.
 force=true;
}
// Step-page navigation uses the selected editor track's effective length.
uint8_t stepPageCount(uint8_t length){return length?(length+15)/16:1;}
void refreshPageNav(uint8_t length){
 const uint8_t count=stepPageCount(length);
 if(count<=1){
  lv_obj_add_flag(pagePrev,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(pageLabel,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(pageNext,LV_OBJ_FLAG_HIDDEN);
  return;
 }
 char b[8];snprintf(b,sizeof(b),"%u/%u",(unsigned)page+1,(unsigned)count);stableText(pageLabel,b);
 lv_obj_clear_flag(pagePrev,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(pageLabel,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(pageNext,LV_OBJ_FLAG_HIDDEN);
}
// All UI objects are owned by the GUI task. Modal pages overlay the SEQ root.
lv_obj_t *sysPanel=nullptr,*sysRows[12]{},*helpPanel=nullptr;
uint32_t sysLast=0,helpDown=0;bool helpFired=false;
void closeHelp(lv_event_t*){if(!helpPanel)return;lv_obj_add_flag(helpPanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(helpPanel);helpPanel=nullptr;Board::suppressTouchUntilReleased();force=true;}
void helpEvent(lv_event_t *e){
 auto code=lv_event_get_code(e);if(code==LV_EVENT_PRESSED){helpDown=micros();helpFired=false;return;}
 if(code!=LV_EVENT_PRESSING||helpFired||helpPanel||(uint32_t)(micros()-helpDown)<1500000u)return;
 helpFired=true;helpPanel=lv_obj_create(panel);flat(helpPanel,0,0,480,272);
 label(helpPanel,"CONTEXT HELP",12,12,450);
 const char *desc=(const char*)lv_event_get_user_data(e);char line[64];int y=52;
 while(*desc&&y<190){unsigned n=0;while(desc[n]&&desc[n]!='\n'&&n<sizeof(line)-1)++n;memcpy(line,desc,n);line[n]=0;label(helpPanel,line,12,y,456);desc+=n;if(*desc=='\n')++desc;y+=25;}
 btn(helpPanel,"OK",145,214,190,42,closeHelp,0);
}
void attachHelp(lv_obj_t *o,const char *text){lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(o,helpEvent,LV_EVENT_PRESSED,(void*)text);lv_obj_add_event_cb(o,helpEvent,LV_EVENT_PRESSING,(void*)text);}
void refreshSystem(){DTSystemView v{};dtSystemView(v);auto &s=v.stats;char b[80];
 const uint32_t peakPct=v.budgetUs?(uint64_t)s.workMax*100/v.budgetUs:0;
 snprintf(b,sizeof(b),"CPU %lu MHz",(unsigned long)v.cpuMHz);stableText(sysRows[0],b);
 snprintf(b,sizeof(b),"%lu Hz / %lu frames",(unsigned long)v.rate,(unsigned long)v.frames);stableText(sysRows[1],b);
 snprintf(b,sizeof(b),"Budget %lu us",(unsigned long)v.budgetUs);stableText(sysRows[2],b);
 snprintf(b,sizeof(b),"Blocks %lu",(unsigned long)s.blocks);stableText(sysRows[3],b);
 snprintf(b,sizeof(b),"DSP avg %lu us",(unsigned long)s.dspAvg());stableText(sysRows[4],b);
 snprintf(b,sizeof(b),"DSP max %lu us",(unsigned long)s.dspMax);stableText(sysRows[5],b);
 snprintf(b,sizeof(b),"Work avg %lu us",(unsigned long)s.workAvg());stableText(sysRows[6],b);
 snprintf(b,sizeof(b),"Work max %lu us",(unsigned long)s.workMax);stableText(sysRows[7],b);
 snprintf(b,sizeof(b),"Peak %lu%% / free %lu%%",(unsigned long)peakPct,(unsigned long)(peakPct<100?100-peakPct:0));stableText(sysRows[8],b);
 snprintf(b,sizeof(b),"XRUN %lu / late %lu",(unsigned long)s.xruns,(unsigned long)s.misses);stableText(sysRows[9],b);
 snprintf(b,sizeof(b),"Drops A %lu / RT %lu / USB TX %lu",(unsigned long)v.audioDrops,(unsigned long)v.rtDrops,(unsigned long)v.usbDrops);stableText(sysRows[10],b);
 snprintf(b,sizeof(b),"Heap %lu KiB / PSRAM %lu KiB",(unsigned long)(v.heap/1024),(unsigned long)(v.psram/1024));stableText(sysRows[11],b);
}
void systemEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);if(id==0){lv_obj_add_flag(sysPanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(sysPanel);sysPanel=nullptr;Board::suppressTouchUntilReleased();force=true;return;}if(id==1)dtSystemReset();else if(id==2)dtPanic(true);refreshSystem();}
void openSystem(){if(sysPanel)return;sysPanel=lv_obj_create(panel);flat(sysPanel,0,0,480,272);label(sysPanel,"SYSTEM MONITOR",5,7,240);btn(sysPanel,"BACK",405,2,70,28,systemEvent,0);
 for(unsigned i=0;i<10;i++)sysRows[i]=label(sysPanel,"",5+(i%2)*240,40+(i/2)*26,230);
 sysRows[10]=label(sysPanel,"",5,172,470);sysRows[11]=label(sysPanel,"",5,196,470);
 btn(sysPanel,"RESET MAX",5,230,230,34,systemEvent,1);btn(sysPanel,"PANIC",245,230,230,34,systemEvent,2);sysLast=micros();refreshSystem();}
void refreshSong();
void closeRename(){if(!renamePanel)return;lv_keyboard_set_textarea(keyboard,nullptr);lv_obj_add_flag(renamePanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(renamePanel);renamePanel=input=keyboard=renameTitle=nullptr;songRename=false;Board::suppressTouchUntilReleased();force=true;}
void renameDone(lv_event_t*e){
 if(!input)return;
 const auto code=lv_event_get_code(e);
 const bool accept=code==LV_EVENT_READY||(code==LV_EVENT_CLICKED&&(intptr_t)lv_event_get_user_data(e)==1);
 if(!accept){if(code==LV_EVENT_CANCEL||code==LV_EVENT_CLICKED)closeRename();return;}
 const char *name=lv_textarea_get_text(input);
 if(!name||!name[0]){lv_label_set_text(renameTitle,"NAME REQUIRED - enter a name");return;}
 if(songRename){
  if(!dtSongRename(name)){lv_label_set_text(renameTitle,"SONG I/O BUSY - retry OK");return;}
  closeRename();if(songPanel)refreshSong();
 }else{dtSeqRename(name);closeRename();}
}
void openRename(){if(renamePanel)return;renamePanel=lv_obj_create(songRename?songPanel:mgr);flat(renamePanel,0,0,480,272);renameTitle=label(renamePanel,songRename?"RENAME SONG":"RENAME PATTERN",8,4,460);input=lv_textarea_create(renamePanel);lv_obj_set_pos(input,8,24);lv_obj_set_size(input,464,36);lv_textarea_set_one_line(input,true);lv_textarea_set_max_length(input,23);DTSeqView v{};dtSeqView(track,page,v);DTSongView sv{};dtSongView(sv);lv_textarea_set_text(input,songRename?sv.name:v.name);keyboard=lv_keyboard_create(renamePanel);lv_obj_set_align(keyboard,LV_ALIGN_TOP_LEFT);lv_obj_set_pos(keyboard,8,65);lv_obj_set_size(keyboard,464,158);lv_keyboard_set_textarea(keyboard,input);lv_obj_add_event_cb(keyboard,renameDone,LV_EVENT_READY,nullptr);lv_obj_add_event_cb(keyboard,renameDone,LV_EVENT_CANCEL,nullptr);btn(renamePanel,"OK",8,231,228,32,renameDone,1);btn(renamePanel,"CANCEL",244,231,228,32,renameDone,0);}
void closeMgr(){if(!mgr)return;closeRename();lv_obj_add_flag(mgr,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(mgr);mgr=nullptr;action=0;Board::suppressTouchUntilReleased();force=true;}
const char *songModes[]={"A","B","C","D","AB","ABCD"};
void refreshSongSetup(){if(!songSetup)return;DTSongView v{};dtSongView(v);auto &s=v.editSettings;static DTSongSettings last{};static uint8_t lastRow=255;static bool lastRunning=false;static char oldStatus[64]{};char status[64];dtSeqStorageStatus(status,sizeof(status));if(!force&&lastRow==songRow&&lastRunning==v.running&&!memcmp(&last,&s,sizeof(s))&&!strcmp(oldStatus,status))return;strcpy(oldStatus,status);last=s;lastRow=songRow;lastRunning=v.running;force=false;char b[48];const char *km[]={"LIVE","SONG","POSITION"},*tm[]={"GLOBAL","PATTERN","POSITION"};txt(ssKitMode,km[s.kitMode]);txt(ssTempoMode,tm[s.tempoMode]);txt(ssSwingMode,s.swingMode?"PATTERN":"GLOBAL");snprintf(b,sizeof(b),"K%03u",s.kit);lv_label_set_text(ssKit,b);snprintf(b,sizeof(b),"K%03u",s.rowKit[songRow]);lv_label_set_text(ssRowKit,b);snprintf(b,sizeof(b),"%u BPM",s.bpm());lv_label_set_text(ssBpm,b);snprintf(b,sizeof(b),"%u BPM",s.rowBpm(songRow));lv_label_set_text(ssRowBpm,b);snprintf(b,sizeof(b),"%u %%",s.swing);lv_label_set_text(ssSwing,b);txt(ssSwitch,v.switchMode==0?"NEXT STEP":v.switchMode==1?"NEXT PAT":"NEXT SONG");snprintf(b,sizeof(b),"POS %02u | %s",songRow+1,v.queued?"QUEUED":v.busy?"PRELOAD":v.error>=0?"FAILED - check SD":v.running?"LIVE EDIT":"STOP");lv_label_set_text(ssRow,b);}
void setupEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);if(id==0){lv_obj_add_flag(songSetup,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(songSetup);songSetup=nullptr;songPage=songRow/4;Board::suppressTouchUntilReleased();force=true;refreshSong();return;}if(id==3){dtSongSwitchMode();force=true;}else if(id==1)songRow=(songRow+15)%16;else if(id==2)songRow=(songRow+1)%16;else if(id==7||id==10||id==13)dtSongEdit(songRow,id,1);else {int op=id/10,d=id%10==0?-1:1;dtSongEdit(songRow,op,d);}refreshSongSetup();}
void openSongSetup(){if(songSetup)return;force=true;songSetup=lv_obj_create(songPanel);flat(songSetup,0,0,480,272);label(songSetup,"SONG KIT & TEMPO",6,6,220);ssSwitch=btn(songSetup,"NEXT PAT",235,2,165,28,setupEvent,3,LV_EVENT_SHORT_CLICKED);attachHelp(ssSwitch,"NEXT STEP: switch at next step.\nNEXT PAT: switch at variation end.\nNEXT SONG: switch at song end.\nNew data must be ready before switching.");btn(songSetup,"BACK",405,2,70,28,setupEvent,0);label(songSetup,"KIT MODE",5,40,110);ssKitMode=btn(songSetup,"",115,34,115,31,setupEvent,7,LV_EVENT_SHORT_CLICKED);attachHelp(ssKitMode,"LIVE: current editor kit.\nSONG: one kit for entire song.\nPOSITION: separate kit per song row.\nKit slots are referenced, not copied.");label(songSetup,"TEMPO MODE",244,40,110);ssTempoMode=btn(songSetup,"",355,34,120,31,setupEvent,10,LV_EVENT_SHORT_CLICKED);attachHelp(ssTempoMode,"GLOBAL: one BPM for entire song.\nPATTERN: tempo stored in each pattern.\nPOSITION: BPM of each song row.\nExternal MIDI clock takes priority.");
 auto pair=[&](const char *name,int x,int y,int op,lv_obj_t *&value){label(songSetup,name,x,y,225);auto m=btn(songSetup,"-",x,y+19,46,31,setupEvent,op*10);value=label(songSetup,"",x+53,y+26,120);auto plus=btn(songSetup,"+",x+178,y+19,46,31,setupEvent,op*10+1);lv_obj_add_event_cb(m,setupEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)(op*10));lv_obj_add_event_cb(plus,setupEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)(op*10+1));};
 pair("SONG KIT",5,72,8,ssKit);pair("SONG BPM",250,72,11,ssBpm);btn(songSetup,"<",5,127,48,30,setupEvent,1);ssRow=label(songSetup,"",60,134,355);btn(songSetup,">",427,127,48,30,setupEvent,2);pair("POSITION KIT",5,162,9,ssRowKit);pair("POSITION BPM",250,162,12,ssRowBpm);label(songSetup,"SWING",5,230,60);ssSwingMode=btn(songSetup,"",70,224,118,31,setupEvent,13,LV_EVENT_SHORT_CLICKED);attachHelp(ssSwingMode,"GLOBAL: song swing for all patterns.\nPATTERN: use individual pattern swing.");auto m=btn(songSetup,"-",250,224,46,31,setupEvent,140);ssSwing=label(songSetup,"",306,231,110);auto plus=btn(songSetup,"+",428,224,47,31,setupEvent,141);lv_obj_add_event_cb(m,setupEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)140);lv_obj_add_event_cb(plus,setupEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)141);refreshSongSetup();}
void refreshSongPreview(){DTSongPreview p{};dtSongPreviewView(p);char b[64];snprintf(b,sizeof(b),"SELECT S%03u  %s",songBrowse,p.slot!=songBrowse||p.pending?"READING...":p.text);stableText(songPreviewLabel,b);}
void refreshSong(){DTSongView v{};dtSongView(v);char st[64];dtSeqStorageStatus(st,sizeof(st));static DTSongView last{};static char lastStatus[64]{};static uint8_t lastPage=255,lastRow=255;if(songSetup){refreshSongSetup();return;}refreshSongPreview();if(!force&&!memcmp(&v,&last,sizeof(v))&&!strcmp(st,lastStatus)&&songPage==lastPage&&songRow==lastRow)return;last=v;strcpy(lastStatus,st);lastPage=songPage;lastRow=songRow;force=false;char b[80];snprintf(b,sizeof(b),"S%03u%s %.23s | %u | %s",v.slot,v.nameDirty?"*":"",v.name,v.song.length,v.ended?"END":v.running?"PLAY":v.busy?"LOAD":!v.ready?"WAIT":"STOP");lv_label_set_text(songTitle,b);txt(songModeBtn,v.enabled?"SONG ON":"SONG OFF");color(songModeBtn,v.enabled?0xd69b41:0x344b45,v.enabled);txt(songLoopBtn,v.song.loop?"LOOP ON":"LOOP OFF");txt(songPlayBtn,v.running?"STOP":v.enabled&&!v.ready?(v.busy?"WAIT":"RETRY"):"PLAY");for(unsigned i=0;i<4;i++){unsigned r=songPage*4+i;char pat[8];if(v.song.pattern[r]==255)snprintf(pat,sizeof(pat),"EDIT");else snprintf(pat,sizeof(pat),"P%03u",v.song.pattern[r]);snprintf(b,sizeof(b),"%02u %s %s x%02u%s",r+1,pat,songModes[v.song.var[r]],v.song.repeats[r],r>=v.song.length?" --":"");txt(songRows[i],b);color(songRows[i],v.running&&v.enabled&&r==v.pos?0x43d7c2:r==songRow?0xd69b41:0x344b45,(v.running&&v.enabled&&r==v.pos)||r==songRow);}if(v.queued)snprintf(b,sizeof(b),"S%03u QUEUED - %s",v.queueTarget,v.queuedMode==0?"NEXT STEP":v.queuedMode==1?"NEXT PAT":"NEXT SONG");else if(v.busy&&v.running)snprintf(b,sizeof(b),"LIVE PRELOAD %u/%u",v.done,v.total);else if(v.running&&v.enabled&&v.error<0&&!strstr(st,"FAILED")&&!strstr(st,"BUSY")){char k[8],bpm[12];if(v.activeKit==255)snprintf(k,sizeof(k),"LIVE");else snprintf(k,sizeof(k),"K%03u",v.activeKit);if(v.activeBpm)snprintf(bpm,sizeof(bpm),"%u BPM",v.activeBpm);else snprintf(bpm,sizeof(bpm),"EXT WAIT");snprintf(b,sizeof(b),"%02u P%03u %c x%u/%u | %s | %s",v.pos+1,v.activePattern,'A'+v.activeVar,v.repeat+1,v.song.repeats[v.pos],bpm,k);}else if(v.busy&& !v.ready)snprintf(b,sizeof(b),"PRELOAD %u/%u - PLAY waits",v.done,v.total);else if(v.error>=0&&strstr(st,"FAILED"))snprintf(b,sizeof(b),"%s",st);else if(v.error>=0)snprintf(b,sizeof(b),"%c%03d FAILED - retry preload",v.kitError?'K':'P',v.error);else snprintf(b,sizeof(b),"%s",st);lv_label_set_text(songStatus,b);snprintf(b,sizeof(b),"S%03u%s",songBrowse,songConfirm>=0?" ?":"");lv_label_set_text(songSlotLabel,b);}
void songEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);if(id==0){closeRename();lv_obj_add_flag(songPanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(songPanel);songPanel=nullptr;Board::suppressTouchUntilReleased();force=true;return;}if(id!=12&&id!=13)songConfirm=-1;if(id>=20&&id<24)songRow=songPage*4+id-20;else switch(id){case 1:dtSongEdit(songRow,0);break;case 2:dtSongEdit(songRow,1);break;case 3:dtSongEdit(songRow,2,-1);break;case 4:dtSongEdit(songRow,2,1);break;case 5:songPage=(songPage+3)%4;songRow=songPage*4;break;case 6:songPage=(songPage+1)%4;songRow=songPage*4;break;case 7:dtSongEdit(songRow,3,-1);break;case 8:dtSongEdit(songRow,3,1);break;case 9:dtSongEdit(songRow,4,-1);break;case 10:dtSongEdit(songRow,4,1);break;case 11:dtSeqPlay();break;case 12:if(songConfirm==12){dtSongRequest(false,songBrowse);dtSongPreview(songBrowse);songConfirm=-1;}else songConfirm=12;break;case 13:if(songConfirm==13){dtSongRequest(true,songBrowse);dtSongPreview(songBrowse);songConfirm=-1;}else songConfirm=13;break;case 16:songRename=true;openRename();break;case 17:dtSongEdit(songRow,5,-1);break;case 18:dtSongEdit(songRow,5,1);break;case 19:dtSongEdit(songRow,5,10);break;case 24:openSongSetup();return;}force=true;refreshSong();}
void openSong(){if(songPanel)return;DTSongView sv{};dtSongView(sv);songBrowse=sv.slot;dtSongPreview(songBrowse);songConfirm=-1;force=true;songPanel=lv_obj_create(mgr);flat(songPanel,0,0,480,272);songTitle=label(songPanel,"SONG",6,5,300);btn(songPanel,"SETUP",310,2,90,28,songEvent,24);btn(songPanel,"BACK",405,2,70,28,songEvent,0);songModeBtn=btn(songPanel,"SONG OFF",5,34,112,32,songEvent,1);songLoopBtn=btn(songPanel,"LOOP ON",121,34,104,32,songEvent,2);songPlayBtn=btn(songPanel,"PLAY",229,34,76,32,songEvent,11);btn(songPanel,"LEN -",309,34,81,32,songEvent,3);btn(songPanel,"LEN +",394,34,81,32,songEvent,4);for(int i=0;i<4;i++)songRows[i]=btn(songPanel,"",5,72+i*31,210,28,songEvent,20+i);btn(songPanel,"PAGE <",220,72,125,28,songEvent,5);btn(songPanel,"PAGE >",350,72,125,28,songEvent,6);auto pm=btn(songPanel,"P -",220,103,80,28,songEvent,17);auto pp=btn(songPanel,"P +",304,103,80,28,songEvent,18);lv_obj_add_event_cb(pm,songEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)17);lv_obj_add_event_cb(pp,songEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)18);btn(songPanel,"+10",388,103,87,28,songEvent,19);btn(songPanel,"VAR -",220,134,125,28,songEvent,7);btn(songPanel,"VAR +",350,134,125,28,songEvent,8);btn(songPanel,"REP -",220,165,125,28,songEvent,9);btn(songPanel,"REP +",350,165,125,28,songEvent,10);songPreviewLabel=label(songPanel,"",5,197,470);repeatBtn(songPanel,"<",5,218,36,29,songBrowseEvent,-1);songSlotLabel=label(songPanel,"",45,224,60);repeatBtn(songPanel,">",107,218,36,29,songBrowseEvent,1);btn(songPanel,"RENAME",148,218,105,29,songEvent,16);btn(songPanel,"LOAD",258,218,106,29,songEvent,12);btn(songPanel,"SAVE",369,218,106,29,songEvent,13);songStatus=label(songPanel,"",5,250,470);refreshSong();}
void managerEvent(lv_event_t*e){int id=(intptr_t)lv_event_get_user_data(e);DTSeqView v{};dtSeqView(track,page,v);if(id==0){closeMgr();return;}if(id==11){openSong();return;}if(id==3){action=1;target=browse;}else if(id==4){action=2;target=v.slot;}else if(id==5){action=2;target=browse;}else if(id==6){action=0;openRename();}else if(id==7){action=3;}else if(id==8){action=4;}else if(id==9){if(action<=2&&action>0)dtSeqRequest(action,target);else if(action==3)dtSeqCopy();else if(action==4)dtSeqClear();action=0;}else if(id==10){action=0;dtSeqCancelPattern();}force=true;}
void openMgr(){if(mgr)return;DTSeqView v{};dtSeqView(track,page,v);browse=v.slot;dtSeqPreview(browse);mgr=lv_obj_create(panel);flat(mgr,0,0,480,272);label(mgr,"PATTERN MANAGER  |  128 SD SLOTS",8,5,298);btn(mgr,"BACK",405,3,70,28,managerEvent,0);btn(mgr,"SONG",310,3,90,28,managerEvent,11);repeatBtn(mgr,"<",8,40,65,38,patternBrowseEvent,-1);repeatBtn(mgr,">",407,40,65,38,patternBrowseEvent,1);browser=label(mgr,"",85,43,310);msg=label(mgr,"",85,64,310);btn(mgr,"LOAD",8,86,110,36,managerEvent,3);btn(mgr,"SAVE",126,86,110,36,managerEvent,4);btn(mgr,"SAVE AS",244,86,110,36,managerEvent,5);btn(mgr,"RENAME",362,86,110,36,managerEvent,6);btn(mgr,"COPY TO NEXT VAR",8,132,228,36,managerEvent,7);btn(mgr,"CLEAR VAR",244,132,228,36,managerEvent,8);confirm=label(mgr,"",8,180,464);btn(mgr,"CONFIRM",8,211,228,42,managerEvent,9);btn(mgr,"CANCEL / QUEUE",244,211,228,42,managerEvent,10);force=true;}
const char *lockNames[24]={"WAVE","FREQ","PITCH MODE","PITCH AMT","PITCH RATE","OSC ATTACK","OSC DECAY","OSC VEL","FILTER","NOISE FREQ","NOISE Q","NOISE ENV","NOISE ATT","NOISE DEC","NOISE STEREO","NOISE VEL","MIX","DISTORTION","EQ FREQ","EQ GAIN","LEVEL","PAN","CHOKE","PHASE"};
const char *directions[]={"FORWARD","REVERSE","PING PONG","RANDOM"};
void showAdvTab(){for(unsigned i=0;i<3;i++){if(i==advTab)lv_obj_clear_flag(advPanels[i],LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(advPanels[i],LV_OBJ_FLAG_HIDDEN);color(advTabs[i],i==advTab?0xd69b41:0x344b45,i==advTab);}force=true;}
void advEvent(lv_event_t*e){
 int id=(intptr_t)lv_event_get_user_data(e);DTSeqView v{};dtSeqView(track,page,v);lockFeedback[0]=0;
 if(id==0){lv_obj_add_flag(advanced,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(advanced);advanced=nullptr;page=v.cursor/16;advConfirm=-1;Board::suppressTouchUntilReleased();force=true;return;}
 if(id>=50&&id<=53){dtSeqVar(id-50);advConfirm=-1;force=true;return;}
 if(id>=30&&id<=32){advTab=id-30;advConfirm=-1;showAdvTab();return;}
 if(id==1||id==2){dtSeqCursor((v.cursor+v.trackLength+(id==1?-1:1))%v.trackLength);advConfirm=-1;force=true;return;}
 if(id==24||id==25){selectEditTrack((track+10+(id==24?-1:1))%10);advConfirm=-1;force=true;return;}
 if(id==26||id==27){lockPage=(lockPage+6+(id==26?-1:1))%6;advConfirm=-1;force=true;return;}
 if(id==29){lockScope=(lockScope+1)%3;advConfirm=-1;force=true;return;}
 if((id==28||(id>=40&&id<44))&&lockScope){
  if(v.running||v.rec!=0){snprintf(lockFeedback,sizeof(lockFeedback),"BACK: STOP + REC OFF first");advConfirm=-1;force=true;return;}
  if(advConfirm!=id){advConfirm=id;force=true;return;}
  const int param=id==28?-1:(int)(lockPage*4+id-40);
  bool ok=dtSeqClearTrackLocks(track,lockScope==2,param);
  snprintf(lockFeedback,sizeof(lockFeedback),ok?"Locks cleared | notes kept | SAVE pattern":"STOP / REC OFF / wait for I/O");advConfirm=-1;force=true;return;
 }
 if(id>=40&&id<44){unsigned par=lockPage*4+id-40;if(v.multiReady){uint8_t kit[24];dtSnapshot(track,kit);dtSeqSetLock(track,v.cursor,par,v.locks[par]?-1:kit[par]);}advConfirm=-1;force=true;return;}
 if((id>=20&&id<=23)||id==28){if(advConfirm!=id){advConfirm=id;force=true;return;}if(id==28)dtSeqClearLocks(track,v.cursor);else {const DTAdvAction ops[]={ADV_COPY_STEP,ADV_COPY_TRACK,ADV_CLEAR_TRACK,ADV_RANDOM_TRACK};dtSeqAdvancedEdit(track,v.cursor,ops[id-20]);}advConfirm=-1;force=true;return;}
 advConfirm=-1;
 switch(id){case 3:case 4:dtSeqAdvancedEdit(track,v.cursor,ADV_PROB,id==3?-1:1);break;case 5:case 6:dtSeqAdvancedEdit(track,v.cursor,ADV_RATCHET,id==5?-1:1);break;case 7:case 8:dtSeqAdvancedEdit(track,v.cursor,ADV_DELAY,id==7?-1:1);break;case 13:case 14:dtSeqAdvancedEdit(track,v.cursor,ADV_TRACK_LENGTH,id==13?-1:1);break;case 15:dtSeqAdvancedEdit(track,v.cursor,ADV_DIRECTION);break;case 16:dtSeqAdvancedEdit(track,v.cursor,ADV_CHAIN);break;case 17:dtSeqAdvancedEdit(track,v.cursor,ADV_TRACK_LENGTH,-64);break;case 19:break;}
 force=true;
}
void lockSlide(lv_event_t *e){if(updatingLocks||!advanced||advTab!=2||lockScope)return;unsigned i=(intptr_t)lv_event_get_user_data(e);if(i>=4)return;DTSeqView v{};dtSeqView(track,page,v);if(!v.multiReady)return;int val=lv_slider_get_value(lockSlider[i]);dtSeqSetLock(track,v.cursor,lockPage*4+i,val);advConfirm=-1;force=true;}
void advAdjust(lv_obj_t *parent,const char *name,int y,int idx,int id){auto title=label(parent,name,7,y+8,145);if(id==3)attachHelp(title,"PROBABILITY: chance of triggering this step.\n0% never, 100% always.\nApplies to all ratchets of this hit.");else if(id==5)attachHelp(title,"RATCHET: repeat a step 1 to 8 times.\nRepeats share the original step locks.");else if(id==7)attachHelp(title,"DELAY: move this hit later in the step.\n0 to 25 percent of the step interval.");else if(id==13)attachHelp(title,"TRACK LEN: independent length of this drum.\nINHERIT uses the master variation length.");auto minus=btn(parent,"-",154,y,55,34,advEvent,id,LV_EVENT_PRESSED);lv_obj_add_event_cb(minus,advEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)id);advValues[idx]=label(parent,"",220,y+8,165);auto plus=btn(parent,"+",410,y,55,34,advEvent,id+1,LV_EVENT_PRESSED);lv_obj_add_event_cb(plus,advEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)(id+1));}
void openAdvanced(){if(advanced)return;DTSeqView v{};dtSeqView(track,page,v);if(v.cursor>=v.trackLength)dtSeqCursor(0);advanced=lv_obj_create(panel);flat(advanced,0,0,480,272);advHead=label(advanced,"ADV",5,6,290);btn(advanced,"<",300,2,39,28,advEvent,1);btn(advanced,">",344,2,39,28,advEvent,2);btn(advanced,"BACK",392,2,83,28,advEvent,0);
 const char *tabs[]={"STEP","TRACK","LOCKS"};for(unsigned i=0;i<3;i++)advTabs[i]=btn(advanced,tabs[i],5+i*158,35,154,30,advEvent,30+i);
 btn(advanced,"TRK -",5,70,70,27,advEvent,24);btn(advanced,"TRK +",80,70,70,27,advEvent,25);for(unsigned i=0;i<4;i++){char n[2]={(char)('A'+i),0};advVars[i]=btn(advanced,n,166+77*i,70,72,27,advEvent,50+i);}
 // Three mutually exclusive panels, all coordinates relative to their panel.
 for(unsigned i=0;i<3;i++){advPanels[i]=lv_obj_create(advanced);flat(advPanels[i],0,101,480,171);}
 auto st=advPanels[0];advAdjust(st,"PROBABILITY",0,0,3);advAdjust(st,"RATCHET",36,1,5);advAdjust(st,"DELAY %",72,2,7);btn(st,"COPY STEP",5,110,154,31,advEvent,20);btn(st,"CANCEL",163,110,102,31,advEvent,19);advNotice[0]=label(st,"",5,147,470);
 auto tr=advPanels[1];advAdjust(tr,"TRACK LEN",0,3,13);btn(tr,"INHERIT",5,38,112,29,advEvent,17);btn(tr,"DIRECTION",123,38,123,29,advEvent,15);advValues[4]=label(tr,"",254,45,215);attachHelp(btn(tr,"CHAIN",5,71,112,29,advEvent,16,LV_EVENT_SHORT_CLICKED),"CHAIN OFF: one variation.\nAB: alternate A and B.\nABCD: repeat all four variations.\nGold = edit; turquoise = playback.");btn(tr,"COPY TRK",123,71,112,29,advEvent,21);btn(tr,"CLEAR TRK",241,71,112,29,advEvent,22);btn(tr,"RANDOM",359,71,116,29,advEvent,23);btn(tr,"CANCEL",5,108,110,29,advEvent,19);advNotice[1]=label(tr,"",5,147,470);
 // Lock page buttons sit in common header; only visible in LOCKS tab (panel children below).
 auto lk=advPanels[2];btn(lk,"<",5,0,36,25,advEvent,26);lockPageLabel=label(lk,"",46,5,115);btn(lk,">",163,0,36,25,advEvent,27);lockScopeBtn=btn(lk,"STEP",205,0,125,25,advEvent,29,LV_EVENT_SHORT_CLICKED);attachHelp(lockScopeBtn,"STEP: edit a single step lock.\nTRK: clear locks in selected variation.\nTRK A-D: clear across all four variations.\nBulk clear needs STOP and REC OFF.\nDrum notes and kit are preserved.");lockClearBtn=btn(lk,"CLEAR STEP",335,0,140,25,advEvent,28);
 for(unsigned i=0;i<4;i++){int y=28+i*29;lockLabel[i]=label(lk,"",5,y+5,128);lockToggle[i]=btn(lk,"OFF",134,y,53,26,advEvent,40+i);lockSlider[i]=lv_slider_create(lk);lv_obj_set_pos(lockSlider[i],201,y+8);lv_obj_set_size(lockSlider[i],200,12);lv_slider_set_range(lockSlider[i],0,127);lv_obj_set_style_bg_color(lockSlider[i],lv_color_hex(0x49534f),LV_PART_MAIN);lv_obj_set_style_bg_color(lockSlider[i],lv_color_hex(0xd69b41),LV_PART_INDICATOR);lv_obj_add_event_cb(lockSlider[i],lockSlide,LV_EVENT_VALUE_CHANGED,(void*)(intptr_t)i);lockValue[i]=label(lk,"",416,y+5,59);}
 advNotice[2]=label(lk,"",5,149,470);advTab=0;lockPage=0;lockScope=0;lockFeedback[0]=0;advConfirm=-1;showAdvTab();
}
void refreshAdvanced(const DTSeqView &v){
 char b[80];snprintf(b,sizeof(b),"ADV %c %s STEP %02u / %02u",'A'+v.var,names[track],v.cursor+1,v.trackLength);lv_label_set_text(advHead,b);for(unsigned i=0;i<4;i++)color(advVars[i],i==v.var?0xd69b41:0x344b45,i==v.var);
 if(advTab==0){snprintf(b,sizeof(b),"%u %%",v.extra.chance());lv_label_set_text(advValues[0],b);snprintf(b,sizeof(b),"%u x",v.extra.ratchet());lv_label_set_text(advValues[1],b);snprintf(b,sizeof(b),"+%u %%",v.extra.delay());lv_label_set_text(advValues[2],b);if(advConfirm==20)snprintf(b,sizeof(b),"Tap again: overwrite step %02u",(v.cursor+1)%v.trackLength+1);else snprintf(b,sizeof(b),"%u / 24 locks | %s",v.lockCount,v.selectedCell?"step active":"step inactive");lv_label_set_text(advNotice[0],b);}
 else if(advTab==1){snprintf(b,sizeof(b),v.trackOverride?"%u":"AUTO %u",v.trackLength);lv_label_set_text(advValues[3],b);lv_label_set_text(advValues[4],directions[v.direction]);if(advConfirm==21)snprintf(b,sizeof(b),"Tap again: overwrite %s",names[(track+1)%10]);else if(advConfirm==22)snprintf(b,sizeof(b),"Tap again: clear %s",names[track]);else if(advConfirm==23)snprintf(b,sizeof(b),"Tap again: randomize %s",names[track]);else snprintf(b,sizeof(b),"CHAIN %s | independent track length",v.chain==3?"AB":v.chain==15?"ABCD":"OFF");lv_label_set_text(advNotice[1],b);}
 else {
  uint8_t kit[24];dtSnapshot(track,kit);uint16_t counts[24]{};
  if(lockScope)dtSeqTrackLockCounts(track,lockScope==2,counts);
  snprintf(b,sizeof(b),"PARAM %u-%u",lockPage*4+1,lockPage*4+4);lv_label_set_text(lockPageLabel,b);
  char scope[20];if(lockScope==0)snprintf(scope,sizeof(scope),"STEP");else if(lockScope==1)snprintf(scope,sizeof(scope),"TRK %c",'A'+v.var);else snprintf(scope,sizeof(scope),"TRK A-D");
  txt(lockScopeBtn,scope);color(lockScopeBtn,lockScope?0xd69b41:0x344b45,lockScope!=0);txt(lockClearBtn,lockScope==0?"CLEAR STEP":lockScope==1?"CLEAR TRK":"CLEAR A-D");
  updatingLocks=true;
  for(unsigned i=0;i<4;i++){
   unsigned par=lockPage*4+i;bool on=v.locks[par]!=0;unsigned val=on?v.locks[par]-1:kit[par];lv_label_set_text(lockLabel[i],lockNames[par]);
   if(lockScope){
    txt(lockToggle[i],"CLR");color(lockToggle[i],counts[par]?0xd69b41:0x344b45,counts[par]!=0);
    lv_obj_add_flag(lockSlider[i],LV_OBJ_FLAG_HIDDEN);lv_obj_set_pos(lockValue[i],202,33+i*29);lv_obj_set_width(lockValue[i],270);
    snprintf(b,sizeof(b),"%u locked steps",counts[par]);
   }else{
    txt(lockToggle[i],on?"ON":"OFF");color(lockToggle[i],on?0xd69b41:0x344b45,on);
    lv_obj_clear_flag(lockSlider[i],LV_OBJ_FLAG_HIDDEN);lv_slider_set_value(lockSlider[i],val,LV_ANIM_OFF);lv_obj_set_style_bg_color(lockSlider[i],lv_color_hex(on?0xd69b41:0x65746d),LV_PART_INDICATOR);
    lv_obj_set_pos(lockValue[i],416,33+i*29);lv_obj_set_width(lockValue[i],59);snprintf(b,sizeof(b),"%u",val);
   }
   lv_label_set_text(lockValue[i],b);
  }
  updatingLocks=false;advKitRevision=dtRevision();
  if(lockFeedback[0])snprintf(b,sizeof(b),"%s",lockFeedback);
  else if(lockScope&&(v.running||v.rec!=0))snprintf(b,sizeof(b),"BACK: STOP + REC OFF before bulk clear");
  else if(advConfirm==28)snprintf(b,sizeof(b),"Tap again: clear all locks | %s %s",names[track],scope);
  else if(lockScope&&advConfirm>=40&&advConfirm<44)snprintf(b,sizeof(b),"Tap CLR again: %s | %s %s",lockNames[lockPage*4+advConfirm-40],names[track],scope);
  else if(lockScope)snprintf(b,sizeof(b),"%s %s | CLR parameter / CLEAR all locks",names[track],scope);
  else if(!v.multiReady)snprintf(b,sizeof(b),"PSRAM unavailable - multi locks disabled");
  else if(v.cachedPlayback)snprintf(b,sizeof(b),"EDIT P%03u only | SONG plays cached P%03u",v.slot,v.activeSlot);
  else snprintf(b,sizeof(b),"OFF / CLEAR STEP only affect step %02u",v.cursor+1);
  lv_label_set_text(advNotice[2],b);
 }
}
void showPlayback(const DTSeqView &v){
 char b[80];DTSongView sv{};dtSongView(sv);const char *chain=sv.enabled?"SONG":v.chain==15?"ABCD":v.chain==3?"AB":"OFF";
 if(v.running)snprintf(b,sizeof(b),"%sP%03u | %s | PLAY %c",v.dirty?"* ":"",v.activeSlot,chain,'A'+v.activeVar);
 else snprintf(b,sizeof(b),"%sP%03u %s",v.dirty?"* ":"",v.slot,v.name);
 lv_label_set_text(head,b);
 for(unsigned i=0;i<4;i++){
  bool editing=i==v.var,playing=v.running&&i==v.activeVar&&v.step!=255;
  color(vars[i],playing?0x43d7c2:editing?0xd69b41:0x344b45,playing||editing);
 }
 if(v.rec==1)snprintf(b,sizeof(b),"STEP REC: select step | hold drum / MIDI");else if(v.rec==2)snprintf(b,sizeof(b),"LIVE REC: hold drum / MIDI | nearest step");else if(v.rec==3)snprintf(b,sizeof(b),"AUTO REC: MAIN sliders / MIDI CC");else if(v.patternQueued)snprintf(b,sizeof(b),"P%03u QUEUED",v.queuedPattern);else if(v.patternLoading)snprintf(b,sizeof(b),"PATTERN PRELOAD");else if(v.cachedPlayback)snprintf(b,sizeof(b),"EDIT P%03u %c | SONG P%03u",v.slot,'A'+v.var,v.activeSlot);else if(v.songMode&&!v.songReady)snprintf(b,sizeof(b),"SONG NOT READY - open SONG");else snprintf(b,sizeof(b),"EDIT %c | CHAIN %s | %s",'A'+v.var,chain,v.running?"PLAY":"STOP");
 lv_label_set_text(info,b);
}
void refreshPerf(const DTSeqView &v){char b[64];snprintf(b,sizeof(b),"ROLL 1/%u",16u<<v.rollRate);txt(perfRate,b);txt(perfPlay,v.running?"STOP":"PLAY");color(perfPlay,v.running?0xa14232:0x344b45);for(unsigned i=0;i<10;i++)color(perfRoll[i],v.rollMask&(1u<<i)?colors[i]:0x344b45,(v.rollMask&(1u<<i))!=0);if(v.songOverride<4)snprintf(b,sizeof(b),"SONG NEXT VAR %c (one-shot)",'A'+v.songOverride);else snprintf(b,sizeof(b),"%s | %s | VAR %c",v.running?"PLAY":"STOP",v.songMode?"SONG":"PATTERN",'A'+v.activeVar);lv_label_set_text(perfInfo,b);}
void perfEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);if(id==0){dtSeqRollClear();lv_obj_add_flag(perfPanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(perfPanel);perfPanel=nullptr;Board::suppressTouchUntilReleased();force=true;return;}if(id==1)dtSeqPlay();else if(id==2)dtSeqRollRate();else if(id==3)dtSeqRollClear();else if(id>=10&&id<20)dtSeqRollToggle(id-10);else if(id>=20&&id<24)dtSeqPerformanceVar(id-20);force=true;}
void openPerf(){if(perfPanel)return;perfPanel=lv_obj_create(panel);flat(perfPanel,0,0,480,272);label(perfPanel,"LIVE DRUM ROLLS",6,6,350);btn(perfPanel,"BACK",405,2,70,28,perfEvent,0);perfPlay=btn(perfPanel,"PLAY",5,37,115,35,perfEvent,1);perfRate=btn(perfPanel,"ROLL 1/16",125,37,220,35,perfEvent,2);btn(perfPanel,"CLEAR",350,37,125,35,perfEvent,3);for(int i=0;i<10;i++)perfRoll[i]=btn(perfPanel,names[i],5+(i%5)*95,83+(i/5)*57,90,50,perfEvent,10+i);label(perfPanel,"VAR OVERRIDE",5,216,133);for(int i=0;i<4;i++){char v[2]={(char)('A'+i),0};btn(perfPanel,v,144+i*83,207,78,32,perfEvent,20+i);}perfInfo=label(perfPanel,"",5,249,470);force=true;}
void refreshMidi(){DTMidiView m{};dtMidiView(m);char b[80];if(m.config.channel)snprintf(b,sizeof(b),"CH %u",m.config.channel);else snprintf(b,sizeof(b),"CH OMNI");txt(midiCh,b);txt(midiOut,m.config.clockOut?"CLOCK OUT ON":"CLOCK OUT OFF");txt(midiPerf,m.config.perf?"PERF CC ON":"PERF CC OFF");txt(midiRecall,m.config.recall?"RECALL ON":"RECALL OFF");snprintf(b,sizeof(b),"%02u %s : CC %u",midiParamIndex+1,lockNames[midiParamIndex],m.config.cc[midiParamIndex]);stableText(midiParam,b);txt(midiLearnBtn,m.learn>=0?"CANCEL LEARN":"LEARN CC");stableText(midiNotice,midiResetConfirm?"Tap RESET CC MAP again to confirm":m.notice);snprintf(b,sizeof(b),"%s RX %02X  %u  %u | %lu",m.rxSource==2?"USB":m.rxSource==1?"DIN":"---",m.status,m.data1,m.data2,(unsigned long)m.messages);stableText(midiMonitor,b);snprintf(b,sizeof(b),"Clock %s %lu | PC BANK %u",m.clockSource==2?"USB":m.clockSource==1?"DIN":"---",(unsigned long)m.clocks,m.bank);stableText(midiClockInfo,b);}
void midiEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);DTMidiView m{};dtMidiView(m);if(id!=9)midiResetConfirm=false;switch(id){case 0:dtMidiLearn(-1);lv_obj_add_flag(midiPanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(midiPanel);midiPanel=nullptr;Board::suppressTouchUntilReleased();force=true;return;case 1:dtMidiChange(0,1);break;case 2:dtMidiChange(1);break;case 3:dtMidiChange(2);break;case 4:dtMidiLearn(-1);midiParamIndex=(midiParamIndex+23)%24;break;case 5:dtMidiLearn(-1);midiParamIndex=(midiParamIndex+1)%24;break;case 6:dtMidiLearn(m.learn>=0?-1:midiParamIndex);break;case 7:dtMidiBank((m.bank+1)%3);break;case 8:dtMidiChange(4);break;case 9:if(midiResetConfirm){dtMidiChange(3);midiResetConfirm=false;}else midiResetConfirm=true;break;}refreshMidi();}
void openMidi(){if(midiPanel)return;midiResetConfirm=false;midiPanel=lv_obj_create(panel);flat(midiPanel,0,0,480,272);label(midiPanel,"MIDI SETUP / LEARN / MONITOR",5,6,380);btn(midiPanel,"BACK",405,2,70,28,midiEvent,0);midiCh=btn(midiPanel,"CH OMNI",5,35,110,35,midiEvent,1,LV_EVENT_SHORT_CLICKED);attachHelp(midiCh,"Receive channel: OMNI or 1 to 16.");midiOut=btn(midiPanel,"CLOCK OUT OFF",120,35,175,35,midiEvent,2,LV_EVENT_SHORT_CLICKED);attachHelp(midiOut,"Send clock in INT mode via DIN and USB.\nAlso sends start and stop. No MIDI thru.");midiPerf=btn(midiPanel,"PERF CC OFF",300,35,175,35,midiEvent,3,LV_EVENT_SHORT_CLICKED);attachHelp(midiPerf,"Enable dedicated live performance CCs.");midiRecall=btn(midiPanel,"RECALL OFF",5,75,230,28,midiEvent,8,LV_EVENT_SHORT_CLICKED);attachHelp(midiRecall,"Restore last saved operating state.\nTransport does not auto-start.");btn(midiPanel,"RESET CC MAP",245,75,230,28,midiEvent,9);btn(midiPanel,"<",5,108,50,28,midiEvent,4);midiParam=label(midiPanel,"",65,114,350);btn(midiPanel,">",425,108,50,28,midiEvent,5);midiLearnBtn=btn(midiPanel,"LEARN CC",5,140,230,32,midiEvent,6,LV_EVENT_SHORT_CLICKED);attachHelp(midiLearnBtn,"Select a sound parameter with arrows.\nTap LEARN, then move a MIDI controller.");btn(midiPanel,"PC BANK 0/1/2",245,140,230,32,midiEvent,7);midiNotice=label(midiPanel,"",5,180,470);midiMonitor=label(midiPanel,"",5,207,470);midiClockInfo=label(midiPanel,"",5,235,470);refreshMidi();}
// Compact SEQ front page: timing, detailed step edit and system tools live in dedicated overlays.
lv_obj_t *seqOptions=nullptr,*optPlay=nullptr,*optHead=nullptr,*optSync=nullptr,*optTempo=nullptr,*optSwing=nullptr,*optLength=nullptr,*optTempoMinus=nullptr,*optTempoPlus=nullptr,*optSwingMinus=nullptr,*optSwingPlus=nullptr,*optValue=nullptr,*optAccent=nullptr,*optHit=nullptr,*optNotice=nullptr;
uint8_t optionsMode=0; // 1 timing, 2 selected step, 3 menu
void openSeqOptions(uint8_t mode);
void closeSeqOptions(){if(!seqOptions)return;lv_obj_add_flag(seqOptions,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(seqOptions);seqOptions=nullptr;optionsMode=0;Board::suppressTouchUntilReleased();force=true;}
void formatSeqTempo(const DTSeqView&v,char*b,size_t n){
 if(v.external){if(v.externalBpm)snprintf(b,n,"EXT %u BPM",v.externalBpm);else snprintf(b,n,"EXT WAIT");}
 else snprintf(b,n,"INT %u BPM",(v.songMode||v.cachedPlayback)?v.activeTempo:v.tempo);
}
void refreshSeqOptions(const DTSeqView &v){
 if(optionsMode==3)return;
 char b[80];txt(optPlay,v.running?"STOP":"PLAY");color(optPlay,v.running?0xa14232:0x344b45);
 if(optionsMode==1){
  txt(optSync,v.external?"EXT":"INT");formatSeqTempo(v,b,sizeof(b));stableText(optTempo,b);
  snprintf(b,sizeof(b),"%u %%",(v.songMode||v.cachedPlayback)?v.activeSwing:v.swing);stableText(optSwing,b);
  snprintf(b,sizeof(b),"%u STEPS",v.length);txt(optLength,b);
  const bool bpmEditable=!v.external&&!v.songMode;
  const bool swingEditable=!v.songMode;
  if(bpmEditable){lv_obj_clear_flag(optTempoMinus,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(optTempoPlus,LV_OBJ_FLAG_HIDDEN);}else{lv_obj_add_flag(optTempoMinus,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(optTempoPlus,LV_OBJ_FLAG_HIDDEN);}
  if(swingEditable){lv_obj_clear_flag(optSwingMinus,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(optSwingPlus,LV_OBJ_FLAG_HIDDEN);}else{lv_obj_add_flag(optSwingMinus,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(optSwingPlus,LV_OBJ_FLAG_HIDDEN);}
  stableText(optNotice,v.songMode?"Song tempo / swing: SONG > SETUP":v.external?"BPM follows external MIDI clock":"BPM 40-300 | Swing 0-45% | edits pattern");
 }else{
  snprintf(b,sizeof(b),"VAR %c   %s   STEP %02u / %02u",'A'+v.var,names[track],v.cursor+1,v.trackLength);stableText(optHead,b);
  snprintf(b,sizeof(b),"VELOCITY %u",v.selectedCell&127);stableText(optValue,b);
  txt(optAccent,v.selectedCell&128?"ACCENT ON":"ACCENT OFF");color(optAccent,v.selectedCell&128?0x9b7a20:0x344b45);
  txt(optHit,v.selectedCell?"STEP ON":"STEP OFF");color(optHit,v.selectedCell?colors[track]:0x344b45,v.selectedCell!=0);
  snprintf(b,sizeof(b),"%u / 24 locks | %s",v.lockCount,v.cachedPlayback?"edit pattern, not song cache":"velocity and accent edit selected step");stableText(optNotice,b);
 }
}
void optionsEvent(lv_event_t*e){int id=(intptr_t)lv_event_get_user_data(e);DTSeqView v{};dtSeqView(track,page,v);
 switch(id){
  case 0:closeSeqOptions();return;
  case 1:dtSeqPlay();break;
  case 2:dtSeqSync();break;
  case 3:case 4:if(!v.songMode&&!v.external)dtSeqTempo(id==3?-5:5);break;
  case 5:case 6:if(!v.songMode)dtSeqSwing(id==5?-5:5);break;
  case 7:dtSeqLength();break;
  case 8:case 9:{uint8_t n=(v.cursor+v.trackLength+(id==8?-1:1))%v.trackLength;dtSeqCursor(n);page=n/16;break;}
  case 10:case 11:dtSeqVelocity(track,v.cursor,id==10?-5:5);break;
  case 12:dtSeqAccent(track,v.cursor);break;
  case 13:dtSeqToggle(track,v.cursor);break;
  case 14:closeSeqOptions();openAdvanced();return;
  case 15:closeSeqOptions();openMidi();return;
  case 16:closeSeqOptions();openSystem();return;
  case 17:closeSeqOptions();openSeqOptions(1);return;
 }
 dtSeqView(track,page,v);if(v.cursor>=v.trackLength){dtSeqCursor(0);page=0;dtSeqView(track,page,v);}refreshSeqOptions(v);force=true;
}
void openSeqOptions(uint8_t mode){if(seqOptions)return;optionsMode=mode;seqOptions=lv_obj_create(panel);flat(seqOptions,0,0,480,272);
 label(seqOptions,mode==1?"SEQ SETUP":mode==2?"STEP EDIT":"SEQUENCER MENU",7,8,265);btn(seqOptions,"BACK",380,3,95,31,optionsEvent,0);
 if(mode==3){btn(seqOptions,"SEQ SETUP",10,48,460,56,optionsEvent,17);btn(seqOptions,"MIDI SETUP / LEARN",10,113,460,56,optionsEvent,15);btn(seqOptions,"SYSTEM MONITOR",10,178,460,56,optionsEvent,16);label(seqOptions,"BACK returns to step sequencer",10,248,460);return;}
 optPlay=btn(seqOptions,"PLAY",280,3,95,31,optionsEvent,1);
 if(mode==1){
  attachHelp(label(seqOptions,"CLOCK SOURCE",10,48,180),"INT: internal clock.\nEXT: MIDI clock and MIDI transport.");optSync=btn(seqOptions,"INT",250,39,220,39,optionsEvent,2);
  attachHelp(label(seqOptions,"TEMPO",10,94,110),"Internal tempo in BPM.\nEXT displays incoming MIDI tempo.");optTempoMinus=btn(seqOptions,"-",130,83,65,39,optionsEvent,3,LV_EVENT_PRESSED);optTempo=label(seqOptions,"",204,94,194);optTempoPlus=btn(seqOptions,"+",405,83,65,39,optionsEvent,4,LV_EVENT_PRESSED);
  attachHelp(label(seqOptions,"SWING",10,138,110),"Delay alternate sixteenth notes.\n0 = straight timing.");optSwingMinus=btn(seqOptions,"-",130,127,65,39,optionsEvent,5,LV_EVENT_PRESSED);optSwing=label(seqOptions,"",204,138,194);optSwingPlus=btn(seqOptions,"+",405,127,65,39,optionsEvent,6,LV_EVENT_PRESSED);
  lv_obj_add_event_cb(optTempoMinus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)3);lv_obj_add_event_cb(optTempoPlus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)4);lv_obj_add_event_cb(optSwingMinus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)5);lv_obj_add_event_cb(optSwingPlus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)6);
  attachHelp(label(seqOptions,"PATTERN LENGTH",10,183,220),"Master length: 16, 32 or 64 steps.\nIndependent track lengths are in ADV.");optLength=btn(seqOptions,"16 STEPS",250,172,220,39,optionsEvent,7);
 }else{
  btn(seqOptions,"<",5,42,58,40,optionsEvent,8);optHead=label(seqOptions,"",72,54,333);btn(seqOptions,">",416,42,59,40,optionsEvent,9);
  auto minus=btn(seqOptions,"-",5,93,85,50,optionsEvent,10,LV_EVENT_PRESSED);optValue=label(seqOptions,"",111,110,270);auto plus=btn(seqOptions,"+",390,93,85,50,optionsEvent,11,LV_EVENT_PRESSED);
  lv_obj_add_event_cb(minus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)10);lv_obj_add_event_cb(plus,optionsEvent,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(intptr_t)11);
  optHit=btn(seqOptions,"STEP OFF",5,155,146,50,optionsEvent,13);optAccent=btn(seqOptions,"ACCENT OFF",163,155,154,50,optionsEvent,12);btn(seqOptions,"ADV / LOCKS",329,155,146,50,optionsEvent,14);
 }
 optNotice=label(seqOptions,"",7,228,466);DTSeqView v{};dtSeqView(track,page,v);refreshSeqOptions(v);
}
void mainEvent(lv_event_t *e){int id=(intptr_t)lv_event_get_user_data(e);DTSeqView v{};dtSeqView(track,page,v);if(id>=100&&id<110){selectEditTrack(id-100);if(lv_event_get_code(e)==LV_EVENT_LONG_PRESSED)dtTrigger(track);}else if(id>=200&&id<204){dtSeqVar(id-200);page=0;}else if(id>=300&&id<316){uint8_t s=page*16+id-300;if(s>=v.trackLength)return;dtSeqCursor(s);if(lv_event_get_code(e)==LV_EVENT_SHORT_CLICKED&&v.rec!=1)dtSeqToggle(track,s);}else switch(id){case 0:lv_obj_add_flag(panel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(panel);panel=nullptr;Board::suppressTouchUntilReleased();return;case 1:dtSeqPlay();break;case 2:dtSeqSync();break;case 3:if(!v.songMode)dtSeqTempo(-5);break;case 4:if(!v.songMode)dtSeqTempo(5);break;case 5:if(!v.songMode)dtSeqSwing(-5);break;case 6:if(!v.songMode)dtSeqSwing(5);break;case 7:dtSeqRec();break;case 8:dtSeqLength();break;case 9:case 10:{const uint8_t count=stepPageCount(v.trackLength);if(count<=1)break;page=(page+count+(id==9?-1:1))%count;dtSeqCursor(page*16);break;}case 11:dtSeqMute(track);break;case 12:dtSeqSolo(track);break;case 13:dtSeqVelocity(track,v.cursor,-5);break;case 14:dtSeqVelocity(track,v.cursor,5);break;case 15:dtSeqAccent(track,v.cursor);break;case 16:openMgr();break;case 17:openAdvanced();break;case 18:openPerf();break;case 19:openMidi();break;case 20:openSystem();break;case 21:openSeqOptions(1);break;case 22:openSeqOptions(2);break;case 23:openSeqOptions(3);break;}force=true;}
}
void dtSeqUIOpen(lv_obj_t*root){if(panel)return;syncEditTrack(dtSelected());panel=lv_obj_create(root);flat(panel,0,0,480,272);
 head=label(panel,"SEQUENCER",5,8,290);btn(panel,"MENU",300,2,85,29,mainEvent,23);btn(panel,"MAIN",390,2,85,29,mainEvent,0);
 play=btn(panel,"PLAY",5,35,80,32,mainEvent,1);timingSummary=btn(panel,"INT 120 BPM",90,35,132,32,mainEvent,21);
 rec=btn(panel,"REC OFF",227,35,105,32,mainEvent,7,LV_EVENT_SHORT_CLICKED);attachHelp(rec,"REC OFF: no recording.\nREC STEP: enter drum hits step by step.\nREC LIVE: quantized notes while playing.\nREC AUTO: record MAIN / MIDI CC as locks.\nSAVE the pattern to keep changes.");
 btn(panel,"PATTERN/SONG",337,35,138,32,mainEvent,16);
 for(int i=0;i<10;i++){tracks[i]=btn(panel,names[i],5+i*47,71,43,32,mainEvent,100+i);lv_obj_add_event_cb(tracks[i],mainEvent,LV_EVENT_LONG_PRESSED,(void*)(intptr_t)(100+i));}
 for(int i=0;i<4;i++){char s[2]={(char)('A'+i),0};vars[i]=btn(panel,s,5+i*42,107,38,27,mainEvent,200+i);}
 pagePrev=btn(panel,"<",182,107,27,27,mainEvent,9);pageLabel=label(panel,"",210,113,44);lv_obj_set_style_text_align(pageLabel,LV_TEXT_ALIGN_CENTER,0);pageNext=btn(panel,">",255,107,27,27,mainEvent,10);
 // Hide until the first view update; all three controls appear only for 2+ pages.
 refreshPageNav(16);
 mute=btn(panel,"MUTE",295,107,88,27,mainEvent,11);solo=btn(panel,"SOLO",388,107,87,27,mainEvent,12);
 for(int i=0;i<16;i++){steps[i]=btn(panel,"",5+(i%8)*59,138+(i/8)*44,55,40,mainEvent,300+i,LV_EVENT_SHORT_CLICKED);lv_obj_add_event_cb(steps[i],mainEvent,LV_EVENT_LONG_PRESSED,(void*)(intptr_t)(300+i));}
 stepEditButton=btn(panel,"STEP EDIT",5,226,180,27,mainEvent,22);btn(panel,"ADV",190,226,140,27,mainEvent,17);btn(panel,"ROLL",335,226,140,27,mainEvent,18);
 info=label(panel,"Tap: toggle | Hold: select",5,254,470);force=true;}
bool dtSeqUIRefresh(){if(!panel)return false;if(helpPanel)return true;if(sysPanel){uint32_t now=micros();if(now-sysLast>=500000u){sysLast=now;refreshSystem();}return true;}if(midiPanel){static uint32_t last=0;uint32_t now=micros();if(now-last>=100000){last=now;refreshMidi();}return true;}if(songPanel){refreshSong();return true;}if(!mgr&&!perfPanel&&(!seqOptions||optionsMode==2))syncEditTrack(dtSelected());DTSeqView v{};dtSeqView(track,page,v);if(seqOptions){if(v.cursor>=v.trackLength){dtSeqCursor(0);page=0;dtSeqView(track,page,v);force=true;}if(force||memcmp(&v,&prev,sizeof(v))){refreshSeqOptions(v);prev=v;force=false;}return true;}if(perfPanel){if(force||v.rollMask!=prev.rollMask||v.rollRate!=prev.rollRate||v.running!=prev.running||v.songMode!=prev.songMode||v.songOverride!=prev.songOverride||v.activeVar!=prev.activeVar){refreshPerf(v);force=false;}prev=v;return true;}if(v.cursor>=v.trackLength){dtSeqCursor(0);dtSeqView(track,page,v);force=true;}if(page>=stepPageCount(v.trackLength)){page=0;dtSeqView(track,page,v);force=true;}if(advanced){if(v.slot!=prev.slot||v.var!=prev.var||v.running!=prev.running||v.rec!=prev.rec){advConfirm=-1;lockFeedback[0]=0;}if(force||v.revision!=prev.revision||v.cursor!=prev.cursor||v.var!=prev.var||v.running!=prev.running||v.rec!=prev.rec||v.slot!=prev.slot||v.cachedPlayback!=prev.cachedPlayback||(advTab==2&&dtRevision()!=advKitRevision)){refreshAdvanced(v);force=false;}prev=v;return true;}if(mgr){char s[64];dtSeqStorageStatus(s,sizeof(s));if(force||strcmp(s,prevMsg)||memcmp(&v,&prev,sizeof(v))){strcpy(prevMsg,s);char b[64];snprintf(b,sizeof(b),"BROWSE P%03u  |  CURRENT P%03u%s",browse,v.slot,v.dirty?" *":"");lv_label_set_text(browser,b);lv_label_set_text(msg,s);if(action==1||action==2)snprintf(b,sizeof(b),"Confirm %s P%03u%s",action==1?(v.running&&!v.songMode?"QUEUE":"LOAD"):"SAVE",target,action==1&&v.dirty?" (discard edits)":"");else if(action==3)snprintf(b,sizeof(b),"Overwrite variation %c from %c?",'A'+(v.var+1)%4,'A'+v.var);else if(action==4)snprintf(b,sizeof(b),"Clear all tracks of variation %c?",'A'+v.var);else snprintf(b,sizeof(b),"%s%s",v.dirty?"* ":"",v.name);lv_label_set_text(confirm,b);prev=v;force=false;}return true;}
 if(!force&&!memcmp(&v,&prev,sizeof(v)))return true;
 if(!force){DTSeqView compare=prev;compare.step=v.step;compare.activeVar=v.activeVar;if(!memcmp(&v,&compare,sizeof(v))){for(int i=0;i<16;i++){uint8_t s=page*16+i;bool before=!prev.cachedPlayback&&prev.activeVar==v.var&&prev.step==s,now=!v.cachedPlayback&&v.activeVar==v.var&&v.step==s;if(before==now)continue;lv_obj_set_style_border_width(steps[i],now?3:s==v.cursor?2:0,0);lv_obj_set_style_border_color(steps[i],now?lv_color_hex(0xff7840):lv_color_white(),0);}if(v.activeVar!=prev.activeVar||(v.step==255)!=(prev.step==255))showPlayback(v);prev=v;return true;}}
 force=false;prev=v;char b[64];txt(play,v.running?"STOP":"PLAY");color(play,v.running?0xa14232:0x344b45);formatSeqTempo(v,b,sizeof(b));txt(timingSummary,b);txt(rec,v.rec==1?"REC STEP":v.rec==2?"REC LIVE":v.rec==3?"REC AUTO":"REC OFF");color(rec,v.rec?0xa14232:0x344b45);
 for(int i=0;i<10;i++){color(tracks[i],i==track?colors[i]:(v.mute&(1<<i))?0x713b35:0x344b45,i==track);}
 for(int i=0;i<4;i++)color(vars[i],i==v.var?0xd69b41:0x344b45,i==v.var);
 refreshPageNav(v.trackLength);color(mute,v.mute&(1<<track)?0xa14232:0x344b45);color(solo,v.solo&(1<<track)?0x9b7a20:0x344b45);
 for(int i=0;i<16;i++){uint8_t s=page*16+i,x=v.cell[i];snprintf(b,sizeof(b),s>=v.trackLength?"--":"%02u%s%s",s+1,x&128?"!":"",v.lockFlags[i]?"L":"");txt(steps[i],b);color(steps[i],s>=v.trackLength?0x222222:x?colors[track]:0x344b45,s<v.trackLength&&x!=0);lv_obj_set_style_border_width(steps[i],s==v.cursor?2:0,0);lv_obj_set_style_border_color(steps[i],lv_color_white(),0);if(!v.cachedPlayback&&v.activeVar==v.var&&v.step==s){lv_obj_set_style_border_width(steps[i],3,0);lv_obj_set_style_border_color(steps[i],lv_color_hex(0xff7840),0);}}
 snprintf(b,sizeof(b),"EDIT %02u | V%u%s",v.cursor+1,v.selectedCell&127,v.selectedCell&128?" !":"");txt(stepEditButton,b);color(stepEditButton,v.selectedCell&128?0x9b7a20:0x344b45);
 showPlayback(v);return true;}
