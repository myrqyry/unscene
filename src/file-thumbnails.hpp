#pragma once
#include "runtime/asset-worker.hpp"
#include <QFileSystemModel>
#include <QImageReader>
#include <QCache>
#include <QElapsedTimer>
#include <QDateTime>
#include <QFileInfo>
#include <QPixmap>
#include <QIcon>
#include <QSet>
#include <QTreeView>
#include <QTimer>
#include <QHideEvent>
#include <QShowEvent>
#include <algorithm>

// Local still-image thumbnails. Metadata and image decoding stay in the CPU
// worker; QPixmap creation and model updates belong to the GUI thread.
namespace file_thumbnails {
struct Stamp {
 qint64 bytes=-1, modified=-1;
 bool operator==(const Stamp &other)const{return bytes==other.bytes&&modified==other.modified;}
};
inline Stamp stamp(const QFileInfo &f){return f.isFile()&&!f.isSymLink()?Stamp{f.size(),f.lastModified().toMSecsSinceEpoch()}:Stamp{};}
inline bool supported(const QFileInfo &f){
 static const QSet<QString> extensions{"png","jpg","jpeg","webp","bmp","gif"};
 return f.isFile()&&!f.isSymLink()&&extensions.contains(f.suffix().toLower());
}
struct Request {QString path;Stamp known;bool hasKnown=false;};
struct Result {QString path;Stamp actual;QImage image;bool unchanged=false;};
inline std::optional<Result> decode(const Request &r){
 QFileInfo f(r.path);Result result{r.path,stamp(f),{},false};
 if(!supported(f)||result.actual.bytes<=0||result.actual.bytes>16*1024*1024)return result;
 if(r.hasKnown&&r.known==result.actual){result.unchanged=true;return result;}
 QImageReader reader(r.path);const auto format=reader.format().toLower();
 if(format!="png"&&format!="jpeg"&&format!="webp"&&format!="bmp"&&format!="gif")return result;
 const auto size=reader.size();if(!size.isValid()||size.width()>8192||size.height()>8192||qint64(size.width())*size.height()>24*1024*1024)return result;
 reader.setAutoTransform(true);reader.setScaledSize(size.scaled(QSize(64,64),Qt::KeepAspectRatio));
 auto image=reader.read();
 if(!(stamp(QFileInfo(r.path))==result.actual))return Result{r.path,{}, {},false};
 if(!image.isNull())result.image=image.scaled(QSize(64,64),Qt::KeepAspectRatio,Qt::SmoothTransformation);
 return result;
}
class Model final:public QFileSystemModel {
 struct Entry {Stamp stamp;QPixmap pixmap;qint64 checked=0;};
 QCache<QString,Entry> cache{256};
 static constexpr size_t slotCount=2;
 starter::runtime::AssetWorker<Request,Result,slotCount> worker{decode};
 std::array<QPersistentModelIndex,slotCount> pending;
 QElapsedTimer clock;
public:
 explicit Model(QObject *parent=nullptr):QFileSystemModel(parent){clock.start();}
 QVariant data(const QModelIndex &index,int role=Qt::DisplayRole)const override{
  if(role==Qt::DecorationRole&&index.isValid()&&index.column()==0&&supported(fileInfo(index))){
   if(auto *entry=cache.object(filePath(index));entry&&!entry->pixmap.isNull())return QIcon(entry->pixmap);
  }
  return QFileSystemModel::data(index,role);
 }
 void cancel(){for(size_t i=0;i<slotCount;++i){worker.cancel(i);pending[i]=QPersistentModelIndex();}}
 void tick(QTreeView *view){
  if(!view||!view->isVisible()){cancel();return;}
  QList<QModelIndex> visible;
  auto index=view->indexAt(QPoint(1,1));
  if(!index.isValid())index=view->indexAt(QPoint(view->viewport()->width()/2,1));
  for(int count=0;index.isValid()&&count<64;++count,index=view->indexBelow(index)){
   if(view->visualRect(index).top()>=view->viewport()->height())break;
   if(supported(fileInfo(index)))visible.append(index);
  }
  const auto now=clock.elapsed();
  for(size_t i=0;i<slotCount;++i){
   if(pending[i].isValid()&&!visible.contains(pending[i])){worker.cancel(i);pending[i]=QPersistentModelIndex();}
   if(auto result=worker.take(i)){
    const QModelIndex idx=pending[i];pending[i]=QPersistentModelIndex();
    if(!idx.isValid()||filePath(idx)!=result->path)continue;
    auto *old=cache.object(result->path);
    if(result->unchanged&&old&&old->stamp==result->actual)old->checked=now;
    else {cache.insert(result->path,new Entry{result->actual,QPixmap::fromImage(result->image),now});emit dataChanged(idx,idx,{Qt::DecorationRole});}
   }
  }
  // New rows first, then the least recently checked. Avoid starving lower
  // visible rows when the dock is tall or storage is slow.
  std::stable_sort(visible.begin(),visible.end(),[this](const QModelIndex&a,const QModelIndex&b){
   auto *x=cache.object(filePath(a));auto *y=cache.object(filePath(b));
   return (x?x->checked:-1)<(y?y->checked:-1);
  });
  for(const auto &idx:visible){
   bool busy=false;for(const auto &p:pending)if(p==idx){busy=true;break;}
   if(busy)continue;
   const auto path=filePath(idx);auto *entry=cache.object(path);
   if(entry&&now-entry->checked<1800)continue;
   for(size_t i=0;i<slotCount;++i)if(!pending[i].isValid()){
    if(worker.request(i,{path,entry?entry->stamp:Stamp{},entry!=nullptr}))pending[i]=idx;
    break;
   }
  }
 }
};
}
