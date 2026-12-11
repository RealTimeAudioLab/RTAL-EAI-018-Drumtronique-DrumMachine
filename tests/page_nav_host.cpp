// Exercise the actual GUI visibility/text helper with mock LVGL objects.
#include <cassert>
#include <string>
#include "../DT_SeqUI.cpp"
static lv_obj_t leftObj, textObj, rightObj;
static bool hidden[3]{};
static std::string caption;
static int idx(lv_obj_t* o){assert(o==&leftObj||o==&textObj||o==&rightObj);return o==&leftObj?0:o==&textObj?1:2;}
void lv_obj_add_flag(lv_obj_t* o,int flag){assert(flag==LV_OBJ_FLAG_HIDDEN);hidden[idx(o)]=true;}
void lv_obj_clear_flag(lv_obj_t* o,int flag){assert(flag==LV_OBJ_FLAG_HIDDEN);hidden[idx(o)]=false;}
const char* lv_label_get_text(const lv_obj_t* o){assert(o==&textObj);return caption.c_str();}
void lv_label_set_text(lv_obj_t* o,const char* s){assert(o==&textObj);caption=s;}
int main(){
 pagePrev=&leftObj;pageLabel=&textObj;pageNext=&rightObj;
 for(unsigned len=1;len<=64;++len){
  const unsigned count=(len+15)/16;assert(stepPageCount(len)==count);
  for(page=0;page<count;++page){
   refreshPageNav(len);
   for(bool h:hidden)assert(h==(count==1));
   if(count>1)assert(caption==std::to_string(page+1)+"/"+std::to_string(count));
  }
 }
 page=0;refreshPageNav(16);for(bool h:hidden)assert(h);
 refreshPageNav(32);for(bool h:hidden)assert(!h);assert(caption=="1/2");
 puts("PASS: actual page-nav helper visibility/text for lengths 1..64, hide/show transitions");
}
