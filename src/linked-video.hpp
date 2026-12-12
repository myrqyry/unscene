#pragma once
#include <obs.h>
#include "runtime/leased-mailbox.hpp"
#include <memory>
namespace unscene {
class FrameMailbox {
public:
 using Frame=std::shared_ptr<const obs_source_frame>;
 bool publish(const obs_source_frame*);
 Frame latest();
 void clear();
private:
 starter::runtime::LeasedMailbox<obs_source_frame,2> mailbox_;
};
const char *linkedVideoId();
const char *linkedTapId();
void registerLinkedVideo();
bool canLinkVideo(obs_source_t*);
obs_source_t *createLinkedVideo(obs_source_t*,const char*,obs_source_t**newTap=nullptr);
}
