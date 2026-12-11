// Actual DT_SeqUI browse callbacks, isolated via link-time section elimination.
#include <cassert>
#include "../DT_SeqUI.cpp"
static lv_obj_t mgrObj,songObj,modalObj;
static lv_event_code_t eventCode;
static intptr_t direction;
static unsigned patternCalls,songCalls;
static uint8_t patternRequested,songRequested;
lv_event_code_t lv_event_get_code(lv_event_t*){return eventCode;}
void* lv_event_get_user_data(lv_event_t*){return (void*)direction;}
void dtSeqPreview(uint8_t s){++patternCalls;patternRequested=s;}
void dtSongPreview(uint8_t s){++songCalls;songRequested=s;}
static void fire(lv_event_cb_t cb,lv_event_code_t code,intptr_t dir){lv_event_t e{};eventCode=code;direction=dir;cb(&e);}
int main(){
 mgr=&mgrObj; songPanel=nullptr; browse=0; action=1; force=false;
 fire(patternBrowseEvent,LV_EVENT_PRESSED,1);
 assert(browse==1&&patternCalls==1&&patternRequested==1&&action==0&&force);
 fire(patternBrowseEvent,LV_EVENT_CLICKED,1);assert(browse==1&&patternCalls==1);
 for(int i=0;i<127;i++)fire(patternBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,1);
 assert(browse==0&&patternCalls==128&&patternRequested==0);
 action=2;fire(patternBrowseEvent,LV_EVENT_PRESSED,-1);assert(browse==127&&action==0);
 fire(patternBrowseEvent,LV_EVENT_LONG_PRESSED,-1);assert(browse==127&&patternCalls==129);
 for(int i=0;i<127;i++)fire(patternBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,-1);
 assert(browse==0&&patternCalls==256);
 fire(patternBrowseEvent,LV_EVENT_PRESSED,0);assert(patternCalls==256);
 renamePanel=&modalObj;fire(patternBrowseEvent,LV_EVENT_PRESSED,1);assert(patternCalls==256);renamePanel=nullptr;
 songPanel=&songObj;fire(patternBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,1);assert(patternCalls==256);
 songBrowse=127;songConfirm=12;force=false;
 fire(songBrowseEvent,LV_EVENT_PRESSED,1);assert(songBrowse==0&&songRequested==0&&songCalls==1&&songConfirm==-1&&force);
 fire(songBrowseEvent,LV_EVENT_CLICKED,1);assert(songCalls==1);
 songConfirm=13;fire(songBrowseEvent,LV_EVENT_PRESSED,-1);assert(songBrowse==127&&songConfirm==-1&&songCalls==2);
 for(int i=0;i<127;i++)fire(songBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,-1);
 assert(songBrowse==0&&songRequested==0&&songCalls==129);
 for(int i=0;i<128;i++)fire(songBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,1);
 assert(songBrowse==0&&songRequested==0&&songCalls==257);
 songSetup=&modalObj;fire(songBrowseEvent,LV_EVENT_PRESSED,1);assert(songCalls==257);songSetup=nullptr;
 renamePanel=&modalObj;fire(songBrowseEvent,LV_EVENT_PRESSED,1);assert(songCalls==257);renamePanel=nullptr;
 songPanel=nullptr;fire(songBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,1);assert(songCalls==257);
 mgr=nullptr;fire(patternBrowseEvent,LV_EVENT_LONG_PRESSED_REPEAT,-1);assert(patternCalls==256);
 puts("PASS: actual pattern/song browse callbacks: 513 preview requests, +/- wrap, press and repeat, no release step, confirmation cancellation, modal/closed guards");
}
