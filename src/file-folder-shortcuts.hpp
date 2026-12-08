#pragma once
#include <QDir>
#include <QSettings>
#include <QStringList>

// Presentation-only, profile-local folder bookmarks. Preserve unavailable
// mounts without probing them on startup or silently deleting their entries.
class FileFolderShortcuts {
 QString settingsPath;
 QStringList folders;
 static QString normalized(const QString&path){
  if(path.isEmpty()||path.size()>4096||!QDir::isAbsolutePath(path))return {};
  return QDir::cleanPath(QDir::fromNativeSeparators(path));
 }
 bool save(const QStringList&next){
  if(settingsPath.isEmpty())return false;
  QSettings settings(settingsPath,QSettings::IniFormat);
  settings.setValue("files/folders",next);settings.sync();
  if(settings.status()!=QSettings::NoError)return false;
  folders=next;return true;
 }
public:
 explicit FileFolderShortcuts(const QString&path):settingsPath(path){
  if(path.isEmpty())return;
  QSettings settings(path,QSettings::IniFormat);
  for(const auto&entry:settings.value("files/folders").toStringList()){
   const auto value=normalized(entry);
   if(!value.isEmpty()&&!folders.contains(value))folders.append(value);
   if(folders.size()==64)break;
  }
 }
 const QStringList&entries()const{return folders;}
 bool contains(const QString&path)const{return folders.contains(normalized(path));}
 bool add(const QString&path){
  const auto value=normalized(path);if(value.isEmpty())return false;
  if(folders.contains(value))return true;
  if(folders.size()>=64)return false;
  auto next=folders;next.append(value);return save(next);
 }
 bool remove(const QString&path){
  auto next=folders;if(!next.removeAll(normalized(path)))return true;
  return save(next);
 }
};
