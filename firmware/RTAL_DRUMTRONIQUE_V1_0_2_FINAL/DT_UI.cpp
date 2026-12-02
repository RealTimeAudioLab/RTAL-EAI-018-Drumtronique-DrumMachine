// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#include "DT_UI.h"
#include "DT_SeqUI.h"
#include "DT_Seq.h"
#include "DT_KitStore.h"
#include "Board.h"
#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdint.h>
static const char* names[24]={"WAVE","FREQ","PITCH MODE","PITCH AMT","PITCH RATE","OSC ATTACK","OSC DECAY","OSC VEL","FILTER","NOISE FREQ","NOISE Q","NOISE ENV","NOISE ATT","NOISE DEC","NOISE STEREO","NOISE VEL","MIX","DISTORTION","EQ FREQ","EQ GAIN","LEVEL","PAN","CHOKE","PHASE"};
static const uint8_t ccs[24]={106,109,110,111,112,115,118,119,75,76,86,89,90,77,78,22,23,30,28,52,29,102,103,105};
static const char* drums[10]={"BD","SD","CP","CH","OH","LT","MT","HT","RS","CY"};
static const uint32_t drumColors[10]={0xFF713C,0xFFC632,0xF4D83B,0xB7F02D,0x43D7C2,0x62B7FF,0x6B9CFF,0xA7D7FF,0xB991FF,0xF26DAB};
static lv_obj_t *root,*kitBtn,*kitText,*pad[10],*padText[10],*tab[3],*tabText[3],*card[4],*paramName[4],*paramValue[4],*slider[4],*footer,*status,*bankButton,*bankText,*pageText;
static lv_obj_t *kitPanel=nullptr,*kitSlotLabel=nullptr,*kitInfoLabel=nullptr,*kitConfirm=nullptr;
static lv_obj_t *renamePanel=nullptr,*renameInput=nullptr,*renameKeyboard=nullptr;
static uint8_t saveTarget=0;
static uint8_t browseSlot=0;
static bool kitPanelOpen=false;
static uint32_t kitSeenResult=0;
static uint32_t kitSeenName=0;
static uint32_t kitSeenCurrent=0;
static lv_obj_t *kitNameLabel=nullptr;
static lv_obj_t *loadErrorLabel=nullptr;
static uint32_t seenGlobalResult=0;
static uint32_t loadErrorUntil=0;
static void kitUpdateLabel(){
 if(!kitSlotLabel)return;dtKitRequestName(browseSlot);
}
static void renameClose(){if(renamePanel){lv_keyboard_set_textarea(renameKeyboard,nullptr);lv_obj_add_flag(renamePanel,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(renamePanel);renamePanel=nullptr;renameInput=nullptr;renameKeyboard=nullptr;}}
static void kitClose(lv_event_t*){renameClose();kitPanelOpen=false;if(kitPanel){lv_obj_del(kitPanel);kitPanel=nullptr;kitSlotLabel=nullptr;kitInfoLabel=nullptr;kitConfirm=nullptr;kitNameLabel=nullptr;}}
static void kitBrowse(lv_event_t*e){if(lv_event_get_code(e)!=LV_EVENT_PRESSED && lv_event_get_code(e)!=LV_EVENT_LONG_PRESSED_REPEAT)return;int dir=(int)(intptr_t)lv_event_get_user_data(e);if(kitConfirm)lv_obj_add_flag(kitConfirm,LV_OBJ_FLAG_HIDDEN);browseSlot=(uint8_t)(dir<0?(browseSlot==0?127:browseSlot-1):(browseSlot==127?0:browseSlot+1));kitUpdateLabel();}
static void renameEvent(lv_event_t *e){
 if(!renameInput)return;
 lv_event_code_t code=lv_event_get_code(e);
 if(code==LV_EVENT_READY){
  const char *v=lv_textarea_get_text(renameInput);
  if(v && v[0]){dtKitRequestRename(v);if(kitInfoLabel)lv_label_set_text(kitInfoLabel,"Name changed - SAVE to persist");}
  renameClose();
 }else if(code==LV_EVENT_CANCEL){renameClose();}
}
static lv_obj_t* kitButton(lv_obj_t*,const char*,int,int,int,int,lv_event_cb_t,intptr_t);
static void renameDone(lv_event_t* e){if(!renameInput)return; if((intptr_t)lv_event_get_user_data(e)==1){const char* v=lv_textarea_get_text(renameInput);if(v&&v[0]){dtKitRequestRename(v);if(kitInfoLabel)lv_label_set_text(kitInfoLabel,"Name changed - SAVE to persist");}}renameClose();}
static void renameOpen(lv_event_t *e){
 if(lv_event_get_code(e)!=LV_EVENT_CLICKED || renamePanel)return;
 renamePanel=lv_obj_create(root);lv_obj_set_pos(renamePanel,0,0);lv_obj_set_size(renamePanel,480,272);
 lv_obj_set_style_bg_color(renamePanel,lv_color_hex(0x17211E),0);lv_obj_set_style_bg_opa(renamePanel,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(renamePanel,lv_color_hex(0xB7C0BD),0);lv_obj_set_style_border_width(renamePanel,2,0);
 lv_obj_set_style_pad_all(renamePanel,0,0);lv_obj_set_style_radius(renamePanel,0,0);lv_obj_clear_flag(renamePanel,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_t* title=lv_label_create(renamePanel);lv_label_set_text(title,"RENAME KIT");lv_obj_set_pos(title,8,4);lv_obj_set_style_text_color(title,lv_color_white(),0);
 renameInput=lv_textarea_create(renamePanel);lv_obj_set_pos(renameInput,8,24);lv_obj_set_size(renameInput,460,36);
 lv_textarea_set_one_line(renameInput,true);lv_textarea_set_max_length(renameInput,23);
 char nm[24];dtKitCopyCurrentName(nm,sizeof(nm));lv_textarea_set_text(renameInput,nm);
 renameKeyboard=lv_keyboard_create(renamePanel);lv_obj_set_align(renameKeyboard,LV_ALIGN_TOP_LEFT);lv_obj_set_size(renameKeyboard,460,158);lv_obj_set_pos(renameKeyboard,8,65);
 lv_keyboard_set_textarea(renameKeyboard,renameInput);
 kitButton(renamePanel,"OK",8,231,226,31,renameDone,1);kitButton(renamePanel,"CANCEL",242,231,226,31,renameDone,0);
 lv_obj_add_event_cb(renameKeyboard,renameEvent,LV_EVENT_READY,nullptr);
 lv_obj_add_event_cb(renameKeyboard,renameEvent,LV_EVENT_CANCEL,nullptr);
}
static void kitAction(lv_event_t*e){if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;int action=(int)(intptr_t)lv_event_get_user_data(e);
 if(action==1){dtKitRequestLoad(browseSlot);lv_label_set_text(kitInfoLabel,"LOAD requested...");}
 else if(action==2||action==4){saveTarget=(action==4)?browseSlot:dtKitCurrentSlot();lv_obj_clear_flag(kitConfirm,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(kitInfoLabel,action==4?"SAVE AS: confirm destination":"SAVE: confirm overwrite");}
 else if(action==3){dtKitRequestSave(saveTarget);lv_obj_add_flag(kitConfirm,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(kitInfoLabel,"SAVE requested...");}
}
static lv_obj_t* kitButton(lv_obj_t* parent,const char*label,int x,int y,int w,int h,lv_event_cb_t cb,intptr_t data){
 lv_obj_t*b=lv_btn_create(parent);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);lv_obj_set_style_bg_color(b,lv_color_hex(0x344B45),0);lv_obj_set_style_radius(b,4,0);
 lv_obj_t*l=lv_label_create(b);lv_label_set_text(l,label);lv_obj_set_style_text_color(l,lv_color_white(),0);lv_obj_center(l);if(cb==kitBrowse){lv_obj_add_event_cb(b,cb,LV_EVENT_PRESSED,(void*)data);lv_obj_add_event_cb(b,cb,LV_EVENT_LONG_PRESSED_REPEAT,(void*)data);}else lv_obj_add_event_cb(b,cb,LV_EVENT_CLICKED,(void*)data);return b;
}
static void kitOpen(lv_event_t*){
 if(kitPanelOpen)return;kitPanelOpen=true;
 kitPanel=lv_obj_create(root);lv_obj_set_pos(kitPanel,28,24);lv_obj_set_size(kitPanel,424,222);lv_obj_set_style_bg_color(kitPanel,lv_color_hex(0x18221F),0);lv_obj_set_style_bg_opa(kitPanel,LV_OPA_COVER,0);lv_obj_set_style_border_color(kitPanel,lv_color_hex(0xB7C0BD),0);lv_obj_set_style_border_width(kitPanel,2,0);lv_obj_set_style_radius(kitPanel,6,0);lv_obj_clear_flag(kitPanel,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_style_pad_all(kitPanel,0,0);
 lv_obj_t*t=lv_label_create(kitPanel);lv_label_set_text(t,"KIT MANAGER  |  KITS 000-127");lv_obj_set_pos(t,15,10);lv_obj_set_style_text_color(t,lv_color_white(),0);
 kitButton(kitPanel,"X",374,5,34,27,kitClose,0);
 kitButton(kitPanel,"<",24,55,56,44,kitBrowse,-1);kitButton(kitPanel,">",344,55,56,44,kitBrowse,1);
 kitSlotLabel=lv_label_create(kitPanel);lv_obj_set_pos(kitSlotLabel,104,48);lv_obj_set_width(kitSlotLabel,220);lv_obj_set_style_text_align(kitSlotLabel,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_color(kitSlotLabel,lv_color_white(),0);
 kitNameLabel=lv_label_create(kitPanel);lv_obj_set_pos(kitNameLabel,85,77);lv_obj_set_width(kitNameLabel,254);lv_label_set_long_mode(kitNameLabel,LV_LABEL_LONG_DOT);lv_obj_set_style_text_align(kitNameLabel,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_color(kitNameLabel,lv_color_hex(0xB7C0BD),0);
 browseSlot=dtKitCurrentSlot();kitSeenName=dtKitNameRevision();kitUpdateLabel();
 kitButton(kitPanel,"LOAD",16,113,90,39,kitAction,1);kitButton(kitPanel,"SAVE",115,113,90,39,kitAction,2);
 kitButton(kitPanel,"SAVE AS",214,113,94,39,kitAction,4);kitButton(kitPanel,"RENAME",317,113,92,39,renameOpen,0);
 kitConfirm=kitButton(kitPanel,"CONFIRM SAVE",108,162,208,29,kitAction,3);lv_obj_add_flag(kitConfirm,LV_OBJ_FLAG_HIDDEN);
 kitInfoLabel=lv_label_create(kitPanel);lv_label_set_text(kitInfoLabel,dtKitSDReady()?"Select slot, then LOAD or SAVE":"SD unavailable - internal 000-002");lv_obj_set_pos(kitInfoLabel,18,196);lv_obj_set_width(kitInfoLabel,388);lv_obj_set_style_text_color(kitInfoLabel,lv_color_hex(0xB7C0BD),0);
 kitSeenResult=dtKitResultRevision();
}
static uint8_t page=0,bank=0,shownCh=255,shownKit=255;
static uint32_t shownRevision=0;static bool updating=false;
static lv_obj_t* textAt(lv_obj_t* parent,const char* s,int x,int y,const lv_font_t* font=LV_FONT_DEFAULT){lv_obj_t*o=lv_label_create(parent);lv_label_set_text(o,s);lv_obj_set_pos(o,x,y);lv_obj_set_style_text_font(o,font,0);lv_obj_set_style_text_opa(o,LV_OPA_COVER,0);lv_obj_set_style_text_color(o,lv_color_hex(0xFFFFFF),0);lv_obj_clear_flag(o,LV_OBJ_FLAG_CLICKABLE);return o;}
static void styleButton(lv_obj_t* o,uint32_t color){lv_obj_set_style_bg_color(o,lv_color_hex(color),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_STATE_DEFAULT|LV_STATE_PRESSED|LV_STATE_FOCUSED);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);lv_obj_set_style_radius(o,5,0);lv_obj_set_style_border_width(o,0,0);lv_obj_set_style_shadow_width(o,0,0);lv_obj_set_style_pad_all(o,0,0);}
static uint32_t contrastText(uint32_t rgb){
 uint32_t r=(rgb>>16)&255,g=(rgb>>8)&255,b=rgb&255;
 return (299*r+587*g+114*b)>=150000 ? 0x111615 : 0xFFFFFF;
}
// Overlay labels are siblings of the buttons. This avoids LVGL button-state
// style inheritance and child draw-order/clipping issues seen on hardware.
static lv_obj_t* overlayLabel(const char* text,int x,int y,int w,int h){
 lv_obj_t* label=lv_label_create(root);
 lv_label_set_text(label,text);
 lv_obj_set_pos(label,x,y);
 lv_obj_set_size(label,w,h);
 lv_label_set_long_mode(label,LV_LABEL_LONG_CLIP);
 lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_CENTER,0);
 lv_obj_set_style_text_font(label,LV_FONT_DEFAULT,0);
 lv_obj_set_style_text_color(label,lv_color_hex(0xFFFFFF),0);
 lv_obj_set_style_text_opa(label,LV_OPA_COVER,0);
 lv_obj_clear_flag(label,LV_OBJ_FLAG_CLICKABLE);
 return label;
}
// Long press a parameter title, not the slider: no sound edit or AUTO lock.
static const char *paramHelp[24]={
 "Selects sine, triangle or saw oscillator.",
 "Oscillator base pitch: about 20 Hz to 5.1 kHz.",
 "Pitch modulation: decay, sine LFO or random.",
 "Bipolar pitch depth. 64 = neutral.\nRange about +/-48 semitones.",
 "Pitch decay time or LFO/random rate,\ndepending on PITCH MODE.",
 "Oscillator amplitude attack.\n0 = immediate onset.",
 "Oscillator amplitude decay time.",
 "Oscillator velocity sensitivity.\nHigher values increase dynamic response.",
 "Noise filter type: low, band or high pass.",
 "Noise filter cutoff: about 20 Hz to 20 kHz.",
 "Noise filter resonance (Q).\nHigher values emphasize the cutoff.",
 "Noise envelope: exponential to linear,\nor a multi-hit clap envelope.",
 "Noise amplitude attack.\n0 = immediate onset.",
 "Noise amplitude decay time.",
 "Below 64: mono noise.\n64 and above: stereo noise.",
 "Noise velocity sensitivity.\nDisplayed range 4-103; internally 0-127.",
 "Balance oscillator and noise.\n0 = oscillator, 127 = noise.",
 "Drive and saturation.\n0 = bypass; higher values add distortion.",
 "EQ center frequency: about 50 Hz to 9.5 kHz.",
 "EQ cut or boost. 64 = neutral.",
 "Drum output level after distortion.",
 "Stereo position. 0 = left, 127 = right.",
 "Choke group: 0 off; 32/64/96 start\ngroups 1/2/3. Same group cuts other hits.",
 "Oscillator starting phase: 0 to 90 degrees."
};
static lv_obj_t *mainHelp=nullptr;
static uint32_t mainHelpDown=0;static bool mainHelpFired=false;
static void mainHelpClose(lv_event_t*){if(!mainHelp)return;lv_obj_add_flag(mainHelp,LV_OBJ_FLAG_HIDDEN);lv_obj_del_async(mainHelp);mainHelp=nullptr;Board::suppressTouchUntilReleased();}
static void mainHelpEvent(lv_event_t *e){
 auto code=lv_event_get_code(e);if(code==LV_EVENT_PRESSED){mainHelpDown=micros();mainHelpFired=false;return;}
 if(code!=LV_EVENT_PRESSING||mainHelpFired||mainHelp||kitPanelOpen||(uint32_t)(micros()-mainHelpDown)<1500000u)return;
 mainHelpFired=true;unsigned i=page*8+bank*4+(uintptr_t)lv_event_get_user_data(e);if(i>=24)return;
 mainHelp=lv_obj_create(root);lv_obj_set_pos(mainHelp,0,0);lv_obj_set_size(mainHelp,480,272);lv_obj_set_style_bg_color(mainHelp,lv_color_hex(0x17211E),0);lv_obj_set_style_bg_opa(mainHelp,LV_OPA_COVER,0);lv_obj_set_style_pad_all(mainHelp,0,0);lv_obj_set_style_border_width(mainHelp,0,0);lv_obj_set_style_radius(mainHelp,0,0);lv_obj_clear_flag(mainHelp,LV_OBJ_FLAG_SCROLLABLE);
 char title[48];snprintf(title,sizeof(title),"HELP | %s",names[i]);textAt(mainHelp,title,12,12);
 auto body=textAt(mainHelp,paramHelp[i],12,56);lv_obj_set_width(body,456);
 char cc[48];snprintf(cc,sizeof(cc),"Factory MIDI CC %u",ccs[i]);textAt(mainHelp,cc,12,150);
 kitButton(mainHelp,"OK",145,214,190,42,mainHelpClose,0);
}
static void padEvent(lv_event_t*e){if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;uint8_t ch=(uintptr_t)lv_event_get_user_data(e);dtSelect(ch);dtTrigger(ch);}
static void kitEvent(lv_event_t*e){if(lv_event_get_code(e)==LV_EVENT_CLICKED)kitOpen(e);}
static void tabEvent(lv_event_t*e){if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;page=(uintptr_t)lv_event_get_user_data(e);bank=0;shownCh=255;}
static void bankEvent(lv_event_t*e){if(lv_event_get_code(e)==LV_EVENT_CLICKED){bank^=1;shownCh=255;}}
static void sliderEvent(lv_event_t*e){if(updating||lv_event_get_code(e)!=LV_EVENT_VALUE_CHANGED)return;uint8_t i=(uintptr_t)lv_event_get_user_data(e);uint8_t val=lv_slider_get_value(slider[i]);dtChangeParam(dtSelected(),(uint8_t)(page*8+bank*4+i),val);if(dtSeqAutomationArmed()){char b[12];if(dtSeqAutomationReady())snprintf(b,sizeof(b),"AUTO %u",val);else snprintf(b,sizeof(b),"WAIT");lv_label_set_text(paramValue[i],b);}}
static void seqOpenEvent(lv_event_t*){if(!kitPanelOpen)dtSeqUIOpen(root);}
void dtUIBegin(){
 root=lv_obj_create(nullptr);lv_obj_clear_flag(root,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_style_bg_color(root,lv_color_hex(0x111615),0);lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);lv_obj_set_style_text_color(root,lv_color_hex(0xFFFFFF),0);lv_obj_set_style_pad_all(root,0,0);lv_obj_set_style_border_width(root,0,0);lv_scr_load(root);
 textAt(root,"RealTimeAudioLab",8,3);textAt(root,"DRUMTRONIQUE",183,3);
 kitButton(root,"SEQ",8,23,66,29,seqOpenEvent,0);
 loadErrorLabel=lv_label_create(root);lv_obj_set_pos(loadErrorLabel,80,28);lv_obj_set_width(loadErrorLabel,244);lv_label_set_long_mode(loadErrorLabel,LV_LABEL_LONG_CLIP);lv_obj_set_style_text_color(loadErrorLabel,lv_color_hex(0xFFB78C),0);lv_obj_set_style_text_opa(loadErrorLabel,LV_OPA_COVER,0);lv_label_set_text(loadErrorLabel,"");
 kitBtn=lv_btn_create(root);lv_obj_set_pos(kitBtn,330,23);lv_obj_set_size(kitBtn,142,29);styleButton(kitBtn,0x303C37);lv_obj_add_event_cb(kitBtn,kitEvent,LV_EVENT_CLICKED,nullptr);kitText=textAt(kitBtn,"KIT: CLASSIC",4,6);lv_obj_set_style_text_font(kitText,LV_FONT_DEFAULT,0);
 for(int i=0;i<10;i++){pad[i]=lv_btn_create(root);lv_obj_set_pos(pad[i],7+i*47,58);lv_obj_set_size(pad[i],43,47);styleButton(pad[i],0x28332E);lv_obj_add_event_cb(pad[i],padEvent,LV_EVENT_CLICKED,(void*)(uintptr_t)i);padText[i]=overlayLabel(drums[i],7+i*47,63,43,20);lv_obj_t*line=lv_obj_create(pad[i]);lv_obj_set_pos(line,6,29);lv_obj_set_size(line,31,10);lv_obj_set_style_bg_color(line,lv_color_hex(drumColors[i]),0);lv_obj_set_style_bg_opa(line,LV_OPA_COVER,0);lv_obj_set_style_border_width(line,0,0);lv_obj_set_style_radius(line,2,0);lv_obj_set_style_pad_all(line,0,0);lv_obj_clear_flag(line,LV_OBJ_FLAG_CLICKABLE);}
 const char* tabs[]={"OSC","NOISE","MIX"};for(int i=0;i<3;i++){tab[i]=lv_btn_create(root);lv_obj_set_pos(tab[i],7+i*107,112);lv_obj_set_size(tab[i],100,27);styleButton(tab[i],0x27342F);lv_obj_add_event_cb(tab[i],tabEvent,LV_EVENT_CLICKED,(void*)(uintptr_t)i);tabText[i]=overlayLabel(tabs[i],7+i*107,117,100,20);}
 bankButton=lv_btn_create(root);lv_obj_set_pos(bankButton,354,112);lv_obj_set_size(bankButton,118,27);styleButton(bankButton,0x303C37);lv_obj_add_event_cb(bankButton,bankEvent,LV_EVENT_CLICKED,nullptr);bankText=overlayLabel("PARAM 1-4",354,117,118,20);
 for(int i=0;i<4;i++){int x=7+i*118;card[i]=lv_obj_create(root);lv_obj_set_pos(card[i],x,146);lv_obj_set_size(card[i],112,85);lv_obj_set_style_bg_color(card[i],lv_color_hex(0x26302C),0);lv_obj_set_style_bg_opa(card[i],LV_OPA_COVER,0);lv_obj_set_style_border_width(card[i],0,0);lv_obj_set_style_radius(card[i],4,0);lv_obj_set_style_pad_all(card[i],0,0);lv_obj_set_style_text_color(card[i],lv_color_hex(0xFFFFFF),0);lv_obj_clear_flag(card[i],LV_OBJ_FLAG_SCROLLABLE);paramName[i]=textAt(card[i],"PARAM",5,5);lv_obj_set_width(paramName[i],102);lv_obj_add_flag(paramName[i],LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(paramName[i],mainHelpEvent,LV_EVENT_PRESSED,(void*)(uintptr_t)i);lv_obj_add_event_cb(paramName[i],mainHelpEvent,LV_EVENT_PRESSING,(void*)(uintptr_t)i);paramValue[i]=textAt(card[i],"0",5,27);slider[i]=lv_slider_create(card[i]);lv_obj_set_pos(slider[i],7,70);lv_obj_set_size(slider[i],98,7);lv_slider_set_range(slider[i],0,127);lv_obj_set_style_bg_color(slider[i],lv_color_hex(0x49534F),LV_PART_MAIN);lv_obj_set_style_bg_opa(slider[i],LV_OPA_COVER,LV_PART_MAIN);lv_obj_set_style_bg_color(slider[i],lv_color_hex(0xFF7948),LV_PART_INDICATOR);lv_obj_set_style_bg_opa(slider[i],LV_OPA_TRANSP,LV_PART_KNOB);lv_obj_set_style_pad_all(slider[i],0,LV_PART_KNOB);lv_obj_add_event_cb(slider[i],sliderEvent,LV_EVENT_VALUE_CHANGED,(void*)(uintptr_t)i);}
 footer=lv_obj_create(root);lv_obj_set_pos(footer,7,238);lv_obj_set_size(footer,466,30);lv_obj_set_style_bg_color(footer,lv_color_hex(0xFF7948),0);lv_obj_set_style_bg_opa(footer,LV_OPA_COVER,0);lv_obj_set_style_border_width(footer,0,0);lv_obj_set_style_radius(footer,5,0);lv_obj_set_style_pad_all(footer,0,0);lv_obj_clear_flag(footer,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_style_text_color(footer,lv_color_hex(0x111615),0);status=overlayLabel("1 BD OSC",16,243,135,20);lv_obj_set_style_text_align(status,LV_TEXT_ALIGN_LEFT,0);pageText=overlayLabel("KIT 000",156,243,309,20);lv_obj_set_style_text_align(pageText,LV_TEXT_ALIGN_RIGHT,0);lv_label_set_long_mode(pageText,LV_LABEL_LONG_DOT);
 for(int i=0;i<10;i++)lv_obj_move_foreground(padText[i]);
 for(int i=0;i<3;i++)lv_obj_move_foreground(tabText[i]);
 lv_obj_move_foreground(bankText);lv_obj_move_foreground(status);lv_obj_move_foreground(pageText);
}
void dtUIRefresh(){
 if(dtSeqUIRefresh())return;
 uint32_t resultRev=dtKitResultRevision();
 if(seenGlobalResult!=resultRev){
  seenGlobalResult=resultRev;
  if(dtKitLastOperationType()==1 && dtKitLastResult()<0){
   char msg[48];snprintf(msg,sizeof(msg),"KIT %03d: LOAD ERROR",dtKitLastOperationSlot());
   lv_label_set_text(loadErrorLabel,msg);loadErrorUntil=millis()+4000;
  }else if(dtKitLastResult()>0){lv_label_set_text(loadErrorLabel,"");loadErrorUntil=0;}
 }
 if(loadErrorUntil && (int32_t)(millis()-loadErrorUntil)>=0){lv_label_set_text(loadErrorLabel,"");loadErrorUntil=0;}
 if(kitPanelOpen && kitNameLabel && kitSeenName!=dtKitNameRevision()){
  kitSeenName=dtKitNameRevision();
  if(dtKitNameSlot()==browseSlot){char slotText[16];snprintf(slotText,sizeof(slotText),"KIT %03u",(unsigned)browseSlot);lv_label_set_text(kitSlotLabel,slotText);char nm[32];dtKitCopyName(nm,sizeof(nm));lv_label_set_text(kitNameLabel,dtKitNameValid()?nm:"EMPTY / INVALID");}
 }
 if(kitPanelOpen && kitInfoLabel && kitSeenResult!=dtKitResultRevision()){kitSeenResult=dtKitResultRevision();if(dtKitLastResult()==1){browseSlot=dtKitCurrentSlot();lv_obj_add_flag(kitConfirm,LV_OBJ_FLAG_HIDDEN);dtKitRequestName(browseSlot);}lv_label_set_text(kitInfoLabel,dtKitLastResult()==1?"Operation successful":"Operation FAILED - check SD/slot");}
 static bool shownDirty=false,shownAuto=false,shownAutoReady=false;bool dirty=dtKitDirty(),autoRec=dtSeqAutomationArmed(),autoReady=autoRec&&dtSeqAutomationReady();
 uint8_t ch=dtSelected(),kit=dtKit();uint32_t rev=dtRevision();uint32_t nameRev=dtKitCurrentRevision();if(ch==shownCh&&kit==shownKit&&rev==shownRevision&&nameRev==kitSeenCurrent&&dirty==shownDirty&&autoRec==shownAuto&&autoReady==shownAutoReady)return;shownDirty=dirty;shownAuto=autoRec;shownAutoReady=autoReady;kitSeenCurrent=nameRev;uint8_t v[24];dtSnapshot(ch,v);updating=true;
 uint32_t accent=drumColors[ch];
 for(int i=0;i<10;i++){
  uint32_t bg=(i==ch)?drumColors[i]:0x28332E;
  lv_obj_set_style_bg_color(pad[i],lv_color_hex(bg),0);
  lv_obj_set_style_text_color(padText[i],lv_color_hex(contrastText(bg)),0);lv_obj_set_style_text_opa(padText[i],LV_OPA_COVER,0);
  lv_obj_set_style_border_color(pad[i],lv_color_hex(0xFFFFFF),0);
  lv_obj_set_style_border_width(pad[i],i==ch?2:0,0);
 }
 for(int i=0;i<3;i++){
  uint32_t bg=(i==page)?accent:0x27342F;
  lv_obj_set_style_bg_color(tab[i],lv_color_hex(bg),0);
  lv_obj_set_style_text_color(tab[i],lv_color_hex(contrastText(bg)),0);lv_obj_set_style_text_color(tabText[i],lv_color_hex(contrastText(bg)),0);
 }
 lv_obj_set_style_bg_color(bankButton,lv_color_hex(accent),0);
 lv_obj_set_style_text_color(bankButton,lv_color_hex(contrastText(accent)),0);lv_obj_set_style_text_color(bankText,lv_color_hex(contrastText(accent)),0);lv_obj_set_style_text_opa(bankText,LV_OPA_COVER,0);
 lv_obj_set_style_bg_color(footer,lv_color_hex(accent),0);
 lv_obj_set_style_text_color(footer,lv_color_hex(contrastText(accent)),0);
 lv_obj_set_style_text_color(status,lv_color_hex(contrastText(accent)),0);
 lv_obj_set_style_text_color(pageText,lv_color_hex(contrastText(accent)),0);
 char b[48];char activeName[24];dtKitCopyCurrentName(activeName,sizeof(activeName));if(dtKitInternalFallback())snprintf(b,sizeof(b),"INT: %.13s",activeName);else snprintf(b,sizeof(b),"KIT: %.13s",activeName);lv_label_set_text(kitText,b);snprintf(b,sizeof(b),"PARAM %d-%d",bank*4+1,bank*4+4);lv_label_set_text(bankText,b);
 for(int i=0;i<4;i++){
  lv_obj_set_style_bg_color(slider[i],lv_color_hex(accent),LV_PART_INDICATOR);
  lv_obj_set_style_text_color(paramName[i],lv_color_hex(0xFFFFFF),0);lv_obj_set_style_text_opa(paramName[i],LV_OPA_COVER,0);
  lv_obj_set_style_text_color(paramValue[i],lv_color_hex(0xFFFFFF),0);lv_obj_set_style_text_opa(paramValue[i],LV_OPA_COVER,0);
  int p=page*8+bank*4+i;snprintf(b,sizeof(b),"%s",names[p]);lv_label_set_text(paramName[i],b);lv_slider_set_value(slider[i],v[p],LV_ANIM_OFF);if(p==15)snprintf(b,sizeof(b),"%u",(unsigned)(4+((unsigned)v[p]*99+63)/127));else snprintf(b,sizeof(b),"%u",(unsigned)v[p]);lv_label_set_text(paramValue[i],b);}
 snprintf(b,sizeof(b),"%d %s  %s",ch+1,drums[ch],page==0?"OSC":page==1?"NOISE":"MIX");lv_label_set_text(status,autoRec?(autoReady?"REC AUTO":"AUTO WAIT"):b);snprintf(b,sizeof(b),"%sKIT %03u %s%s",dirty?"* ":"",(unsigned)dtKitCurrentSlot(),activeName,dtKitInternalFallback()?" (INT)":"");lv_label_set_text(pageText,b);updating=false;shownCh=ch;shownKit=kit;shownRevision=rev;
}
