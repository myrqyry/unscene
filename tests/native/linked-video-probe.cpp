#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>
#include <QApplication>
#include <QTimer>
#include <QWidget>
#include <QLabel>
#include <QToolButton>
#include <QMenu>
#include <QMainWindow>
#include <QAction>
#include <atomic>
#include <cstring>
#include <array>
OBS_DECLARE_MODULE()
static std::atomic<int> creates{0},originalFrames{0},branchA{0},branchB{0},errors{0};
static std::atomic<bool> stalled{false};
static obs_source_t *original=nullptr,*a=nullptr,*b=nullptr,*tap=nullptr;
static obs_sceneitem_t *itemA=nullptr,*itemB=nullptr,*originalItem=nullptr;
static QString programId;
static const char* name(void*){return "Linked video fixture";}
struct Fixture{obs_source_t*self;std::array<uint8_t,64*32*4> pixels{};};
static void* create(obs_data_t*,obs_source_t*s){++creates;return new Fixture{s};}
static void tick(void*p,float){
 auto*f=static_cast<Fixture*>(p);if(stalled||!obs_source_showing(f->self))return;
 f->pixels.fill(42);
 obs_source_frame frame{};frame.data[0]=f->pixels.data();frame.linesize[0]=64*4;frame.width=64;frame.height=32;frame.format=VIDEO_FORMAT_BGRA;frame.full_range=true;frame.timestamp=os_gettime_ns();
 obs_source_output_video(f->self,&frame);
}
struct Probe{int mode;uint64_t last=0;};
static void* probeCreate(obs_data_t*d,obs_source_t*){return new Probe{int(obs_data_get_int(d,"mode"))};}
static obs_source_frame* probeVideo(void*p,obs_source_frame*f){
 auto&s=*static_cast<Probe*>(p);
 if(!f||f->width!=64||f->height!=32||f->data[0][0]!=42||f->timestamp<=s.last){++errors;return f;}
 s.last=f->timestamp;
 if(s.mode==0){++originalFrames;f->data[0][0]=77;}
 if(s.mode==1){++branchA;f->data[0][0]=99;}
 if(s.mode==2){++branchB;f->data[0][0]=123;}
 return f;
}
static void addProbe(obs_source_t*s,int mode){
 auto*d=obs_data_create();obs_data_set_int(d,"mode",mode);
 auto*f=obs_source_create_private("unscene_link_probe_filter","Verify and modify",d);obs_data_release(d);
 obs_source_filter_add(s,f);obs_source_release(f);
}
static bool renderedFrame(obs_source_t*s){
 obs_enter_graphics();
 auto*render=gs_texrender_create(GS_RGBA,GS_ZS_NONE);
 auto*stage=gs_stagesurface_create(64,32,GS_RGBA);
 bool visible=false;
 if(render&&stage&&gs_texrender_begin(render,64,32)){
  gs_blend_state_push();gs_blend_function(GS_BLEND_ONE,GS_BLEND_ZERO);
  gs_projection_push();gs_matrix_push();gs_matrix_identity();
  vec4 zero;vec4_zero(&zero);gs_clear(GS_CLEAR_COLOR,&zero,0,0);
  gs_ortho(0,64,0,32,-100,100);
  obs_source_video_render(s);
  gs_matrix_pop();gs_projection_pop();gs_blend_state_pop();gs_texrender_end(render);
  gs_stage_texture(stage,gs_texrender_get_texture(render));
  uint8_t*data=nullptr;uint32_t stride=0;
  if(gs_stagesurface_map(stage,&data,&stride)){
   if(data&&stride>=64*4){
    auto*p=data+16*stride+32*4;
    visible=p[0]>5||p[1]>5||p[2]>5;
   }
   gs_stagesurface_unmap(stage);
  }
 }
 if(stage)gs_stagesurface_destroy(stage);
 if(render)gs_texrender_destroy(render);
 obs_leave_graphics();return visible;
}
static void setHold(obs_source_t*s,bool value){
 auto*d=obs_data_create();obs_data_set_bool(d,"hold_last_frame",value);
 obs_source_update(s,d);obs_data_release(d);
}
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"LINKCHECK %s=%d",n,ok);}
static void finish(){
 if(originalItem)obs_sceneitem_remove(originalItem);
 if(itemA)obs_sceneitem_remove(itemA);
 if(itemB)obs_sceneitem_remove(itemB);
 obs_source_release(a);obs_source_release(b);obs_source_release(tap);obs_source_release(original);
 QTimer::singleShot(300,qApp,[]{static_cast<QWidget*>(obs_frontend_get_main_window())->close();});
}
static QToolButton *rowMenu(const QString &name){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *dock=main->findChild<QWidget*>("UnsceneContent");
 if(dock)for(auto *label:dock->findChildren<QLabel*>()){
  if(label->accessibleName()!=name||!label->isVisible())continue;
  auto *row=label->parentWidget()->parentWidget();
  for(auto *button:row->findChildren<QToolButton*>())
   if(button->accessibleName()=="More actions")return button;
 }
 return nullptr;
}
static bool menuAction(const QString &text){
 auto *menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());bool ok=false;
 if(menu){for(auto *a:menu->actions())if(a->text()==text&&a->isEnabled()){a->trigger();ok=true;break;}menu->close();}
 return ok;
}
static void verifyFlow(){
 auto *m=obs_get_module("unscene");auto*lib=m?obs_get_module_lib(m):nullptr;
 using Create=obs_source_t*(*)(obs_source_t*,const char*,obs_source_t**);
 auto make=lib?reinterpret_cast<Create>(os_dlsym(lib,"unscene_create_linked_video_v1")):nullptr;
 check("native_adapter",make!=nullptr);
 a=obs_get_source_by_name("Test capture linked video");
 auto *s=obs_frontend_get_current_scene();auto *scene=obs_scene_from_source(s);
 if(a)itemA=obs_scene_find_source(scene,obs_source_get_name(a));
 b=make?make(original,"Branch B",nullptr):nullptr;
 obs_source_enum_filters(original,[](obs_source_t*,obs_source_t*f,void*){if(!strcmp(obs_source_get_id(f),"unscene_async_video_tap"))tap=obs_source_get_ref(f);},nullptr);
 check("one_input_two_branches",a&&b&&a!=b&&creates==1&&tap);
 if(!a||!b||!tap||!itemA){obs_source_release(s);finish();return;}
 vec2 pos{};obs_sceneitem_get_pos(itemA,&pos);
 check("clipboard_transform_and_program",pos.x==37&&pos.y==59&&obs_sceneitem_locked(itemA)&&QString::fromUtf8(obs_source_get_uuid(s))==programId);
 auto*props=obs_source_properties(a);
 auto*hold=props?obs_properties_get(props,"hold_last_frame"):nullptr;
 check("hold_property",hold&&obs_property_get_type(hold)==OBS_PROPERTY_BOOL);
 if(props)obs_properties_destroy(props);
 setHold(a,true);
 addProbe(a,1);addProbe(b,2);
 itemB=obs_scene_add(scene,b);obs_source_release(s);
 check("placed",itemA&&itemB);
 QTimer::singleShot(2300,qApp,[]{
  blog(LOG_INFO,"LINKDETAIL frames original=%d branchA=%d branchB=%d errors=%d",originalFrames.load(),branchA.load(),branchB.load(),errors.load());
  check("only_branches_keep_capture_showing",obs_source_showing(original)&&originalFrames>10);
  check("independent_frame_data_and_timestamps",branchA>10&&branchB>10&&errors==0);
  obs_source_set_name(original,"Renamed capture");
  const auto previous=branchA.load();
  QTimer::singleShot(600,qApp,[previous]{
   check("rename_keeps_link",branchA>previous);
   check("both_render_before_loss",renderedFrame(a)&&renderedFrame(b));
   stalled=true;
   QTimer::singleShot(2700,qApp,[]{
    check("held_frame_visible_during_stall",renderedFrame(a));
    check("default_frame_clears_during_stall",!renderedFrame(b));
    const auto stalledA=branchA.load(),stalledB=branchB.load();
    stalled=false;
    QTimer::singleShot(1100,qApp,[stalledA,stalledB]{
     check("both_branches_recover_after_stall",branchA>stalledA+5&&branchB>stalledB+5&&renderedFrame(a)&&renderedFrame(b)&&errors==0);
     obs_source_filter_remove(original,tap);
     const auto beforeA=branchA.load(),beforeB=branchB.load();
     QTimer::singleShot(1100,qApp,[beforeA,beforeB]{
      check("tap_removed_releases_input",!obs_source_showing(original));
      check("tap_removed_stops_frames",branchA<=beforeA+2&&branchB<=beforeB+2);
      check("held_frame_visible_after_loss",renderedFrame(a));
      check("default_frame_clears_after_loss",!renderedFrame(b));
      setHold(a,false);
      QTimer::singleShot(700,qApp,[]{
       check("disabling_hold_clears_missing_input",!renderedFrame(a));
       finish();
      });
     });
    });
   });
  });
 });
}
static void run(){
 auto *m=obs_get_module("unscene");auto*lib=m?obs_get_module_lib(m):nullptr;
 using Reveal=bool(*)(const char*,const char*);
 auto reveal=lib?reinterpret_cast<Reveal>(os_dlsym(lib,"unscene_reveal_placement_v1")):nullptr;
 auto *current=obs_frontend_get_current_scene();
 programId=QString::fromUtf8(obs_source_get_uuid(current));
 auto programName=QString::fromUtf8(obs_source_get_name(current));
 obs_frontend_source_list list{};obs_frontend_get_scenes(&list);
 obs_source_t *inactive=nullptr;
 for(size_t i=0;i<list.sources.num;++i)if(list.sources.array[i]!=current&&QString::fromUtf8(obs_source_get_name(list.sources.array[i]))=="Inactive fixture"){inactive=list.sources.array[i];break;}
 if(!inactive||!reveal){check("clipboard_fixture",false);obs_frontend_source_list_free(&list);obs_source_release(current);finish();return;}
 original=obs_source_create("unscene_link_probe_input","Test capture",nullptr,nullptr);addProbe(original,0);
 auto *scene=obs_scene_from_source(inactive);originalItem=obs_scene_add(scene,original);
 vec2 pos{37,59};obs_sceneitem_set_pos(originalItem,&pos);obs_sceneitem_set_locked(originalItem,true);
 auto root=QString::fromUtf8(obs_source_get_uuid(inactive));
 auto key=root+"/"+QString::number(obs_sceneitem_get_id(originalItem))+":"+QString::fromUtf8(obs_source_get_uuid(original));
 obs_frontend_source_list_free(&list);obs_source_release(current);
 QTimer::singleShot(500,qApp,[=]{
  bool ok=reveal(root.toUtf8().constData(),key.toUtf8().constData());
  auto *button=rowMenu("Test capture");
  check("clipboard_fixture",ok&&button);
  if(!ok||!button){finish();return;}
  button->click();
  QTimer::singleShot(200,qApp,[=]{
   bool copied=menuAction("Copy source");check("copy_menu",copied);
   auto *dest=rowMenu(programName);if(!copied||!dest){finish();return;}
   dest->click();
   QTimer::singleShot(200,qApp,[]{
    bool pasted=menuAction("Paste (linked asynchronous video)");check("paste_menu",pasted);
    if(!pasted){finish();return;}
    QTimer::singleShot(500,qApp,verifyFlow);
   });
  });
 });
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3500,qApp,run);}
bool obs_module_load(){
 obs_source_info input{};input.id="unscene_link_probe_input";input.type=OBS_SOURCE_TYPE_INPUT;input.output_flags=OBS_SOURCE_ASYNC_VIDEO;
 input.get_name=name;input.create=create;input.destroy=[](void*p){delete static_cast<Fixture*>(p);};input.video_tick=tick;obs_register_source(&input);
 obs_source_info filter{};filter.id="unscene_link_probe_filter";filter.type=OBS_SOURCE_TYPE_FILTER;filter.output_flags=OBS_SOURCE_ASYNC_VIDEO;
 filter.get_name=name;filter.create=probeCreate;filter.destroy=[](void*p){delete static_cast<Probe*>(p);};filter.filter_video=probeVideo;obs_register_source(&filter);
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
