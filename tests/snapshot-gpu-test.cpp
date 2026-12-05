#include "../src/snapshot.hpp"
#include <obs-module.h>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
namespace {
struct Input { std::atomic<unsigned> width{192},height{108}; std::atomic<bool> green{false}; };
const char *name(void*){return "Snapshot fixture";}
void *create(obs_data_t*,obs_source_t*){return new Input;}
void destroy(void *p){delete static_cast<Input*>(p);}
uint32_t width(void *p){return static_cast<Input*>(p)->width.load();}
uint32_t height(void *p){return static_cast<Input*>(p)->height.load();}
void render(void *p,gs_effect_t*){
 vec4 color;vec4_set(&color,static_cast<Input*>(p)->green?0.f:1.f,
                      static_cast<Input*>(p)->green?1.f:0.f,0.f,1.f);
 gs_clear(GS_CLEAR_COLOR,&color,0,0);
}
}
int main(){
 if(!obs_startup("en-US",nullptr,nullptr))return 2;
 obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
 v.base_width=v.output_width=192;v.base_height=v.output_height=108;
 v.output_format=VIDEO_FORMAT_RGBA;v.colorspace=VIDEO_CS_DEFAULT;v.range=VIDEO_RANGE_DEFAULT;
 v.scale_type=OBS_SCALE_DISABLE;
 if(obs_reset_video(&v)!=OBS_VIDEO_SUCCESS){obs_shutdown();return 2;}
 obs_source_info info{};info.id="snapshot_fixture";info.type=OBS_SOURCE_TYPE_INPUT;
 info.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW;
 info.get_name=name;info.create=create;info.destroy=destroy;
 info.get_width=width;info.get_height=height;info.video_render=render;
 obs_register_source(&info);
 auto* source=obs_source_create_private(info.id,"Fixture",nullptr);
 if(!source){obs_shutdown();return 2;}
 auto *input=static_cast<Input*>(obs_obj_get_data(source));
 bool ok=true;
 {
  SnapshotCapture capture;
  ok &= capture.capture(source).isNull() && capture.stats().renderCreates==0;
  obs_source_inc_showing(source);
  for(int i=0;i<100&&!obs_source_showing(source);++i)std::this_thread::sleep_for(std::chrono::milliseconds(10));
  auto first=capture.capture(source);
  ok &= first.size()==QSize(96,54)&&first.pixelColor(0,0)==QColor(255,0,0,255);
  for(int i=0;i<30;++i){
   input->green=i%2==0;
   const auto image=capture.capture(source);
   ok &= image.size()==QSize(96,54)&&image.pixelColor(0,0)==(input->green?QColor(0,255,0,255):QColor(255,0,0,255));
  }
  ok &= first.pixelColor(0,0)==QColor(255,0,0,255);
  ok &= capture.stats().renderCreates==1&&capture.stats().stageCreates==1;
  input->width=108;
  auto square=capture.capture(source);
  ok &= square.size()==QSize(54,54)&&capture.stats().renderCreates==1&&capture.stats().stageCreates==2;
  input->width=192;
  auto wide=capture.capture(source);
  ok &= wide.size()==QSize(96,54)&&capture.stats().renderCreates==1&&capture.stats().stageCreates==3;
  obs_source_dec_showing(source);
  for(int i=0;i<100&&obs_source_showing(source);++i)std::this_thread::sleep_for(std::chrono::milliseconds(10));
  ok &= capture.capture(source).isNull()&&capture.stats().stageCreates==3;
  capture.reset();capture.reset();
  obs_source_inc_showing(source);
  for(int i=0;i<100&&!obs_source_showing(source);++i)std::this_thread::sleep_for(std::chrono::milliseconds(10));
  ok &= capture.capture(source).size()==QSize(96,54)&&capture.stats().renderCreates==2&&capture.stats().stageCreates==4;
  obs_source_dec_showing(source);
  std::cout<<"SNAPSHOT_GPU captures="<<capture.stats().captures<<" render_creates="<<capture.stats().renderCreates<<" stage_creates="<<capture.stats().stageCreates<<" PASS="<<ok<<"\n";
 }
 obs_source_release(source);obs_shutdown();return ok?0:1;
}
