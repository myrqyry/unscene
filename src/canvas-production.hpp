// Native canvas operations. All functions are GUI-thread operations.
// No output starts, name fallback, main-program changes, or private source reuse.
#pragma once
#include <obs.h>
#include <graphics/vec2.h>
#include <QString>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QList>
#include <memory>
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>
namespace unscene {
using CanvasRef=std::unique_ptr<obs_canvas_t,decltype(&obs_canvas_release)>;
using CanvasSource=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
using CanvasScene=std::unique_ptr<obs_scene_t,decltype(&obs_scene_release)>;
using CanvasItem=std::unique_ptr<obs_sceneitem_t,decltype(&obs_sceneitem_release)>;
inline QString canvasSourceId(obs_source_t *s){return s?QString::fromUtf8(obs_source_get_uuid(s)):QString{};}
inline QString canvasId(obs_canvas_t *c){return c?QString::fromUtf8(obs_canvas_get_uuid(c)):QString{};}
inline bool activateCanvasScene(obs_canvas_t *canvas,obs_source_t *scene){
 if(!canvas||!scene||obs_canvas_removed(canvas)||(obs_canvas_get_flags(canvas)&MAIN)||obs_source_removed(scene)||!obs_source_is_scene(scene))return false;
 CanvasRef owner(obs_source_get_canvas(scene),obs_canvas_release);if(owner.get()!=canvas)return false;
 obs_canvas_set_channel(canvas,0,scene);CanvasSource current(obs_canvas_get_channel(canvas,0),obs_source_release);return current.get()==scene;
}
inline std::vector<CanvasItem> canvasItems(obs_scene_t *scene){
 std::vector<CanvasItem> items;
 obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t *item,void *opaque){
  auto &list=*static_cast<std::vector<CanvasItem>*>(opaque);
  obs_sceneitem_addref(item);list.emplace_back(item,obs_sceneitem_release);return true;
 },&items);return items;
}
enum class CanvasLayout {Pixels,Fit,Fill};
struct CanvasMapping {double scale=1,x=0,y=0;};
inline bool copyCanvasItem(obs_sceneitem_t *from,obs_sceneitem_t *to,const CanvasMapping &mapping={}){

 if(!from||!to)return false;
 obs_transform_info transform{};obs_sceneitem_crop crop{};
 obs_sceneitem_get_info2(from,&transform);obs_sceneitem_get_crop(from,&crop);
 transform.pos.x=transform.pos.x*mapping.scale+mapping.x;
 transform.pos.y=transform.pos.y*mapping.scale+mapping.y;
 transform.scale.x*=mapping.scale;transform.scale.y*=mapping.scale;
 transform.bounds.x*=mapping.scale;transform.bounds.y*=mapping.scale;
 for(float value:{transform.pos.x,transform.pos.y,transform.scale.x,transform.scale.y,
                  transform.bounds.x,transform.bounds.y,transform.rot})
  if(!std::isfinite(value))return false;
 obs_sceneitem_defer_update_begin(to);
 obs_sceneitem_set_info2(to,&transform);obs_sceneitem_set_crop(to,&crop);
 obs_sceneitem_set_scale_filter(to,obs_sceneitem_get_scale_filter(from));
 obs_sceneitem_set_blending_method(to,obs_sceneitem_get_blending_method(from));
 obs_sceneitem_set_blending_mode(to,obs_sceneitem_get_blending_mode(from));
 obs_sceneitem_set_visible(to,obs_sceneitem_visible(from));
 obs_sceneitem_set_locked(to,obs_sceneitem_locked(from));
 obs_sceneitem_defer_update_end(to);
 // Visibility transitions own independent runtime state.
 for(bool show:{true,false}){
  if(auto *transition=obs_sceneitem_get_transition(from,show)){
   CanvasSource copy(obs_source_duplicate(transition,obs_source_get_name(transition),true),obs_source_release);
   if(!copy)return false;
   obs_sceneitem_set_transition(to,show,copy.get());
  }
  obs_sceneitem_set_transition_duration(to,show,obs_sceneitem_get_transition_duration(from,show));
 }
 return true;
}
inline CanvasScene cloneCanvasScene(obs_canvas_t *destination,obs_scene_t *original,const QString &name,
                                   const QHash<QString,QString> &replace,QString *error=nullptr,CanvasLayout layout=CanvasLayout::Pixels){
 auto fail=[&](const QString &why){if(error)*error=why;return CanvasScene(nullptr,obs_scene_release);};
 if(error)error->clear();
 if(!destination||!original||obs_canvas_removed(destination)||!(obs_canvas_get_flags(destination)&SCENE_REF)||
    (obs_canvas_get_flags(destination)&MAIN)||name.trimmed()!=name||name.isEmpty()||name.size()>160||name.contains(QChar(0)))
  return fail("Choose a named scene and a non-main canvas that retains scenes.");
 CanvasSource collision(obs_canvas_get_source_by_name(destination,name.toUtf8().constData()),obs_source_release);
 if(collision)return fail("The target canvas already has this name.");
 struct Plan {
  QSet<QString> visiting,visited,leaves;int items=0;
  bool walk(obs_scene_t *scene,int depth){
   if(!scene||depth>24)return false;
   auto *s=obs_scene_get_source(scene);const auto id=canvasSourceId(s);
   if(id.isEmpty()||obs_source_removed(s)||obs_obj_is_private(s)||visiting.contains(id))return false;
   if(visited.contains(id))return true;
   visiting.insert(id);
   for(const auto &item:canvasItems(scene)){
    if(++items>2048)return false;
    auto *child=obs_sceneitem_get_source(item.get());
    if(!child||obs_source_removed(child)||obs_obj_is_private(child))return false;
    auto *nested=obs_sceneitem_is_group(item.get())?obs_sceneitem_group_get_scene(item.get()):obs_scene_from_source(child);
    if(nested){if(!walk(nested,depth+1))return false;}
    else leaves.insert(canvasSourceId(child));
   }
   visiting.remove(id);visited.insert(id);return true;
  }
 } plan;
 if(!plan.walk(original,0))return fail("Composition is invalid, recursive, private or exceeds clone limits.");
 CanvasMapping mapping;
 if(layout!=CanvasLayout::Pixels){
  if(layout!=CanvasLayout::Fit&&layout!=CanvasLayout::Fill)return fail("Unknown layout mode.");
  // Nested scenes change their own coordinate extent on a different canvas.
  // Until independent component coordinates are supported, reject instead of
  // applying a second scale or changing the meaning of a cropped nested scene.
  if(plan.visited.size()!=1)return fail("Fit and fill currently require a scene without groups or nested scenes. Choose keep pixels for a nested composition.");
  const auto w=obs_source_get_width(obs_scene_get_source(original)),h=obs_source_get_height(obs_scene_get_source(original));
  obs_video_info v{};
  if(!w||!h||!obs_canvas_get_video_info(destination,&v)||!v.base_width||!v.base_height)return fail("Both canvas sizes must be available.");
  const double sx=double(v.base_width)/w,sy=double(v.base_height)/h;
  mapping.scale=layout==CanvasLayout::Fit?std::min(sx,sy):std::max(sx,sy);
  mapping.x=(double(v.base_width)-w*mapping.scale)/2.;
  mapping.y=(double(v.base_height)-h*mapping.scale)/2.;
 }
 QHash<QString,obs_source_t*> replacements;std::vector<CanvasSource> held;
 for(auto it=replace.constBegin();it!=replace.constEnd();++it){
  CanvasSource s(obs_get_source_by_uuid(it.value().toUtf8().constData()),obs_source_release);
  if(!plan.leaves.contains(it.key())||!s||obs_source_removed(s.get())||obs_obj_is_private(s.get())||obs_source_get_type(s.get())!=OBS_SOURCE_TYPE_INPUT)
   return fail("Replacement input is unavailable or not a public leaf input.");
  replacements.insert(it.key(),s.get());held.emplace_back(std::move(s));
 }
 std::vector<CanvasScene> created;
 QHash<QString,obs_scene_t*> cloned;
 auto uniqueName=[&](QString base){
  base=base.left(140);if(base.isEmpty())base="Component";
  for(int i=1;i<=2049;++i){auto candidate=i==1?base:base+" ("+QString::number(i)+")";
   CanvasSource found(obs_canvas_get_source_by_name(destination,candidate.toUtf8().constData()),obs_source_release);
   if(!found)return candidate;
  }return QString{};
 };
 std::function<obs_scene_t*(obs_scene_t*,const QString&,int)> build;
 std::function<bool(obs_scene_t*,obs_scene_t*,int)> populate;
 populate=[&](obs_scene_t *src,obs_scene_t *dst,int depth){
  if(depth>24)return false;
  for(const auto &item:canvasItems(src)){
   auto *child=obs_sceneitem_get_source(item.get());obs_sceneitem_t *out=nullptr;
   if(!child||obs_source_removed(child))return false;
   if(obs_sceneitem_is_group(item.get())){
    auto groupName=uniqueName(QString::fromUtf8(obs_source_get_name(child)));
    if(groupName.isEmpty())return false;
    out=obs_scene_add_group(dst,groupName.toUtf8().constData());if(!out)return false;
    auto *group=obs_sceneitem_group_get_scene(out);
    if(!group||!populate(obs_sceneitem_group_get_scene(item.get()),group,depth+1))return false;
    obs_source_copy_filters(obs_scene_get_source(group),child);
   }else if(auto *nested=obs_scene_from_source(child)){
    const auto id=canvasSourceId(child);
    auto *copy=cloned.value(id);
    if(!copy)copy=build(nested,uniqueName(QString::fromUtf8(obs_source_get_name(child))),depth+1);
    if(!copy)return false;
    out=obs_scene_add(dst,obs_scene_get_source(copy));
   }else out=obs_scene_add(dst,replacements.value(canvasSourceId(child),child));
   if(!copyCanvasItem(item.get(),out,mapping))return false;
  }return true;
 };
 build=[&](obs_scene_t *src,const QString &title,int depth)->obs_scene_t*{
  if(depth>24||title.isEmpty()||created.size()>=256)return nullptr;
  CanvasScene scene(obs_canvas_scene_create(destination,title.toUtf8().constData()),obs_scene_release);
  if(!scene)return nullptr;
  auto *raw=scene.get();created.emplace_back(std::move(scene));
  cloned.insert(canvasSourceId(obs_scene_get_source(src)),raw);
  if(!populate(src,raw,depth))return nullptr;
  obs_source_copy_filters(obs_scene_get_source(raw),obs_scene_get_source(src));
  return raw;
 };
 auto *result=build(original,name,0);
 if(!result){
  // These are newly created sources only. No existing scene is modified.
  for(auto &scene:created)obs_canvas_scene_remove(scene.get());
  return fail("OBS rejected a scene item or transition. New scene copies were rolled back.");
 }
 return CanvasScene(obs_scene_get_ref(result),obs_scene_release);
}
}
