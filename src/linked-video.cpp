#include "linked-video.hpp"
#include <atomic>
#include <cstring>
#include <string>
#include <unordered_map>
#include <util/platform.h>
namespace unscene {
namespace {
constexpr auto videoId="unscene_linked_async_video",tapId="unscene_async_video_tap";
using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
Source owned(obs_source_t*s){return Source(s,obs_source_release);}
bool supported(const obs_source_frame*f){
 if(!f||!f->width||!f->height||f->width>4096||f->height>2160||!f->data[0]||!f->linesize[0])return false;
 switch(f->format){
 case VIDEO_FORMAT_BGRA:case VIDEO_FORMAT_RGBA:case VIDEO_FORMAT_BGRX:case VIDEO_FORMAT_YUY2:case VIDEO_FORMAT_UYVY:case VIDEO_FORMAT_Y800:return true;
 case VIDEO_FORMAT_NV12:case VIDEO_FORMAT_P010:return f->data[1]&&f->linesize[1];
 case VIDEO_FORMAT_I420:case VIDEO_FORMAT_I444:case VIDEO_FORMAT_I010:return f->data[1]&&f->linesize[1]&&f->data[2]&&f->linesize[2];
 default:return false;
 }
}
struct Tap{FrameMailbox mailbox;std::atomic<unsigned> readers{0};std::atomic<bool> attached{false};};
struct TapInstance{std::string uuid;std::shared_ptr<Tap> state;};
std::mutex registryMutex;
std::unordered_map<std::string,std::weak_ptr<Tap>> registry;
std::shared_ptr<Tap> resolve(const char*id){
 std::lock_guard<std::mutex> lock(registryMutex);auto it=registry.find(id);return it==registry.end()?nullptr:it->second.lock();
}
const char*tapName(void*){return "Unscene asynchronous video tap";}
void*tapCreate(obs_data_t*,obs_source_t*s){
 auto*t=new TapInstance{obs_source_get_uuid(s),std::make_shared<Tap>()};
 std::lock_guard<std::mutex> lock(registryMutex);registry[t->uuid]=t->state;return t;
}
void tapAdd(void*p,obs_source_t*){auto&t=*static_cast<TapInstance*>(p);t.state->mailbox.clear();t.state->attached.store(true);}
void tapRemove(void*p,obs_source_t*){auto&t=*static_cast<TapInstance*>(p);t.state->attached.store(false);t.state->mailbox.clear();}
void tapDestroy(void*p){
 auto*t=static_cast<TapInstance*>(p);t->state->attached.store(false);
 {std::lock_guard<std::mutex> lock(registryMutex);auto it=registry.find(t->uuid);if(it!=registry.end()&&it->second.lock()==t->state)registry.erase(it);}
 delete t;
}
obs_source_frame*tapVideo(void*p,obs_source_frame*f){
 auto&t=*static_cast<TapInstance*>(p);
 if(t.state->attached.load()&&t.state->readers.load(std::memory_order_relaxed))t.state->mailbox.publish(f);
 return f;
}
obs_source_t*findTap(obs_source_t*parent,const char*wanted=nullptr){
 struct Query{const char*wanted;obs_source_t*found=nullptr;}q{wanted};
 obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){
  auto&q=*static_cast<Query*>(p);if(!q.found&&!strcmp(obs_source_get_id(f),tapId)&&(!q.wanted||!strcmp(obs_source_get_uuid(f),q.wanted)))q.found=obs_source_get_ref(f);
 },&q);return q.found;
}
struct Link{
 obs_source_t*self;
 const std::string upstreamId,tapUuid;
 Source upstream=owned(nullptr),filter=owned(nullptr);
 std::shared_ptr<Tap> tap;
 bool showing=false,output=false,haveTimestamp=false,holdLastFrame=false;
 uint64_t timestamp=0,lastDelivery=0,nextResolve=0;
 Link(obs_source_t*s,obs_data_t*d):self(s),upstreamId(obs_data_get_string(d,"upstream_uuid")),tapUuid(obs_data_get_string(d,"tap_uuid")),holdLastFrame(obs_data_get_bool(d,"hold_last_frame")){}
 void blank(){if(output)obs_source_output_video(self,nullptr);output=haveTimestamp=false;timestamp=lastDelivery=0;}
 void disconnect(bool preserveFrame=false){
  if(tap){tap->readers.fetch_sub(1);tap.reset();}
  if(upstream)obs_source_dec_showing(upstream.get());
  filter.reset();upstream.reset();
  if(preserveFrame){haveTimestamp=false;timestamp=lastDelivery=0;}else blank();
 }
 bool valid()const{return upstream&&filter&&tap&&!obs_source_removed(upstream.get())&&obs_source_enabled(filter.get())&&tap->attached.load();}
 void bind(){
  if(upstreamId.empty()||tapUuid.empty())return;
  auto parent=owned(obs_get_source_by_uuid(upstreamId.c_str()));
  if(!canLinkVideo(parent.get())||parent.get()==self)return;
  auto f=owned(findTap(parent.get(),tapUuid.c_str()));if(!f||!obs_source_enabled(f.get()))return;
  auto state=resolve(tapUuid.c_str());if(!state||!state->attached.load())return;
  if(state->readers.fetch_add(1)==0)state->mailbox.clear();
  obs_source_inc_showing(parent.get());upstream=std::move(parent);filter=std::move(f);tap=std::move(state);
 }
 void tick(){
  if(!showing)return;
  const auto now=os_gettime_ns();
  if(tap&&!valid()){disconnect(holdLastFrame);nextResolve=0;}
  if(!tap&&now>=nextResolve){nextResolve=now+500000000;bind();}
  if(!tap){if(!holdLastFrame)blank();return;}
  auto frame=tap->mailbox.latest();
  if(frame&&(!haveTimestamp||frame->timestamp!=timestamp)){
   timestamp=frame->timestamp;haveTimestamp=true;lastDelivery=now;
   obs_source_output_video(self,frame.get());output=true;
  }else if(output&&!holdLastFrame&&now-lastDelivery>2000000000ULL){obs_source_output_video(self,nullptr);output=false;}
 }
};
const char*linkName(void*){return "Unscene linked asynchronous video";}
void*linkCreate(obs_data_t*d,obs_source_t*s){auto*l=new Link(s,d);obs_source_set_async_unbuffered(s,true);return l;}
void linkDefaults(obs_data_t*d){obs_data_set_default_bool(d,"hold_last_frame",false);}
void linkUpdate(void*p,obs_data_t*d){static_cast<Link*>(p)->holdLastFrame=obs_data_get_bool(d,"hold_last_frame");}
void linkShow(void*p){auto&s=*static_cast<Link*>(p);s.showing=true;s.nextResolve=0;}
void linkHide(void*p){auto&s=*static_cast<Link*>(p);s.showing=false;s.disconnect();}
void linkTick(void*p,float){static_cast<Link*>(p)->tick();}
void linkDestroy(void*p){auto*s=static_cast<Link*>(p);s->disconnect();delete s;}
obs_properties_t*linkProperties(void*p){
 auto*props=obs_properties_create();const auto*s=static_cast<Link*>(p);
 auto parent=s?owned(obs_get_source_by_uuid(s->upstreamId.c_str())):owned(nullptr);
 std::string desc="Video only. Shared asynchronous tap; independent filters. ";
 desc+=parent&&!obs_source_removed(parent.get())?std::string("Original: ")+obs_source_get_name(parent.get()):"Original unavailable.";
 obs_properties_add_text(props,"link_description",desc.c_str(),OBS_TEXT_INFO);
 auto*hold=obs_properties_add_bool(props,"hold_last_frame","Hold last frame on input loss");
 obs_property_set_long_description(hold,"Keep the last delivered image while this source is visible and the tap is missing or stalled. No additional capture is requested.");
 return props;
}
}
bool FrameMailbox::publish(const obs_source_frame*f){
 if(!supported(f))return false;
 std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);if(!lock)return false;
 for(auto&slot:slots_){
  if(slot&&(slot==latest_||slot.use_count()!=1))continue;
  if(!slot||slot->format!=f->format||slot->width!=f->width||slot->height!=f->height)
   slot=std::shared_ptr<obs_source_frame>(obs_source_frame_create(f->format,f->width,f->height),obs_source_frame_destroy);
  if(!slot||!slot->data[0])return false;
  obs_source_frame_copy(slot.get(),f);latest_=slot;return true;
 }
 return false;
}
FrameMailbox::Frame FrameMailbox::latest(){std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);return lock?latest_:Frame{};}
void FrameMailbox::clear(){std::lock_guard<std::mutex> lock(mutex_);latest_.reset();}
const char*linkedVideoId(){return videoId;}
const char*linkedTapId(){return tapId;}
bool canLinkVideo(obs_source_t*s){
 if(!s||obs_source_removed(s)||obs_obj_is_private(s)||obs_source_get_type(s)!=OBS_SOURCE_TYPE_INPUT||
    (obs_source_get_output_flags(s)&OBS_SOURCE_ASYNC_VIDEO)!=OBS_SOURCE_ASYNC_VIDEO||!strcmp(obs_source_get_id(s),videoId))return false;
 bool child=false;obs_source_enum_full_tree(s,[](obs_source_t*,obs_source_t*,void*p){*static_cast<bool*>(p)=true;},&child);return !child;
}
obs_source_t*createLinkedVideo(obs_source_t*upstream,const char*name,obs_source_t**newTap){
 if(newTap)*newTap=nullptr;
 if(!canLinkVideo(upstream)||!name||!*name)return nullptr;
 auto f=owned(findTap(upstream));bool created=false;
 if(!f){
  std::string base=tapName(nullptr),unique=base;
  for(unsigned n=2;;++n){auto existing=owned(obs_source_get_filter_by_name(upstream,unique.c_str()));if(!existing)break;unique=base+" "+std::to_string(n);}
  f=owned(obs_source_create_private(tapId,unique.c_str(),nullptr));if(!f)return nullptr;
  obs_source_filter_add(upstream,f.get());if(obs_source_filter_get_index(upstream,f.get())<0)return nullptr;
  obs_source_filter_set_order(upstream,f.get(),OBS_ORDER_MOVE_TOP);created=true;
 }
 auto*d=obs_data_create();obs_data_set_string(d,"upstream_uuid",obs_source_get_uuid(upstream));obs_data_set_string(d,"tap_uuid",obs_source_get_uuid(f.get()));
 auto*result=obs_source_create(videoId,name,d,nullptr);obs_data_release(d);
 if(!result&&created)obs_source_filter_remove(upstream,f.get());
 if(result&&created&&newTap)*newTap=f.release();
 return result;
}
void registerLinkedVideo(){
 obs_source_info tap{};tap.id=tapId;tap.type=OBS_SOURCE_TYPE_FILTER;tap.output_flags=OBS_SOURCE_ASYNC_VIDEO;
 tap.get_name=tapName;tap.create=tapCreate;tap.destroy=tapDestroy;tap.filter_add=tapAdd;tap.filter_remove=tapRemove;tap.filter_video=tapVideo;obs_register_source(&tap);
 obs_source_info link{};link.id=videoId;link.type=OBS_SOURCE_TYPE_INPUT;link.output_flags=OBS_SOURCE_ASYNC_VIDEO|OBS_SOURCE_CAP_DISABLED;
 link.get_name=linkName;link.create=linkCreate;link.destroy=linkDestroy;link.get_defaults=linkDefaults;link.update=linkUpdate;link.show=linkShow;link.hide=linkHide;link.video_tick=linkTick;link.get_properties=linkProperties;obs_register_source(&link);
}
}
