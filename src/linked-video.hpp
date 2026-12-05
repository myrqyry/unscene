#pragma once
#include <obs.h>
#include <array>
#include <memory>
#include <mutex>
namespace unscene {
class FrameMailbox {
public:
 using Frame=std::shared_ptr<const obs_source_frame>;
 bool publish(const obs_source_frame*);
 Frame latest();
 void clear();
private:
 std::mutex mutex_;
 std::array<std::shared_ptr<obs_source_frame>,2> slots_;
 Frame latest_;
};
const char *linkedVideoId();
const char *linkedTapId();
void registerLinkedVideo();
bool canLinkVideo(obs_source_t*);
obs_source_t *createLinkedVideo(obs_source_t*,const char*,obs_source_t**newTap=nullptr);
}
