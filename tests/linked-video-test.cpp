#include "../src/linked-video.hpp"
#include <cstdio>
#include <cstring>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed: %s\n",#x);return 1;}}while(false)
int main(){
 using namespace unscene;
 FrameMailbox mailbox;
 auto *frame=obs_source_frame_create(VIDEO_FORMAT_BGRA,64,32);
 CHECK(frame&&frame->data[0]);
 frame->timestamp=123;frame->full_range=true;frame->trc=VIDEO_TRC_SRGB;
 memset(frame->data[0],42,frame->linesize[0]*frame->height);
 CHECK(mailbox.publish(frame));
 auto a=mailbox.latest();CHECK(a&&a->timestamp==123&&a->data[0][0]==42);
 frame->timestamp=456;frame->data[0][0]=99;
 CHECK(mailbox.publish(frame));auto b=mailbox.latest();
 CHECK(b&&b->timestamp==456&&b->data[0][0]==99&&a->data[0][0]==42);
 frame->timestamp=789;CHECK(!mailbox.publish(frame)); // both slots held: drop, never wait
 a.reset();CHECK(mailbox.publish(frame));CHECK(mailbox.latest()->timestamp==789);
 mailbox.clear();CHECK(!mailbox.latest()&&b->data[0][0]==99);
 auto *nv12=obs_source_frame_create(VIDEO_FORMAT_NV12,128,64);
 CHECK(nv12&&nv12->data[0]&&nv12->data[1]);
 nv12->timestamp=1000;
 memset(nv12->data[0],17,nv12->linesize[0]*64);
 memset(nv12->data[1],129,nv12->linesize[1]*32);
 CHECK(mailbox.publish(nv12));
 auto c=mailbox.latest(),d=mailbox.latest();
 CHECK(c&&c==d&&c->format==VIDEO_FORMAT_NV12&&c->width==128&&c->height==64);
 CHECK(c->data[0][0]==17&&c->data[1][0]==129&&b->format==VIDEO_FORMAT_BGRA&&b->data[0][0]==99);
 CHECK(!mailbox.publish(frame));
 mailbox.clear();CHECK(!mailbox.latest()&&c->data[1][0]==129);
 b.reset();CHECK(mailbox.publish(frame));CHECK(d->data[0][0]==17);
 obs_source_frame_destroy(nv12);
 obs_source_frame_destroy(frame);
 CHECK(obs_startup("en-US",nullptr,nullptr));
 registerLinkedVideo();
 CHECK(obs_source_get_display_name(linkedVideoId())!=nullptr);
 CHECK(obs_source_get_display_name(linkedTapId())!=nullptr);
 obs_source_info input{};input.id="unscene_test_async_input";input.type=OBS_SOURCE_TYPE_INPUT;input.output_flags=OBS_SOURCE_ASYNC_VIDEO;
 input.get_name=[](void*){return "Fixture";};input.create=[](obs_data_t*,obs_source_t*s)->void*{return s;};input.destroy=[](void*){};
 obs_register_source(&input);
 auto *parent=obs_source_create(input.id,"Original",nullptr,nullptr);CHECK(parent&&canLinkVideo(parent));
 auto *link=createLinkedVideo(parent,"Branch");CHECK(link&&link!=parent&&!canLinkVideo(link));
 auto *second=createLinkedVideo(parent,"Branch 2");CHECK(second&&second!=link);
 int taps=0;obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){if(!strcmp(obs_source_get_id(f),linkedTapId()))++*static_cast<int*>(p);},&taps);CHECK(taps==1);
 auto *settings=obs_source_get_settings(link);CHECK(!strcmp(obs_data_get_string(settings,"upstream_uuid"),obs_source_get_uuid(parent)));obs_data_release(settings);
 obs_source_set_name(parent,"Renamed original");
 settings=obs_source_get_settings(second);CHECK(!strcmp(obs_data_get_string(settings,"upstream_uuid"),obs_source_get_uuid(parent)));obs_data_release(settings);
 auto *savedParent=obs_save_source(parent),*savedLink=obs_save_source(link);
 CHECK(savedParent&&savedLink);
 obs_source_release(second);obs_source_release(link);obs_source_release(parent);obs_wait_for_destroy_queue();
 auto *restoredParent=obs_load_source(savedParent);auto *restoredLink=obs_load_source(savedLink);
 obs_data_release(savedParent);obs_data_release(savedLink);CHECK(restoredParent&&restoredLink);
 settings=obs_source_get_settings(restoredLink);
 CHECK(!strcmp(obs_data_get_string(settings,"upstream_uuid"),obs_source_get_uuid(restoredParent)));
 struct Restore{const char*uuid;bool found=false;} restore{obs_data_get_string(settings,"tap_uuid")};
 obs_source_enum_filters(restoredParent,[](obs_source_t*,obs_source_t*f,void*p){auto&r=*static_cast<Restore*>(p);if(!strcmp(obs_source_get_uuid(f),r.uuid)&&!strcmp(obs_source_get_id(f),linkedTapId()))r.found=true;},&restore);
 CHECK(restore.found);obs_data_release(settings);
 obs_source_release(restoredLink);obs_source_release(restoredParent);obs_wait_for_destroy_queue();obs_shutdown();return 0;
}
