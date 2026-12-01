#include "../src/canvas-production.hpp"
#include <cstdio>
#include <cmath>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed: %s\n",#x);return 1;}}while(0)
using namespace unscene;
int main(){
 CHECK(obs_startup("en-US",nullptr,nullptr));
 obs_video_info video{};video.graphics_module="libobs-opengl";video.fps_num=30;video.fps_den=1;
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
 CHECK(activateCanvasScene(b.get(),obs_scene_get_source(copied.get())));
 CHECK(!activateCanvasScene(a.get(),obs_scene_get_source(copied.get())));
 auto active=CanvasSource(obs_canvas_get_channel(b.get(),0),obs_source_release);CHECK(active.get()==obs_scene_get_source(copied.get()));
 obs_canvas_set_channel(b.get(),0,nullptr);active.reset();copied.reset();owner.reset();scene.reset();nested.reset();input.reset();replacement.reset();
 obs_canvas_remove(a.get());obs_canvas_remove(b.get());a.reset();b.reset();obs_wait_for_destroy_queue();obs_shutdown();puts("CANVAS_CLONE_PASS=1");
}
