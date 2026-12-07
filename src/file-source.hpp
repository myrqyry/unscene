#pragma once
#include <QString>
#include <QStringList>
#include <QVector>
#include <QFileInfo>

namespace unscene {
struct FileSourceKind {QString id,key,enable;};
// Explicit mappings for source contracts whose file settings are known.
// An arbitrary plugin's path property is not proof it can consume this file.
inline QVector<FileSourceKind> fileSourceKinds(const QString &path){
 const auto ext=QFileInfo(path).suffix().toLower();
 QVector<FileSourceKind> out;
 auto matches=[&](const QStringList &suffixes){return suffixes.contains(ext);};
 if(matches({"png","jpg","jpeg","bmp","gif","tga","webp","psd"}))
  out.append({"image_source","file",{}});
 if(matches({"mp4","mkv","mov","avi","webm","flv","wmv","mpeg","mpg","ts","m4v","mxf","gif","mp3","wav","flac","ogg","opus","aac","m4a","wma","aiff","aif"}))
  out.append({"ffmpeg_source","local_file","is_local_file"});
 if(matches({"txt","log"})){
  out.append({"text_ft2_source","text_file","from_file"});
  out.append({"text_gdiplus","file","read_from_file"});
 }
 if(matches({"html","htm"}))out.append({"browser_source","local_file","is_local_file"});
 return out;
}
}
