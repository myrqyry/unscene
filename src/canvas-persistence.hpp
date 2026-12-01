#pragma once
#include "canvas-production.hpp"
#include <obs-frontend-api.h>
#include <QHash>
#include <QUuid>

namespace unscene {
// OBS 32/33 serializes canvas identity/flags, not its video mix or
// channel. Persist only canvases explicitly created by this manager.
struct ProductionCanvasState {
 uint32_t width=0,height=0;
 QString scene;
};
inline QHash<QString,ProductionCanvasState> &productionCanvases(){
 static QHash<QString,ProductionCanvasState> state;
 return state;
}
inline bool validProductionSize(long long w,long long h){
 return w>=64&&h>=64&&w<=4096&&h<=4096&&w%2==0&&h%2==0&&w*h<=8388608;
}
inline bool ownedCanvasFlags(obs_canvas_t *c){
 return c&&!obs_canvas_removed(c)&&obs_canvas_get_flags(c)==(SCENE_REF|ACTIVATE);
}
inline void rememberProductionCanvas(obs_canvas_t *c,uint32_t w,uint32_t h){
 if(ownedCanvasFlags(c)&&validProductionSize(w,h)&&productionCanvases().size()<32)
  productionCanvases().insert(canvasId(c),{w,h,{}});
}
inline void rememberProductionSelection(obs_canvas_t *c,obs_source_t *scene){
 if(auto it=productionCanvases().find(canvasId(c));it!=productionCanvases().end())
  it->scene=canvasSourceId(scene);
}
inline void productionCanvasSave(obs_data_t *data,bool saving,void*){
 if(!data)return;
 auto &state=productionCanvases();
 using Data=std::unique_ptr<obs_data_t,decltype(&obs_data_release)>;
 using Array=std::unique_ptr<obs_data_array_t,decltype(&obs_data_array_release)>;
 if(saving){
  Array array(obs_data_array_create(),obs_data_array_release);
  obs_frontend_canvas_list list{};obs_frontend_get_canvases(&list);
  for(size_t i=0;i<list.canvases.num;++i){
   auto *c=list.canvases.array[i];
   if(!ownedCanvasFlags(c))continue;
   const auto id=canvasId(c);auto it=state.constFind(id);if(it==state.constEnd())continue;
   Data row(obs_data_create(),obs_data_release);
   obs_data_set_string(row.get(),"uuid",id.toUtf8().constData());
   obs_data_set_int(row.get(),"width",it->width);obs_data_set_int(row.get(),"height",it->height);
   obs_data_set_string(row.get(),"scene",it->scene.toUtf8().constData());
   obs_data_array_push_back(array.get(),row.get());
  }
  obs_frontend_canvas_list_free(&list);
  obs_data_set_array(data,"unscene_production_canvases_v1",array.get());
  return;
 }
 state.clear();
 Array array(obs_data_get_array(data,"unscene_production_canvases_v1"),obs_data_array_release);
 if(!array)return;
 for(size_t i=0;i<obs_data_array_count(array.get())&&i<32;++i){
  Data row(obs_data_array_item(array.get(),i),obs_data_release);
  if(!row)continue;
  const auto id=QString::fromUtf8(obs_data_get_string(row.get(),"uuid"));
  const auto scene=QString::fromUtf8(obs_data_get_string(row.get(),"scene"));
  auto w=obs_data_get_int(row.get(),"width"),h=obs_data_get_int(row.get(),"height");
  if(QUuid(id).isNull()||!validProductionSize(w,h)||(!scene.isEmpty()&&QUuid(scene).isNull())||state.contains(id))continue;
  state.insert(id,{uint32_t(w),uint32_t(h),scene});
 }
 obs_frontend_canvas_list list{};obs_frontend_get_canvases(&list);
 for(size_t i=0;i<list.canvases.num;++i){
  auto *c=list.canvases.array[i];
  if(!ownedCanvasFlags(c))continue;
  auto it=state.constFind(canvasId(c));if(it==state.constEnd())continue;
  // Do not touch a video mix or channel owned by another controller.
  if(obs_canvas_has_video(c))continue;
  obs_video_info video{};if(!obs_get_video_info(&video))continue;
  video.base_width=video.output_width=it->width;video.base_height=video.output_height=it->height;
  if(!obs_canvas_reset_video(c,&video)){
   blog(LOG_WARNING,"[Unscene] Could not restore a production canvas video mix");continue;
  }
  CanvasSource active(obs_canvas_get_channel(c,0),obs_source_release);
  if(active||it->scene.isEmpty())continue;
  CanvasSource scene(obs_get_source_by_uuid(it->scene.toUtf8().constData()),obs_source_release);
  if(scene)activateCanvasScene(c,scene.get());
 }
 obs_frontend_canvas_list_free(&list);
}
}
