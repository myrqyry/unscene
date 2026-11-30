#pragma once
#include <QString>

namespace unscene {
inline QString mediaHealthDetail(const QString &phase,long long age){
 if(age<0||age>2000)return {};
 if(phase=="clock_stalled")return "Media playback: VOD clock stalled";
 if(phase=="startup_stalled")return "Media playback: VOD startup stalled";
 if(phase=="recovering")return "Media playback: Recovering";
 if(phase=="error")return "Media playback: Playback error";
 return {};
}
}
