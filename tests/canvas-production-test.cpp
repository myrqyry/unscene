#include "../src/canvas-production.hpp"
#include <cstdio>
#include <cmath>
#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <util/bmem.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed: %s\n",#x);return 1;}}while(0)
using namespace unscene;
int main(){
 CHECK(obs_startup("en-US",nullptr,nullptr));
 // Hosted native jobs pass the real renderer built from their pinned SDK.
 // Local installs retain the normal platform graphics module lookup.
 const auto graphics=qgetenv("OBS_CI_TEST_GRAPHICS_MODULE");
 const auto data=qgetenv("OBS_CI_TEST_CORE_DATA");
 if(!data.isEmpty()){
  CHECK(data.endsWith('/'));
  obs_add_data_path(data.constData());
  // Prove that libobs actually resolves the requested pinned data, rather
  // than accepting an unrelated installed OBS or a malformed search path.
  const auto expected=QFileInfo(QString::fromUtf8(data)+"default.effect").canonicalFilePath();
  auto *resolved=obs_find_data_file("default.effect");
  const auto actual=resolved?QFileInfo(QString::fromUtf8(resolved)).canonicalFilePath():QString();
  bfree(resolved);
  CHECK(!expected.isEmpty()&&!actual.isEmpty());
  // An SDK may also install its identical effects in framework resources.
  // Accept that pinned copy, but not different data from a system OBS.
  if(actual!=expected){
   QFile a(actual),e(expected);
   CHECK(a.open(QIODevice::ReadOnly)&&e.open(QIODevice::ReadOnly));
   CHECK(a.readAll()==e.readAll());
  }
 }
#ifdef _WIN32
 const char *fallback="libobs-d3d11";
#elif defined(__APPLE__)
 const char *fallback="libobs-opengl.dylib";
#else
 const char *fallback="libobs-opengl";
#endif
 obs_video_info video{};video.graphics_module=graphics.isEmpty()?fallback:graphics.constData();video.fps_num=30;video.fps_den=1;
 video.base_width=video.output_width=640;video.base_height=video.output_height=480;video.output_format=VIDEO_FORMAT_RGBA;
 CHECK(obs_reset_video(&video)==OBS_VIDEO_SUCCESS);
 obs_source_info info{};info.id="unscene_canvas_fixture";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_VIDEO;
 info.get_name=[](void*){return "Fixture";};info.create=[](obs_data_t*,obs_source_t*s)->void*{return s;};info.destroy=[](void*){};
 info.get_width=[](void*)->uint32_t{return 100;};info.get_height=info.get_width;obs_register_source(&info);
 auto input=CanvasSource(obs_source_create(info.id,"Fixture",nullptr,nullptr),obs_source_release);
 auto replacement=CanvasSource(obs_source_create(info.id,"Replacement",nullptr,nullptr),obs_source_release);
 auto a=CanvasRef(obs_canvas_create("Origin",&video,SCENE_REF),obs_canvas_release);
 auto b=CanvasRef(obs_canvas_create("Destination",&video,SCENE_REF),obs_canvas_release);
 CHECK(a&&b&&input&&replacement);
 auto scene=CanvasScene(obs_canvas_scene_create(a.get(),"Composition"),obs_scene_release);CHECK(scene);
 auto *item=obs_scene_add(scene.get(),input.get());CHECK(item);
 vec2 position{123,45};obs_sceneitem_set_pos(item,&position);
 obs_sceneitem_set_visible(item,false);obs_sceneitem_set_locked(item,true);
 auto nested=CanvasScene(obs_canvas_scene_create(a.get(),"Nested"),obs_scene_release);CHECK(nested);
 CHECK(obs_scene_add(nested.get(),input.get()));CHECK(obs_scene_add(scene.get(),obs_scene_get_source(nested.get())));
 auto copied=cloneCanvasScene(b.get(),scene.get(),"Composition",{{canvasSourceId(input.get()),canvasSourceId(replacement.get())}});
 CHECK(copied);
 auto owner=CanvasRef(obs_source_get_canvas(obs_scene_get_source(copied.get())),obs_canvas_release);CHECK(owner.get()==b.get());
 auto *ci=obs_scene_find_source(copied.get(),"Replacement");CHECK(ci&&obs_sceneitem_get_source(ci)==replacement.get());
 vec2 pos{};obs_sceneitem_get_pos(ci,&pos);CHECK(std::abs(pos.x-123)<0.1&&std::abs(pos.y-45)<0.1&&!obs_sceneitem_visible(ci)&&obs_sceneitem_locked(ci));
 auto *nestedItem=obs_scene_find_source(copied.get(),"Nested");CHECK(nestedItem);
 auto *clonedNested=obs_scene_from_source(obs_sceneitem_get_source(nestedItem));CHECK(clonedNested&&clonedNested!=nested.get());
 CHECK(obs_scene_find_source(clonedNested,"Replacement"));
 CHECK(obs_scene_find_source(scene.get(),"Fixture")&&!obs_scene_find_source(scene.get(),"Replacement"));
 CHECK(!cloneCanvasScene(b.get(),scene.get(),"Composition",{}));
 CHECK(!cloneCanvasScene(b.get(),scene.get(),"Rejected",{{canvasSourceId(input.get()),"missing"}}));
 CHECK(!obs_canvas_get_source_by_name(b.get(),"Rejected"));
 // Different aspect ratios, actual libobs transform readback, no double scaling.
 obs_video_info portrait=video;portrait.base_width=portrait.output_width=480;portrait.base_height=portrait.output_height=640;
 auto tall=CanvasRef(obs_canvas_create("Tall",&portrait,SCENE_REF),obs_canvas_release);CHECK(tall);
 auto flat=CanvasScene(obs_canvas_scene_create(a.get(),"Flat"),obs_scene_release);CHECK(flat);
 auto *f=obs_scene_add(flat.get(),input.get());CHECK(f);
 obs_transform_info infoBefore{};obs_sceneitem_get_info2(f,&infoBefore);
 infoBefore.pos={160,120};infoBefore.scale={-2,3};infoBefore.rot=37;
 infoBefore.bounds_type=OBS_BOUNDS_SCALE_INNER;infoBefore.bounds={200,100};
 obs_sceneitem_set_info2(f,&infoBefore);
 obs_sceneitem_crop crop{3,4,5,6};obs_sceneitem_set_crop(f,&crop);
 auto fitted=cloneCanvasScene(tall.get(),flat.get(),"Fit",{},nullptr,CanvasLayout::Fit);CHECK(fitted);
 auto *fi=obs_scene_find_source(fitted.get(),"Fixture");CHECK(fi);
 obs_transform_info after{};obs_sceneitem_get_info2(fi,&after);
 auto near=[](float a,float b){return std::abs(a-b)<.6f;};
 CHECK(near(after.pos.x,120)&&near(after.pos.y,230)&&near(after.scale.x,-1.5)&&near(after.scale.y,2.25));
 CHECK(near(after.bounds.x,150)&&near(after.bounds.y,75)&&near(after.rot,37));
 obs_sceneitem_crop actual{};obs_sceneitem_get_crop(fi,&actual);CHECK(actual.left==3&&actual.top==4&&actual.right==5&&actual.bottom==6);
 auto filled=cloneCanvasScene(tall.get(),flat.get(),"Fill",{},nullptr,CanvasLayout::Fill);CHECK(filled);
 obs_sceneitem_get_info2(obs_scene_find_source(filled.get(),"Fixture"),&after);
 CHECK(near(after.pos.x,26.67)&&near(after.pos.y,160)&&near(after.bounds.x,266.67));
 obs_sceneitem_get_info2(f,&after);CHECK(near(after.pos.x,160)&&near(after.pos.y,120)&&near(after.scale.x,-2));
 // Same source in two placements: anchor choices cannot be keyed by source alone.
 auto *f2=obs_scene_add(flat.get(),input.get());CHECK(f2);
 vec2 right{600,440};obs_sceneitem_set_pos(f2,&right);
 QHash<int64_t,PlacementAnchor> anchors{
  {obs_sceneitem_get_id(f),{canvasSourceId(input.get()),0,0}},
  {obs_sceneitem_get_id(f2),{canvasSourceId(input.get()),2,2}}
 };
 auto anchored=cloneCanvasScene(tall.get(),flat.get(),"Anchored",{},nullptr,CanvasLayout::Fit,anchors);CHECK(anchored);
 auto placements=canvasItems(anchored.get());CHECK(placements.size()==2);
 obs_sceneitem_get_info2(placements[0].get(),&after);
 CHECK(near(after.pos.x,120)&&near(after.pos.y,90));
 obs_sceneitem_get_info2(placements[1].get(),&after);
 CHECK(near(after.pos.x,450)&&near(after.pos.y,610));
 anchors[obs_sceneitem_get_id(f)].source="wrong";
 CHECK(!cloneCanvasScene(tall.get(),flat.get(),"Bad anchor",{},nullptr,CanvasLayout::Fit,anchors));
 CHECK(!obs_canvas_get_source_by_name(tall.get(),"Bad anchor"));
 placements.clear();anchored.reset();
 // Fixed-size nested component: apply canvas mapping only to its outer placement.
 auto *outer=obs_scene_find_source(scene.get(),"Nested");CHECK(outer);
 vec2 outerPos{80,40};obs_sceneitem_set_pos(outer,&outerPos);
 auto *inside=obs_scene_find_source(nested.get(),"Fixture");CHECK(inside);
 vec2 innerPos{320,240};obs_sceneitem_set_pos(inside,&innerPos);
 auto nestedFit=cloneCanvasScene(tall.get(),scene.get(),"Nested fit",{},nullptr,CanvasLayout::Fit);CHECK(nestedFit);
 auto *outerCopy=obs_scene_find_source(nestedFit.get(),"Nested");
 if(!outerCopy)outerCopy=obs_scene_find_source(nestedFit.get(),"Nested (2)");
 CHECK(outerCopy);
 auto *component=obs_sceneitem_get_source(outerCopy);
 CHECK(obs_source_get_width(component)==640&&obs_source_get_height(component)==480);
 obs_sceneitem_get_info2(outerCopy,&after);
 CHECK(near(after.pos.x,60)&&near(after.pos.y,170)&&near(after.scale.x,.75));
 auto *innerCopy=obs_scene_find_source(obs_scene_from_source(component),"Fixture");CHECK(innerCopy);
 obs_sceneitem_get_info2(innerCopy,&after);
 CHECK(near(after.pos.x,320)&&near(after.pos.y,240)&&near(after.scale.x,1));
 nestedFit.reset();
 fitted.reset();filled.reset();flat.reset();obs_canvas_remove(tall.get());tall.reset();
 CHECK(activateCanvasScene(b.get(),obs_scene_get_source(copied.get())));
 CHECK(!activateCanvasScene(a.get(),obs_scene_get_source(copied.get())));
 auto active=CanvasSource(obs_canvas_get_channel(b.get(),0),obs_source_release);CHECK(active.get()==obs_scene_get_source(copied.get()));
 obs_canvas_set_channel(b.get(),0,nullptr);active.reset();copied.reset();owner.reset();scene.reset();nested.reset();input.reset();replacement.reset();
 obs_canvas_remove(a.get());obs_canvas_remove(b.get());a.reset();b.reset();obs_wait_for_destroy_queue();obs_shutdown();puts("CANVAS_CLONE_PASS=1");
}
