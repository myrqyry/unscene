#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QScrollArea>
#include <QDockWidget>
#include <QThread>
#include <QMap>
#include <QScrollBar>
#include <QTimer>
#include <QPointer>
#include <QSet>
#include <QHash>
#include <QPushButton>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QMenu>
#include <memory>
#include <vector>
#include "row.hpp"
#include "media-health.hpp"
#include "snapshot.hpp"
#include <QToolBar>
#include "scene-tab-bar.hpp"
#include "appearance-dialog.hpp"
#include "canvas-production-dialog.hpp"
#include "navigation.hpp"
#include "scene-folders.hpp"
#include "source-picker.hpp"
#include "file-browser.hpp"
#include "file-source.hpp"
#include "plugin-theme-icons.hpp"
#include "item-copy.hpp"
#include "linked-video.hpp"
#include "native-menu.hpp"
#include "item-menu.hpp"
#include "transition-policy.hpp"
#include "projector-policy.hpp"
#include <QDialogButtonBox>
#include <QComboBox>
#include <QSpinBox>
#include <QFormLayout>
#include "item-state.hpp"
#include "inspector.hpp"
#include "inspector-motion.hpp"
#include "filter-undo.hpp"
#include "filter-restore.hpp"
#include "thumbnail-cache.hpp"
#include "portable-filter.hpp"
#include "portable-source.hpp"
#include <QClipboard>
#include <QFileDialog>
#include <QSaveFile>
#include "order.hpp"
#include "drag-scroll.hpp"
#include "reorder-motion.hpp"
#include <QHideEvent>
#include <QJsonObject>
#include <QSplitter>
#include <QGuiApplication>
#include <QScreen>
#include <QListWidget>
#include <QItemSelectionModel>
#include <QMetaMethod>
#include <QInputDialog>
#include <QScopedValueRollback>
#include <cstring>
#include <climits>
#include <QActionGroup>
#include <QCache>
#include <QDir>
#include <QMetaProperty>
#include <QIcon>
#include <QElapsedTimer>

OBS_DECLARE_MODULE()
MODULE_EXPORT const char *obs_module_name(void){return "Unscene";}
MODULE_EXPORT const char *obs_module_description(void){return "Combined scene and source explorer";}
namespace {
using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
Source source(const QString &uuid){return Source(obs_get_source_by_uuid(uuid.toUtf8().constData()),obs_source_release);}
QString uuid(obs_source_t*s){return s?QString::fromUtf8(obs_source_get_uuid(s)):QString();}
struct Node {
 QString key,uid,parent,title,type,typeName,filterText,registeredType; int iconType=0; bool muted=false; int64_t id=0; int depth=0;
 bool noteScene=false,scene=false,group=false,folder=false,visible=true,locked=false,program=false,preview=false,video=false,audio=false;
 bool operator==(const Node &b)const {return key==b.key&&uid==b.uid&&parent==b.parent&&title==b.title&&type==b.type&&registeredType==b.registeredType&&typeName==b.typeName&&filterText==b.filterText&&iconType==b.iconType&&muted==b.muted&&id==b.id&&depth==b.depth&&scene==b.scene&&group==b.group&&folder==b.folder&&visible==b.visible&&locked==b.locked&&program==b.program&&preview==b.preview&&video==b.video&&audio==b.audio;}
};
Node makeNode(obs_source_t *s){Node n; n.uid=uuid(s); n.noteScene=obs_source_get_type(s)==OBS_SOURCE_TYPE_SCENE;n.title=QString::fromUtf8(obs_source_get_name(s));n.type=QString::fromUtf8(obs_source_get_unversioned_id(s));n.registeredType=QString::fromUtf8(obs_source_get_id(s));n.typeName=QString::fromUtf8(obs_source_get_display_name(obs_source_get_id(s))); auto flags=obs_source_get_output_flags(s); n.iconType=obs_source_get_icon_type(obs_source_get_id(s));n.muted=obs_source_muted(s);n.video=flags&OBS_SOURCE_VIDEO; n.audio=flags&OBS_SOURCE_AUDIO; return n;}
QString sourceGlyph(const Node&n){
 if(n.scene)return "layers";
 if(n.group||n.folder)return "folder";
 switch(n.iconType){
 case OBS_ICON_TYPE_IMAGE:case OBS_ICON_TYPE_SLIDESHOW:return "image";
 case OBS_ICON_TYPE_COLOR:return "color";
 case OBS_ICON_TYPE_AUDIO_INPUT:return "mic";
 case OBS_ICON_TYPE_AUDIO_OUTPUT:case OBS_ICON_TYPE_PROCESS_AUDIO_OUTPUT:return "volume";
 case OBS_ICON_TYPE_DESKTOP_CAPTURE:case OBS_ICON_TYPE_WINDOW_CAPTURE:return "screen";
 case OBS_ICON_TYPE_GAME_CAPTURE:return "game";
 case OBS_ICON_TYPE_CAMERA:return "camera";
 case OBS_ICON_TYPE_TEXT:return "text";
 case OBS_ICON_TYPE_MEDIA:return "media";
 case OBS_ICON_TYPE_BROWSER:return "browser";
 default:return n.video?"screen":n.audio?"mic":"layers";
 }
}
const char* nativeIconProperty(const Node&n){
 if(n.scene)return "sceneIcon";
 if(n.group||n.folder)return "groupIcon";
 switch(n.iconType){
 case OBS_ICON_TYPE_IMAGE:return "imageIcon";
 case OBS_ICON_TYPE_COLOR:return "colorIcon";
 case OBS_ICON_TYPE_SLIDESHOW:return "slideshowIcon";
 case OBS_ICON_TYPE_AUDIO_INPUT:return "audioInputIcon";
 case OBS_ICON_TYPE_AUDIO_OUTPUT:return "audioOutputIcon";
 case OBS_ICON_TYPE_PROCESS_AUDIO_OUTPUT:return "audioProcessOutputIcon";
 case OBS_ICON_TYPE_DESKTOP_CAPTURE:return "desktopCapIcon";
 case OBS_ICON_TYPE_WINDOW_CAPTURE:return "windowCapIcon";
 case OBS_ICON_TYPE_GAME_CAPTURE:return "gameCapIcon";
 case OBS_ICON_TYPE_CAMERA:return "cameraIcon";
 case OBS_ICON_TYPE_TEXT:return "textIcon";
 case OBS_ICON_TYPE_MEDIA:return "mediaIcon";
 case OBS_ICON_TYPE_BROWSER:return "browserIcon";
 default:return "defaultIcon";
 }
}
QPixmap sourceArtwork(const Node&n,Row*r,const unscene::PluginThemeIcons &icons){
 const auto size=qMin(r->thumb->height(),r->style()->pixelMetric(QStyle::PM_SmallIconSize,nullptr,r));
 // Exact registered source-type IDs, never display names. Folder rows
 // remain ordinary UI folders; actual sources/scenes use the supplied art.
 if(!n.folder){
  auto glyph=icons.source(n.scene?QString("scene"):n.group?QString("group"):n.type,n.registeredType);
  auto custom=glyph.tinted(r->inkColor(),QSize(size,size),r->devicePixelRatioF());
  if(!custom.isNull())return custom;
 }
 auto*window=static_cast<QWidget*>(obs_frontend_get_main_window());
 if(window){
  const auto index=window->metaObject()->indexOfProperty(nativeIconProperty(n));
  if(index>=0){
   const auto value=window->metaObject()->property(index).read(window);
   const auto icon=qvariant_cast<QIcon>(value);
   auto pix=icon.pixmap(QSize(size,size),r->devicePixelRatioF());
   if(!pix.isNull()){
    if(n.program||n.preview||r->expanded()){
     QPainter painter(&pix);painter.setCompositionMode(QPainter::CompositionMode_SourceIn);painter.fillRect(pix.rect(),r->inkColor());
    }
    return pix;
   }
  }
 }
 return glyphPixmap(sourceGlyph(n),r->inkColor(),size,r->devicePixelRatioF());
}
QPalette artworkPalette(Row*r){auto p=r->palette();p.setColor(QPalette::WindowText,r->inkColor());return p;}
QString configPath(const char* file){
 char* raw=obs_module_config_path(file);
 const auto path=QString::fromUtf8(raw?raw:"");bfree(raw);
 return path;
}
QString sharedConfigPath(const char*file){
 const auto own=configPath("navigation.ini");
 if(own.isEmpty())return {};
 return QDir(QFileInfo(own).absoluteDir().absoluteFilePath("../aftermarket")).filePath(file);
}
QString currentCollection(){
 char*raw=obs_frontend_get_current_scene_collection();auto result=QString::fromUtf8(raw?raw:"");bfree(raw);return result;
}
// Renaming is source-scoped, not placement-scoped. Never resolve a
// different source by name or overwrite an intervening external rename.
bool renameExactSource(const QString&collection,const QString&id,const QString&expected,const QString&next){
 if(collection.isEmpty()||collection!=currentCollection()||id.isEmpty()||expected.isEmpty()||next.isEmpty()||expected==next)return false;
 auto s=source(id);
 if(!s||obs_source_removed(s.get())||QString::fromUtf8(obs_source_get_name(s.get()))!=expected)return false;
 Source other(obs_get_source_by_name(next.toUtf8().constData()),obs_source_release);
 if(other&&other.get()!=s.get())return false;
 obs_source_set_name(s.get(),next.toUtf8().constData());
 if(QString::fromUtf8(obs_source_get_name(s.get()))!=next)return false;
 obs_frontend_save();return true;
}
QByteArray sourceRenameData(const QString&collection,const QString&id,const QString&expected,const QString&next){
 return QJsonDocument(QJsonObject{{"collection",collection},{"source",id},{"expected",expected},{"next",next}}).toJson(QJsonDocument::Compact);
}
void restoreSourceName(const char*data){
 const auto o=QJsonDocument::fromJson(data).object();
 renameExactSource(o["collection"].toString(),o["source"].toString(),o["expected"].toString(),o["next"].toString());
}
template<class F> bool withItem(const QString&parent,int64_t id,const QString&uid,F fn){
 auto p=source(parent);if(!p||obs_source_removed(p.get()))return false;
 auto*scene=obs_scene_from_source(p.get());if(!scene)scene=obs_group_from_source(p.get());if(!scene)return false;
 auto*i=obs_scene_find_sceneitem_by_id(scene,id);if(!i||uuid(obs_sceneitem_get_source(i))!=uid)return false;
 obs_sceneitem_addref(i);fn(i);obs_sceneitem_release(i);return true;
}
using Data=std::unique_ptr<obs_data_t,decltype(&obs_data_release)>;
QByteArray itemTransitionJson(obs_sceneitem_t*i,bool show){
 Data data(obs_sceneitem_transition_save(i,show),obs_data_release);return data?QByteArray(obs_data_get_json(data.get())):QByteArray();
}
void restoreItemTransition(const char*data){
 auto o=QJsonDocument::fromJson(data).object();if(o["collection"].toString()!=currentCollection())return;
 bool ok=false;auto id=o["item"].toString().toLongLong(&ok);if(!ok)return;
 withItem(o["parent"].toString(),id,o["source"].toString(),[&](auto*i){
  bool show=o["show"].toBool();if(itemTransitionJson(i,show)!=o["expected"].toString().toUtf8())return;
  Data next(obs_data_create_from_json(o["next"].toString().toUtf8().constData()),obs_data_release);
  if(next){obs_sceneitem_transition_load(i,next.get(),show);obs_frontend_save();}
 });
}
SceneOverride readSceneOverride(obs_source_t*s,bool outgoing){
 Data d(s?obs_source_get_private_settings(s):nullptr,obs_data_release);
 if(!d)return {};
 const auto name=outgoing?"unscene_out_transition":"transition",duration=outgoing?"unscene_out_duration":"transition_duration";
 return {QString::fromUtf8(obs_data_get_string(d.get(),name)),transitionDuration(int(obs_data_get_int(d.get(),duration)),300)};
}
void restoreItemState(const char*data){
 auto u=ItemStateUndo::decode(data);if(!u||u->collection!=currentCollection())return;
 bool changed=false;
 withItem(u->parent,u->id,u->source,[&](auto*i){
  if(readItemState(i,u->field)==u->expected)changed=writeItemState(i,u->field,u->next);
 });
 if(changed)obs_frontend_save();
}
QByteArray transformUndoData(const Node&n,const QString&collection,const TransformState&t){
 return QJsonDocument(QJsonObject{{"collection",collection},{"parent",n.parent},{"id",QString::number(n.id)},{"source",n.uid},{"transform",QString::fromUtf8(t.encode())}}).toJson(QJsonDocument::Compact);
}
void restoreInspectorTransform(const char*data){
 auto obj=QJsonDocument::fromJson(data).object();
 if(obj.value("collection").toString()!=currentCollection())return;
 bool ok=false;auto id=obj.value("id").toString().toLongLong(&ok);
 auto t=TransformState::decode(obj.value("transform").toString().toUtf8());if(!ok||!t)return;
 if(withItem(obj.value("parent").toString(),id,obj.value("source").toString(),[&](auto*i){t->apply(i);}))obs_frontend_save();
}
Source findAttachedFilter(obs_source_t*parent,const QString&id){
 struct C{QString id;obs_source_t*found=nullptr;}c{id};
 obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){auto&c=*static_cast<C*>(p);if(uuid(f)==c.id&&!c.found)c.found=obs_source_get_ref(f);},&c);
 return Source(c.found,obs_source_release);
}
int filterCount(obs_source_t*parent){
 int count=0;obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*,void*p){++*static_cast<int*>(p);},&count);return count;
}
QJsonValue savedFilter(obs_source_t*parent,obs_source_t*filter){
 std::unique_ptr<obs_data_t,decltype(&obs_data_release)> data(obs_save_source(filter),obs_data_release);
 if(!data)return {};
 return QJsonObject{{"index",obs_source_filter_get_index(parent,filter)},{"source",QJsonDocument::fromJson(obs_data_get_json(data.get())).object()}};
}
void restoreFilterUndo(const char*data){
 auto u=FilterUndo::decode(data);if(!u||u->collection!=currentCollection())return;
 auto parent=source(u->parent);if(!parent||obs_source_removed(parent.get()))return;
 auto f=findAttachedFilter(parent.get(),u->filter);
 if(u->operation=="present"){
  if(f)return;
  auto v=u->value.toObject();auto snapshot=v["source"].toObject();
  Source existing(obs_get_source_by_uuid(u->filter.toUtf8().constData()),obs_source_release);
  Source collision(obs_source_get_filter_by_name(parent.get(),snapshot["name"].toString().toUtf8().constData()),obs_source_release);
  if(existing||collision)return;
  const int index=v["index"].toInt();
  if(index>filterCount(parent.get()))return;
  auto bytes=QJsonDocument(snapshot).toJson(QJsonDocument::Compact);
  std::unique_ptr<obs_data_t,decltype(&obs_data_release)> settings(obs_data_create_from_json(bytes.constData()),obs_data_release);
  if(!settings)return;
  Source restored(obs_load_source(settings.get()),obs_source_release);
  if(!restored||uuid(restored.get())!=u->filter||obs_source_get_type(restored.get())!=OBS_SOURCE_TYPE_FILTER)return;
  if(!attachRestoredFilter(parent.get(),restored.get(),size_t(index)))return;
 }else{
  if(!f)return;
  if(u->operation=="absent")obs_source_filter_remove(parent.get(),f.get());
  else if(u->operation=="enabled")obs_source_set_enabled(f.get(),u->value.toBool());
  else if(u->operation=="index"){
   const int index=u->value.toInt();if(index>=filterCount(parent.get()))return;
   obs_source_filter_set_index(parent.get(),f.get(),size_t(index));
  }else if(u->operation=="name"){
   auto name=u->value.toString().toUtf8();
   Source collision(obs_source_get_filter_by_name(parent.get(),name.constData()),obs_source_release);
   if(collision&&collision.get()!=f.get())return;
   obs_source_set_name(f.get(),name.constData());
  }
 }
 obs_frontend_save();
}
void registerFilterUndo(const QString&label,const FilterUndo&before,const FilterUndo&after){
 auto undo=before.encode(),redo=after.encode();
 if(undo==redo||!FilterUndo::decode(undo)||!FilterUndo::decode(redo))return;
 auto title=("Unscene: "+label).toUtf8();
 obs_frontend_add_undo_redo_action(title.constData(),restoreFilterUndo,restoreFilterUndo,undo.constData(),redo.constData(),false);
}
QString itemOrderKey(obs_sceneitem_t*i){return QString::number(obs_sceneitem_get_id(i))+":"+uuid(obs_sceneitem_get_source(i));}
QString nodeOrderKey(const Node&n){return QString::number(n.id)+":"+n.uid;}
obs_scene_t* ownerScene(obs_source_t*s){if(!s)return nullptr;auto*p=obs_scene_from_source(s);return p?p:obs_group_from_source(s);}
QStringList currentOrder(obs_scene_t*scene){
 QStringList out;if(scene)obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t*i,void*p){static_cast<QStringList*>(p)->prepend(itemOrderKey(i));return true;},&out);return out;
}
bool applyOrder(obs_scene_t*scene,const QStringList&expected,const QStringList&next){
 if(!scene||!sameOrderMembers(expected,next)||expected==next)return false;
 // Retain refs across enumeration and atomic reorder. OBS validates the membership under its own lock.
 struct Items{QStringList order;QHash<QString,obs_sceneitem_t*> refs;}items;
 obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t*i,void*p){
  auto&c=*static_cast<Items*>(p);auto k=itemOrderKey(i);c.order.prepend(k);obs_sceneitem_addref(i);c.refs.insert(k,i);return true;
 },&items);
 bool changed=false;
 if(items.order==expected){
  QVector<obs_sceneitem_t*> order;for(auto it=next.crbegin();it!=next.crend();++it)order.append(items.refs.value(*it));
  changed=obs_scene_reorder_items(scene,order.data(),size_t(order.size()));
 }
 for(auto*i:items.refs)obs_sceneitem_release(i);
 return changed;
}
void restoreOrder(const char*data){
 auto u=OrderUndo::decode(data);if(!u||u->collection!=currentCollection())return;
 auto p=source(u->parent);if(p&&!obs_source_removed(p.get())&&applyOrder(ownerScene(p.get()),u->expected,u->next))obs_frontend_save();
}
QString portableType(const QJsonObject&o){auto v=o["versioned_id"].toString();return v.isEmpty()?o["id"].toString():v;}
QString portableSourceError(const QJsonObject&o){
 const char*id=nullptr;auto type=portableType(o);bool installed=false;
 for(size_t i=0;obs_enum_input_types(i,&id);++i)if(type==QString::fromUtf8(id)){installed=true;break;}
 if(!installed)return "Missing input type: "+type;
 auto flags=obs_get_source_output_flags(type.toUtf8().constData());
 if(flags&(OBS_SOURCE_DO_NOT_DUPLICATE|OBS_SOURCE_CAP_DISABLED))return "Input type cannot be independently duplicated: "+type;
 QSet<QString> filters;
 for(size_t i=0;obs_enum_filter_types(i,&id);++i)filters.insert(QString::fromUtf8(id));
 for(auto v:o["filters"].toArray()){
  auto f=v.toObject();auto ft=portableType(f);
  if(!filters.contains(ft)||!filterCompatible(flags,obs_get_source_output_flags(ft.toUtf8().constData())))return "Missing or incompatible filter: "+ft;
 }
 return {};
}
QJsonObject savePortableSource(obs_source_t*s){
 std::unique_ptr<obs_data_t,decltype(&obs_data_release)> data(obs_save_source(s),obs_data_release);
 return data?QJsonDocument::fromJson(obs_data_get_json(data.get())).object():QJsonObject();
}
Source loadPortableSource(const QJsonObject&o){
 if(!portableSourceError(o).isEmpty())return Source(nullptr,obs_source_release);
 auto json=QJsonDocument(o).toJson(QJsonDocument::Compact);
 std::unique_ptr<obs_data_t,decltype(&obs_data_release)> data(obs_data_create_from_json(json.constData()),obs_data_release);
 Source input(data?obs_load_source(data.get()):nullptr,obs_source_release);
 if(!input||uuid(input.get())!=o["uuid"].toString()||obs_source_get_type(input.get())!=OBS_SOURCE_TYPE_INPUT||filterCount(input.get())!=o["filters"].toArray().size())return Source(nullptr,obs_source_release);
 obs_source_load2(input.get());return input;
}
// Native scene-item snapshots preserve placement fields without saving or
// recreating the shared input. Never let OBS's name fallback resolve a
// different source: retain the exact UUID reference for the restore call.
QJsonObject saveReferencePlacement(obs_sceneitem_t*i){
 if(!i)return {};
 std::unique_ptr<obs_data_array_t,decltype(&obs_data_array_release)> array(obs_data_array_create(),obs_data_array_release);
 obs_sceneitem_save(i,array.get());
 if(obs_data_array_count(array.get())!=1)return {};
 Data entry(obs_data_array_item(array.get(),0),obs_data_release);
 return entry?QJsonDocument::fromJson(obs_data_get_json(entry.get())).object():QJsonObject();
}
struct PlacementAnchor {QString parent;int64_t id=0;};
PlacementAnchor findPlacementAnchor(const QString&parent,int64_t id,const QString&uid){
 // Use OBS's current collection scene list. Only direct placements in
 // ordinary scenes qualify for this recovery path.
 PlacementAnchor result;
 obs_frontend_source_list list{};obs_frontend_get_scenes(&list);
 for(size_t j=0;j<list.sources.num&&result.id==0;++j){
  auto*s=list.sources.array[j];if(!s||obs_source_removed(s))continue;
  auto*scene=obs_scene_from_source(s);if(!scene)continue;
  struct Context{QString owner,parent,uid;int64_t excluded;PlacementAnchor*result;}ctx{uuid(s),parent,uid,id,&result};
  obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t*i,void*opaque){
   auto&c=*static_cast<Context*>(opaque);
   if((c.owner!=c.parent||obs_sceneitem_get_id(i)!=c.excluded)&&uuid(obs_sceneitem_get_source(i))==c.uid){
    *c.result={c.owner,obs_sceneitem_get_id(i)};return false;
   }
   return true;
  },&ctx);
 }
 obs_frontend_source_list_free(&list);
 return result;
}
void restoreReferencePlacement(const char*data){
 const auto o=QJsonDocument::fromJson(data).object();
 auto reject=[](){blog(LOG_WARNING,"[Unscene] Reference placement Undo/Redo skipped: collection, source anchor, placement or sibling order changed.");};
 const auto expected=o["collection"].toString(),uid=o["source"].toString();
 bool valid=false,anchorValid=false;
 const auto id=o["item"].toString().toLongLong(&valid),anchorId=o["anchorItem"].toString().toLongLong(&anchorValid);
 if(expected.isEmpty()||expected!=currentCollection()||uid.isEmpty()||!valid||!anchorValid||id<=0||anchorId<=0||!o["remove"].isBool()){reject();return;}
 auto parent=source(o["parent"].toString()),input=source(uid);
 auto*scene=parent&&!obs_source_removed(parent.get())?obs_scene_from_source(parent.get()):nullptr;
 if(!scene||!input||obs_source_removed(input.get())||obs_source_is_group(input.get())||obs_source_is_scene(input.get())){reject();return;}
 // The original copied placement must still exist, even if in another
 // scene/group. Do not remove the last surviving reference or resurrect it.
 const auto anchor=o["anchorParent"].toString();
 if((anchor==o["parent"].toString()&&anchorId==id)||!withItem(anchor,anchorId,uid,[](auto*){})){reject();return;}
 QStringList order;
 for(auto v:o["expectedOrder"].toArray()){if(!v.isString()){reject();return;}order<<v.toString();}
 if(!o["expectedOrder"].isArray()||currentOrder(scene)!=order){reject();return;}
 auto snapshot=o["snapshot"].toObject();
 if(snapshot["source_uuid"].toString()!=uid||snapshot.isEmpty()){reject();return;}
 auto*i=obs_scene_find_sceneitem_by_id(scene,id);
 if(o["remove"].toBool()){
  if(!i||obs_sceneitem_get_source(i)!=input.get()){reject();return;}
  auto actual=saveReferencePlacement(i);
  // Source renames do not invalidate a placement-only transaction.
  actual.remove("name");snapshot.remove("name");
  if(actual!=snapshot){reject();return;}
  obs_sceneitem_remove(i);
 }else{
  if(i){reject();return;}
  snapshot["name"]=QString::fromUtf8(obs_source_get_name(input.get()));
  Data entry(obs_data_create_from_json(QJsonDocument(snapshot).toJson(QJsonDocument::Compact).constData()),obs_data_release);
  if(!entry||obs_data_get_int(entry.get(),"id")!=id){reject();return;}
  std::unique_ptr<obs_data_array_t,decltype(&obs_data_array_release)> array(obs_data_array_create(),obs_data_array_release);
  obs_data_array_push_back(array.get(),entry.get());
  obs_sceneitems_add(scene,array.get());
  auto*restored=obs_scene_find_sceneitem_by_id(scene,id);
  if(!restored||obs_sceneitem_get_source(restored)!=input.get()){reject();return;}
  // Reference paste normally appends. Removal undo restores the exact
  // previous layer, using OBS's bottom-to-top order position.
  const int position=o["position"].toInt(-1);
  if(position>=0&&position<order.size())obs_sceneitem_set_order_position(restored,position);
 }
 obs_frontend_save();
}
void registerPlacementHistory(const QString&label,const QString&collection,const QString&parent,const QString&uid,int64_t id,const PlacementAnchor&anchor,const QJsonObject&snapshot,const QStringList&without,const QStringList&with,int position,bool removing){
 if(snapshot.isEmpty()||id<=0||anchor.id<=0||anchor.parent.isEmpty()||position<0||position>=with.size())return;
 auto expected=with;expected.removeAt(with.size()-1-position);
 if(expected!=without||with.value(with.size()-1-position)!=QString::number(id)+":"+uid)return;
 QJsonObject action{{"collection",collection},{"parent",parent},{"source",uid},{"item",QString::number(id)},{"anchorParent",anchor.parent},{"anchorItem",QString::number(anchor.id)},{"snapshot",snapshot},{"position",position}};
 auto encode=[&](bool remove){action["remove"]=remove;action["expectedOrder"]=QJsonArray::fromStringList(remove?with:without);return QJsonDocument(action).toJson(QJsonDocument::Compact);};
 const auto undo=encode(!removing),redo=encode(removing),title=("Unscene: "+label).toUtf8();
 obs_frontend_add_undo_redo_action(title.constData(),restoreReferencePlacement,restoreReferencePlacement,undo.constData(),redo.constData(),false);
}
void restorePortableItem(const char*data){
 auto o=QJsonDocument::fromJson(data).object();
 if(o["collection"].toString()!=currentCollection())return;
 auto parent=source(o["parent"].toString());auto*scene=parent?ownerScene(parent.get()):nullptr;
 bool ok=false;auto id=o["item"].toString().toLongLong(&ok);
 auto payload=decodePortableSource(o["payload"].toString().toUtf8());
 if(!scene||!ok||id<=0||!payload)return;
 auto uid=payload->source["uuid"].toString();if(uid.isEmpty())return;
 auto*i=obs_scene_find_sceneitem_by_id(scene,id);
 if(o["remove"].toBool()){
  if(!i||uuid(obs_sceneitem_get_source(i))!=uid)return;
  obs_sceneitem_remove(i);obs_frontend_save();return;
 }
 if(i)return;
 auto input=source(uid);
 if(input){if(obs_source_removed(input.get())||QString::fromUtf8(obs_source_get_id(input.get()))!=portableType(payload->source))return;}
 else{
  Source collision(obs_get_source_by_name(payload->source["name"].toString().toUtf8().constData()),obs_source_release);
  if(collision)return;
  input=loadPortableSource(payload->source);
 }
 if(input)if(auto*newItem=payload->item.paste(scene,input.get())){obs_sceneitem_set_id(newItem,id);obs_frontend_save();}
}
class Dock : public QWidget {
 QListView *nativeList; ReorderLayout *rows; QVBoxLayout *dockLayout; QToolBar*bar; QScrollArea *scroll; QWidget *body; QTimer timer;
 Inspector*inspector; QSplitter*splitter; InspectorDrawer*drawer;
 QTabBar *viewTabs=nullptr;QStackedWidget *viewPages=nullptr;FileBrowser *files=nullptr;
 std::optional<Node> inspected;
 QString inspectorCollection;
 Source inspectorSource(const Node&n,const QString&expected){
  if(!sameCollection(expected))return Source(nullptr,obs_source_release);
  Source result(nullptr,obs_source_release);
  withItem(n.parent,n.id,n.uid,[&](auto*i){result.reset(obs_source_get_ref(obs_sceneitem_get_source(i)));});
  return result;
 }
 QVector<FilterEntry> filterEntries(obs_source_t*parent){
  QVector<FilterEntry> out;
  obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*opaque){
   auto&v=*static_cast<QVector<FilterEntry>*>(opaque);
   auto flags=obs_source_get_output_flags(f);
   v.append({uuid(f),QString::fromUtf8(obs_source_get_name(f)),QString::fromUtf8(obs_source_get_display_name(obs_source_get_id(f))),obs_source_enabled(f),bool(flags&OBS_SOURCE_ASYNC),{},QString::fromUtf8(obs_source_get_id(f))});
  },&out);
  for(auto &entry:out)entry.note=notes->get(unscene::noteKey("filter",entry.id,uuid(parent)));
  return out;
 }
 void refreshInspectorExtras(bool usage=false){
  if(!inspected)return;
  auto parent=inspectorSource(*inspected,inspectorCollection);if(!parent)return;
  if(inspector->filtersVisible())inspector->setFilters(filterEntries(parent.get()));
  if(!usage||!inspector->usageVisible())return;
  QStringList lines;
  obs_frontend_source_list scenes={};obs_frontend_get_scenes(&scenes);
  for(size_t i=0;i<scenes.sources.num;++i){
   auto*root=scenes.sources.array[i];collectUsage(obs_scene_from_source(root),QString::fromUtf8(obs_source_get_name(root)),inspected->uid,lines,0);
  }
  obs_frontend_source_list_free(&scenes);
  if(lines.isEmpty())lines<<"No direct instances found";
  inspector->setUsage(lines);
 }
 static void collectUsage(obs_scene_t*scene,const QString&path,const QString&uid,QStringList&lines,int depth){
  if(!scene||depth>24)return;
  struct C{QString path,uid;QStringList*lines;int depth;int count=0;}c{path,uid,&lines,depth};
  obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t*i,void*p){
   auto&c=*static_cast<C*>(p);auto*s=obs_sceneitem_get_source(i);if(!s)return true;
   if(uuid(s)==c.uid)++c.count;
   if(obs_sceneitem_is_group(i))collectUsage(obs_sceneitem_group_get_scene(i),c.path+" / "+QString::fromUtf8(obs_source_get_name(s)),c.uid,*c.lines,c.depth+1);
   return true;
  },&c);
  if(c.count)lines<<QString("%1  (%2)").arg(path).arg(c.count);
 }
 QJsonArray portableFilters(obs_source_t*parent,const QString&id,bool stack){
  struct C{QString id;bool stack;QJsonArray out;bool failed=false;}c{id,stack};
  obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){
   auto&c=*static_cast<C*>(p);if(!c.stack&&uuid(f)!=c.id)return;
   std::unique_ptr<obs_data_t,decltype(&obs_data_release)> data(obs_save_source(f),obs_data_release);
   if(!data){c.failed=true;return;}
   c.out.append(QJsonDocument::fromJson(obs_data_get_json(data.get())).object());
  },&c);
  return c.failed?QJsonArray():c.out;
 }
 void transferFilters(const Node&n,const QString&expected,obs_source_t*parent,const QString&action,const QString&id){
  if(action=="copy"||action=="copy-stack"||action=="export"||action=="export-stack"){
   auto bytes=encodePortableFilters(portableFilters(parent,id,action.endsWith("-stack")));
   if(!decodePortableFilters(bytes)){QMessageBox::warning(this,"Unscene","Could not serialize filters or the transfer exceeds its size limit.");return;}
   if(QMessageBox::question(this,"Share filter settings","Saved filter settings may contain private paths, URLs or credentials. Only share with trusted recipients. Continue?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
   if(action.startsWith("copy")){QGuiApplication::clipboard()->setText(QString::fromUtf8(bytes));return;}
   auto file=QFileDialog::getSaveFileName(this,"Export filters","filters.json","JSON files (*.json)");
   if(file.isEmpty())return;
   QSaveFile out(file);
   if(!out.open(QIODevice::WriteOnly)||out.write(bytes)!=bytes.size()||!out.commit())QMessageBox::warning(this,"Unscene","Could not save filter file.");
   return;
  }
  QByteArray bytes;
  if(action=="paste")bytes=QGuiApplication::clipboard()->text().toUtf8();
  else {
   auto path=QFileDialog::getOpenFileName(this,"Import filters",QString(),"JSON files (*.json)");
   if(path.isEmpty())return;QFile f(path);
   if(!f.open(QIODevice::ReadOnly)||f.size()>PortableFilterMaxBytes){QMessageBox::warning(this,"Unscene","Unable to read filter file or it is too large.");return;}
   bytes=f.read(PortableFilterMaxBytes+1);
  }
  auto parsed=decodePortableFilters(bytes);
  if(!parsed){QMessageBox::warning(this,"Unscene","Invalid filter data. Use an OBS saved filter or Unscene filter-stack JSON.");return;}
  auto target=inspectorSource(n,expected);if(!target)return;
  QSet<QString> installed,names;const char*type=nullptr;
  for(size_t i=0;obs_enum_filter_types(i,&type);++i)if(type)installed.insert(QString::fromUtf8(type));
  obs_source_enum_filters(target.get(),[](obs_source_t*,obs_source_t*f,void*p){static_cast<QSet<QString>*>(p)->insert(QString::fromUtf8(obs_source_get_name(f)));},&names);
  QJsonArray prepared;QStringList labels;
  for(auto v:*parsed){
   auto f=v.toObject();auto type=f["versioned_id"].toString(f["id"].toString());
   if(!installed.contains(type)||!filterCompatible(obs_source_get_output_flags(target.get()),obs_get_source_output_flags(type.toUtf8().constData()))){
    QMessageBox::warning(this,"Unscene","Missing or incompatible filter type: "+type);return;
   }
   f=preparePortableFilter(f,names);prepared.append(f);labels<<f["name"].toString()+" ("+type+")";
  }
  QMessageBox confirm(QMessageBox::Question,"Import filters","Append these filters to the shared source? Existing filters will not be replaced. Only import settings you trust.",QMessageBox::Yes|QMessageBox::Cancel,this);
  confirm.setTextFormat(Qt::PlainText);confirm.setDetailedText(labels.join(QChar(10)));confirm.setInformativeText(QString("%1 filter(s) → %2. Each is individually undoable. Referenced external files are not included.").arg(prepared.size()).arg(n.title));confirm.setDefaultButton(QMessageBox::Cancel);
  if(confirm.exec()!=QMessageBox::Yes)return;
  target=inspectorSource(n,expected);if(!target)return;
  // Validate names again after the modal confirmation.
  for(auto v:prepared){auto f=v.toObject();Source existing(obs_source_get_filter_by_name(target.get(),f["name"].toString().toUtf8().constData()),obs_source_release);if(existing){QMessageBox::warning(this,"Unscene","Filter names changed; retry import.");return;}}
  std::vector<Source> added;bool failed=false;
  for(auto v:prepared){
   auto f=v.toObject();auto json=QJsonDocument(f).toJson(QJsonDocument::Compact);
   std::unique_ptr<obs_data_t,decltype(&obs_data_release)> settings(obs_data_create_from_json(json.constData()),obs_data_release);
   Source created(settings?obs_load_source(settings.get()):nullptr,obs_source_release);
   if(!created||uuid(created.get())!=f["uuid"].toString()||obs_source_get_type(created.get())!=OBS_SOURCE_TYPE_FILTER){failed=true;break;}
   obs_source_filter_add(target.get(),created.get());
   if(obs_source_filter_get_index(target.get(),created.get())<0){failed=true;break;}
   obs_source_load(created.get());added.push_back(std::move(created));
  }
  if(failed){
   for(auto&f:added)obs_source_filter_remove(target.get(),f.get());
   QMessageBox::warning(this,"Unscene","Could not load all filters; imported filters were rolled back.");return;
  }
  // Save undo snapshots in application order. Each filter was inserted at
  // internal index zero; redo must replay that same insertion order.
  for(auto&f:added){
   auto snap=savedFilter(target.get(),f.get()).toObject();snap["index"]=0;
   auto fid=uuid(f.get());
   registerFilterUndo("paste filter "+QString::fromUtf8(obs_source_get_name(f.get())),{expected,n.uid,fid,"absent",QJsonValue::Null},{expected,n.uid,fid,"present",snap});
  }
  thumbnails.remove(n.uid);attempted.remove(n.uid);changedScene(n.key);refreshInspectorExtras();
 }
 void filterAction(const Node&n,const QString&expected,const QString&action,const QString&id){
  if(!inspected||inspected->key!=n.key||!sameCollection(expected))return;
  auto parent=inspectorSource(n,expected);if(!parent)return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  if(action=="note"){
   auto find=[n,id,expected](Dock* dock)->QString{
    if(!dock||!dock->noteTargetValid(n,expected))return {};
    auto s=source(n.uid);if(!s)return {};
    struct Search{QString id,name;};Search result{id,{}};
    obs_source_enum_filters(s.get(),[](obs_source_t*,obs_source_t*f,void*p){auto&r=*static_cast<Search*>(p);if(!obs_source_removed(f)&&uuid(f)==r.id)r.name=QString::fromUtf8(obs_source_get_name(f));},&result);
    return result.name;
   };
   QPointer<Dock> safe(this);auto name=find(this);if(name.isEmpty())return;
   unscene::editContextNote(this,notes,unscene::noteKey("filter",id,n.uid),name,[safe,find]{return safe&&!find(safe).isEmpty();},[safe]{if(safe)safe->refreshInspectorExtras();});return;
  }
  if(action=="settings"){obs_frontend_open_source_filters(parent.get());return;}
  if(action=="copy"||action=="copy-stack"||action=="export"||action=="export-stack"||action=="paste"||action=="import"){
   transferFilters(n,expected,parent.get(),action,id);return;
  }
  auto record=[&](const QString&label,const QString&fid,const QString&op,QJsonValue before,QJsonValue after){
   registerFilterUndo(label,{expected,n.uid,fid,op,before},{expected,n.uid,fid,op,after});
  };
  if(action=="add"){
   QVector<QPair<QString,QString>> types;const char*type=nullptr;
   auto flags=obs_source_get_output_flags(parent.get());
   for(size_t i=0;obs_enum_filter_types(i,&type);++i)if(type&&filterCompatible(flags,obs_get_source_output_flags(type))){
    auto name=QString::fromUtf8(obs_source_get_display_name(type));if(!name.isEmpty())types.append({name,QString::fromUtf8(type)});
   }
   std::sort(types.begin(),types.end(),[](auto&a,auto&b){return a.first.localeAwareCompare(b.first)<0;});
   QStringList labels;for(auto&t:types)labels<<t.first+" — "+t.second;
   if(labels.isEmpty()){QMessageBox::information(this,"Unscene","No compatible filters.");return;}
   bool ok=false;auto choice=QInputDialog::getItem(this,"Add filter","Filter type",labels,0,false,&ok);if(!ok)return;
   auto index=labels.indexOf(choice);if(index<0)return;auto typeId=types[index].second;auto name=types[index].first;
   for(int i=2;;++i){Source other(obs_source_get_filter_by_name(parent.get(),name.toUtf8().constData()),obs_source_release);if(!other)break;name=types[index].first+" "+QString::number(i);}
   name=QInputDialog::getText(this,"Add filter","Name",QLineEdit::Normal,name,&ok).trimmed();
   if(!ok||name.isEmpty())return;
   parent=inspectorSource(n,expected);if(!parent)return;
   Source other(obs_source_get_filter_by_name(parent.get(),name.toUtf8().constData()),obs_source_release);
   if(other){QMessageBox::warning(this,"Unscene","That filter name is already in use.");return;}
   Source f(obs_source_create(typeId.toUtf8().constData(),name.toUtf8().constData(),nullptr,nullptr),obs_source_release);
   if(!f){QMessageBox::warning(this,"Unscene","Could not create the filter.");return;}
   obs_source_filter_add(parent.get(),f.get());
   registerFilterUndo("add filter "+name,{expected,n.uid,uuid(f.get()),"absent",QJsonValue::Null},{expected,n.uid,uuid(f.get()),"present",savedFilter(parent.get(),f.get())});
  }else{
   auto f=findAttachedFilter(parent.get(),id);if(!f)return;
   if(action=="enable"||action=="disable"){
    bool before=obs_source_enabled(f.get());obs_source_set_enabled(f.get(),action=="enable");
    record("toggle filter",id,"enabled",before,obs_source_enabled(f.get()));
   }else if(action=="up"||action=="down"){
    int before=obs_source_filter_get_index(parent.get(),f.get());
    obs_source_filter_set_order(parent.get(),f.get(),action=="up"?OBS_ORDER_MOVE_UP:OBS_ORDER_MOVE_DOWN);
    record("reorder filter",id,"index",before,obs_source_filter_get_index(parent.get(),f.get()));
   }
   else if(action=="rename"){
    bool ok=false;auto name=QInputDialog::getText(this,"Rename filter","Name",QLineEdit::Normal,QString::fromUtf8(obs_source_get_name(f.get())),&ok).trimmed();
    if(!ok||name.isEmpty())return;
    parent=inspectorSource(n,expected);if(!parent)return;f=findAttachedFilter(parent.get(),id);if(!f)return;
    Source other(obs_source_get_filter_by_name(parent.get(),name.toUtf8().constData()),obs_source_release);
    if(other&&other.get()!=f.get()){QMessageBox::warning(this,"Unscene","That filter name is already in use.");return;}
    auto before=QString::fromUtf8(obs_source_get_name(f.get()));
    obs_source_set_name(f.get(),name.toUtf8().constData());
    record("rename filter",id,"name",before,QString::fromUtf8(obs_source_get_name(f.get())));
   }else if(action=="remove"){
    if(QMessageBox::question(this,"Remove filter","Remove this shared filter from every instance of the source?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
    parent=inspectorSource(n,expected);if(!parent)return;f=findAttachedFilter(parent.get(),id);if(!f)return;
    auto snapshot=savedFilter(parent.get(),f.get());
    FilterUndo before{expected,n.uid,id,"present",snapshot};
    if(!FilterUndo::decode(before.encode())){QMessageBox::warning(this,"Unscene","Could not save filter for undo; filter was not removed.");return;}
    obs_source_filter_remove(parent.get(),f.get());
    if(!findAttachedFilter(parent.get(),id))registerFilterUndo("remove filter",before,{expected,n.uid,id,"absent",QJsonValue::Null});
   }else return;
  }
  thumbnails.remove(n.uid);attempted.remove(n.uid);changedScene(n.key);refreshInspectorExtras();
 }
 void closeInspector(bool animate=false){inspected.reset();inspector->finishMotion();inspector->invalidate();drawer->setOpen(false,animate?motionDuration:0);}
 bool canDiscardDraft(){
  return !inspector->dirty()||QMessageBox::question(this,"Unscene","Discard unapplied inspector changes?",QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Discard;
 }
 void loadInspector(){
  if(!inspected||!sameCollection(inspectorCollection)){closeInspector();return;}
  auto n=*inspected;
  auto root=source(n.key.section('/',0,0));
  if(!withItem(n.parent,n.id,n.uid,[&](auto*i){
   auto*s=obs_sceneitem_get_source(i);
   inspector->load(QString::fromUtf8(obs_source_get_name(s)),root?QString::fromUtf8(obs_source_get_name(root.get())):QString(),TransformState::read(i),obs_sceneitem_locked(i));
  }))closeInspector();
  else {inspector->setVisual(n.video);refreshInspectorExtras(true);}
 }
 void inspect(const Node&n,bool explicitOpen){
  if(n.scene||stopping||!sameCollection(collection))return;
  if(!explicitOpen&&(!inspected||inspector->pinned()||inspector->dirty()))return;
  if(inspected&&inspected->key==n.key){if(explicitOpen)drawer->setOpen(true,motionDuration);return;}
  if(inspected&&inspector->dirty()&&!canDiscardDraft())return;
  inspected=n;inspectorCollection=collection;loadInspector();
  if(inspected)drawer->setOpen(true,motionDuration);
 }
 void applyInspector(){
  if(!inspected||!sameCollection(inspectorCollection))return;
  auto n=*inspected;auto next=inspector->draft();
  if(!TransformState::decode(next.encode()))return;
  bool conflict=false;
  bool found=withItem(n.parent,n.id,n.uid,[&](auto*i){
   auto old=TransformState::read(i);
   if(obs_sceneitem_locked(i)||old.encode()!=inspector->original().encode()){conflict=true;return;}
   if(old.encode()==next.encode())return;
   next.apply(i);auto actual=TransformState::read(i);
   auto undo=transformUndoData(n,inspectorCollection,old),redo=transformUndoData(n,inspectorCollection,actual);
   auto name=("Unscene: transform "+n.title).toUtf8();
   if(old.encode()!=actual.encode())obs_frontend_add_undo_redo_action(name.constData(),restoreInspectorTransform,restoreInspectorTransform,undo.constData(),redo.constData(),false);
   changedScene(n.key);
  });
  if(!found){closeInspector();return;}
  if(conflict){QMessageBox::warning(this,"Unscene","The item was locked or its transform changed elsewhere. Discard the draft to reload current values.");return;}
  loadInspector();
 }
 void refreshInspector(){
  if(!inspected)return;
  if(!sameCollection(inspectorCollection)){closeInspector();return;}
  auto n=*inspected;
  bool found=withItem(n.parent,n.id,n.uid,[&](auto*i){
   if(inspector->dirty()){inspector->setLocked(obs_sceneitem_locked(i));return;}
   auto now=TransformState::read(i);
   if(now.encode()!=inspector->original().encode())loadInspector();else inspector->setLocked(obs_sceneitem_locked(i));
  });
  if(!found)closeInspector();else refreshInspectorExtras();
 }
 QPointer<QWidget> nativeHoverRow; QString nativeHoverKey;
 QSet<QString> opened,nativeSelection; QString selected,collection,nativeSelectionRoot; QVector<Node> previous; bool initialized=false, pending=false, stopping=false;
 ThumbnailCache thumbnails;
 QHash<QString,qint64> attempted;
 QHash<QString,QPointer<QLabel>> labels;
 QMultiHash<QString,QString> keys;
 QElapsedTimer clock;
 AppearanceStore appearances{configPath("appearance.ini")};
 NavigationStore navigation{configPath("navigation.ini")};
 std::shared_ptr<unscene::ContextNotes> notes=std::make_shared<unscene::ContextNotes>(sharedConfigPath("context-notes.json"));
 std::unique_ptr<unscene::SharedFileWatch> sharedWatch;
 unscene::RowStripes stripes;
 QString noteKeyFor(const Node&n,bool placement=false)const{
  if(n.folder)return {};
  return placement?(n.scene?QString{}:unscene::noteKey("item",n.uid,n.parent,n.id)):unscene::noteKey(n.noteScene?"scene":"source",n.uid);
 }
 bool noteTargetValid(const Node&n,const QString&expected){
  if(!sameCollection(expected)||n.folder)return false;
  auto s=source(n.uid);if(!s||obs_source_removed(s.get()))return false;
  return n.scene?obs_source_get_type(s.get())==OBS_SOURCE_TYPE_SCENE:withItem(n.parent,n.id,n.uid,[](auto*){});
 }
 void editNote(const Node&n,bool placement,const QString&expected){
  QPointer<Dock> safe(this);
  unscene::editContextNote(this,notes,noteKeyFor(n,placement),n.title+(placement?" — this placement":""),
   [safe,n,expected]{return safe&&safe->noteTargetValid(n,expected);},
   [safe]{if(safe){safe->dirty=true;safe->request();}});
 }
 void queueNote(const Node&n,bool placement,const QString&expected){
  QTimer::singleShot(0,this,[this,n,placement,expected]{editNote(n,placement,expected);});
 }
 void noteBadgeClicked(const Node&n,const QString&expected){
  if(!noteTargetValid(n,expected))return;
  const auto shared=notes->get(noteKeyFor(n)),item=notes->get(noteKeyFor(n,true));
  if(!shared.isEmpty()&&!item.isEmpty()){
   QMenu menu(this);auto*a=menu.addAction("Edit shared note…"),*b=menu.addAction("Edit placement note…");
   connect(a,&QAction::triggered,this,[this,n,expected]{queueNote(n,false,expected);});
   connect(b,&QAction::triggered,this,[this,n,expected]{queueNote(n,true,expected);});menu.exec(QCursor::pos());
  }else queueNote(n,shared.isEmpty()&&!item.isEmpty(),expected);
 }
 void reloadSharedAppearance(){
  if(auto next=unscene::readStripes(sharedConfigPath("rules.json"));next&& !(*next==stripes)){stripes=*next;dirty=true;}
  notes->reload();if(dirty)request();
 }
 bool stripeEnabled(bool scenes)const{
  const int local=navigation.stripeMode(scenes);return local<0?(scenes?stripes.scenes:stripes.sources):local==1;
 }
 SceneFolderStore folderStore{configPath("scene-folders.ini")};
 SceneFolders folders;
 SceneTabBar*sceneTabs=nullptr;
 QWidget*tabStrip=nullptr;
 bool hideSingleTab=navigation.hideSingleTab();
 FolderHistory folderHistory;
 QString activeTab,programTab,previewTab;
 bool tabsDirty=true;
 Density sceneDensity=navigation.sceneDensity(),sourceDensity=navigation.sourceDensity();
 QLineEdit*search;
 GlyphButton *collapse,*expand;
 QString query,searchType;
 enum SearchScope{All,Scenes,Sources,FilterMatches};
 SearchScope searchScope=All;
 GlyphButton *searchFacet=nullptr;
 QLabel *searchCount=nullptr;
 bool dirty=true;
 QSet<QString> sceneKeys,snapshotKeys,favorites;
 QHash<QString,int> tabCounts;
 bool allTabsSearch=navigation.searchAllTabs();
 struct RowEntry{Node node;Row*row;Reveal*shell;};
 QHash<QString,RowEntry> rowEntries;
 QVector<QString> rowOrder;
 QPointer<Row> dropMarker;
 QString dragCollection,dragKey,reorderLead;
 QTimer dragScrollTimer;
 QPoint dragPosition;
 void clearDrag(){
  dragScrollTimer.stop();
  if(sceneTabs)sceneTabs->setDropTab(-1);
  if(dropMarker)dropMarker->setDropIndicator(0);dropMarker=nullptr;
  if(!dragKey.isEmpty()){auto it=rowEntries.find(dragKey);if(it!=rowEntries.end())it->row->cancelGesture();}
  dragKey.clear();dragCollection.clear();
 }
 int dragStep()const{
  auto*view=scroll->viewport();
  const int edge=qBound(24,fontMetrics().height()*3,64);
  return dragScrollStep(view->rect(),view->mapFromGlobal(dragPosition),edge);
 }
 struct OrganizationDrop{QString parent;int tab=-1;QString row;int edge=2;};
 std::optional<OrganizationDrop> organizationTarget(const Node&from,QPoint pos){
  if(!(from.scene||from.folder)||searching()||!sameCollection(collection))return {};
  auto valid=[&](const QString&id){
   auto next=folders;auto old=from.folder?next.parentOfFolder(from.key):next.parentOfScene(from.uid);
   return old!=id&&(from.folder?next.moveFolder(from.key,id):next.moveScene(from.uid,id));
  };
  auto tabPos=sceneTabs->mapFromGlobal(pos);int tab=sceneTabs->isVisible()&&sceneTabs->rect().contains(tabPos)?sceneTabs->tabAt(tabPos):-1;
  if(tab>=0){auto id=sceneTabs->tabData(tab).toString();if(valid(id))return OrganizationDrop{id,tab,{}};return {};}
  if(!scroll->viewport()->rect().contains(scroll->viewport()->mapFromGlobal(pos)))return {};
  for(auto&entry:rowEntries){auto&n=entry.node;auto*r=entry.row;
   auto local=r->mapFromGlobal(pos);
   if(!r->isVisible()||!r->rect().contains(local))continue;
   if(n.folder&&valid(n.key))return OrganizationDrop{n.key,-1,n.key};
   if(from.scene&&n.scene&&from.uid!=n.uid&&folders.parentOfScene(from.uid)==folders.parentOfScene(n.uid)&&favorites.contains(from.uid)==favorites.contains(n.uid))
    return OrganizationDrop{folders.parentOfScene(n.uid),-1,n.key,local.y()<r->height()/2?-1:1};
  }
  return {};
 }
 bool updateDropMarker(const Node&from,QPoint pos){
  if(from.scene||from.folder){
   auto target=organizationTarget(from,pos);
   sceneTabs->setDropTab(target?target->tab:-1);
   Row*next=target&&!target->row.isEmpty()?rowEntries.value(target->row).row:nullptr;
   if(dropMarker&&dropMarker!=next)dropMarker->setDropIndicator(0);
   dropMarker=next;if(next)next->setDropIndicator(target->edge);
   return target.has_value();
  }
  auto target=dropTarget(from,pos);
  Row*next=target&&sameCollection(dragCollection)?rowEntries.value(target->first.key).row:nullptr;
  if(dropMarker&&dropMarker!=next)dropMarker->setDropIndicator(0);
  dropMarker=next;if(next)next->setDropIndicator(target->second?-1:1);
  return next!=nullptr;
 }
 void updateDragScroll(){
  auto*bar=scroll->verticalScrollBar();const int step=dragStep();
  const bool canMove=(step<0&&bar->value()>bar->minimum())||(step>0&&bar->value()<bar->maximum());
  if(canMove){if(!dragScrollTimer.isActive())dragScrollTimer.start();}
  else dragScrollTimer.stop();
 }
 void scrollDraggedRow(){
  auto it=rowEntries.find(dragKey);
  if(stopping||!isVisible()||searching()||!sameCollection(dragCollection)||it==rowEntries.end()||!(QApplication::mouseButtons()&Qt::LeftButton)){clearDrag();return;}
  auto*bar=scroll->verticalScrollBar();
  bar->setValue(bar->value()+dragStep());
  updateDropMarker(it->node,dragPosition);updateDragScroll();
 }
 std::optional<QPair<Node,bool>> dropTarget(const Node&from,QPoint pos){
  if(from.scene||from.folder||from.locked||searching()||!sameCollection(collection)||!scroll->viewport()->rect().contains(scroll->viewport()->mapFromGlobal(pos)))return {};
  for(auto&entry:rowEntries){
   const auto&n=entry.node;if(n.scene||n.folder||n.key==from.key||n.parent!=from.parent)continue;
   auto*r=entry.row;if(!r->isVisible())continue;
   auto local=r->mapFromGlobal(pos);
   if(r->rect().contains(local))return QPair<Node,bool>{n,local.y()<r->height()/2};
  }return {};
 }
 bool dragMove(const Node&from,QPoint pos){
  if(stopping||searching()||from.locked||!sameCollection(collection))return false;
  if(rows->moving())rows->finish();
  if(dragKey!=from.key){clearDrag();dragKey=from.key;dragCollection=collection;}
  dragPosition=pos;
  auto valid=updateDropMarker(from,pos);updateDragScroll();return valid;
 }
 void applySiblingOrder(const Node&n,const QString&expected,const QStringList&before,const QStringList&after){
  if(!sameCollection(expected)||before==after)return;
  auto p=source(n.parent);auto*scene=p?ownerScene(p.get()):nullptr;
  auto*i=scene?obs_scene_find_sceneitem_by_id(scene,n.id):nullptr;
  if(!i||uuid(obs_sceneitem_get_source(i))!=n.uid||obs_sceneitem_locked(i))return;
  if(!applyOrder(scene,before,after))return;
  reorderLead=n.key;
  auto undo=OrderUndo{expected,n.parent,after,before}.encode(),redo=OrderUndo{expected,n.parent,before,after}.encode();
  auto title=("Unscene: reorder "+n.title).toUtf8();
  obs_frontend_add_undo_redo_action(title.constData(),restoreOrder,restoreOrder,undo.constData(),redo.constData(),false);
  changedScene(n.key);
 }
 void finishDrag(const Node&from,QPoint pos){
  if(from.scene||from.folder){
   auto expected=dragCollection;auto target=organizationTarget(from,pos);bool valid=dragKey==from.key&&sameCollection(expected);clearDrag();
   if(valid&&target){
    if(target->edge==2)moveOrganization(from,target->parent,expected);
    else reorderScene(from.uid,target->row,target->edge<0,expected);
   }
   return;
  }
  auto expected=dragCollection;auto target=dropTarget(from,pos);bool valid=dragKey==from.key&&sameCollection(expected);clearDrag();
  if(!valid||!target)return;
  auto p=source(from.parent);auto before=currentOrder(p?ownerScene(p.get()):nullptr);
  auto after=moveRelative(before,nodeOrderKey(from),nodeOrderKey(target->first),target->second);
  if(after)applySiblingOrder(from,expected,before,*after);
 }
 void changeItemState(const Node&n,const QString&expected,const QString&field,int value=-1){
  if(stopping||n.scene||!sameCollection(expected))return;
  withItem(n.parent,n.id,n.uid,[&](auto*i){
   int before=readItemState(i,field);if(before<0)return;
   int after=value<0?(before==0?1:0):value;
   if(before==after||!writeItemState(i,field,after))return;
   ItemStateUndo undo{expected,n.parent,n.uid,field,n.id,after,before},redo{expected,n.parent,n.uid,field,n.id,before,after};
   auto a=undo.encode(),b=redo.encode();
   QString label=field=="visibility"?(after?"show":"hide"):field=="locked"?(after?"lock":"unlock"):field=="scale"?"scale filtering":field=="blend"?"blending mode":"blending method";
   auto title=("Unscene: "+label+" "+n.title).toUtf8();
   obs_frontend_add_undo_redo_action(title.constData(),restoreItemState,restoreItemState,a.constData(),b.constData(),false);
   changedScene(n.key);
  });
 }
 void moveItem(const Node&n,int movement){
  if(n.scene||n.locked||!sameCollection(collection))return;
  auto p=source(n.parent);auto before=currentOrder(p?ownerScene(p.get()):nullptr);auto after=before;
  auto index=before.indexOf(nodeOrderKey(n));if(index<0)return;
  int dest=int(index);
  switch(movement){case OBS_ORDER_MOVE_UP:--dest;break;case OBS_ORDER_MOVE_DOWN:++dest;break;case OBS_ORDER_MOVE_TOP:dest=0;break;case OBS_ORDER_MOVE_BOTTOM:dest=after.size()-1;break;default:return;}
  dest=qBound(0,dest,int(after.size())-1);if(dest==index)return;
  after.move(index,dest);applySiblingOrder(n,collection,before,after);
 }
 QVector<QPointer<Reveal>> retiring;
 QVector<GlyphButton*> toolbar;
 int motionDuration=navigation.motionDuration();
 SnapshotMode snapshotMode=navigation.snapshotMode();
 SnapshotCapture snapshotCapture;
 // A single temporary AUX_VIEW showing reference, never a Program activation.
 // Own the OBS reference as well so deletion/collection changes are safe.
 struct ShowingRelease {void operator()(obs_source_t*s)const{if(s){obs_source_dec_showing(s);obs_source_release(s);}}};
 std::unique_ptr<obs_source_t,ShowingRelease> warming;
 QString warmingKey,warmingUid;
 qint64 warmingSince=0;
 void cancelSnapshotWarmup(){warming.reset();warmingKey.clear();warmingUid.clear();}
 bool snapshotOutputStarting=false;
 QPointer<QWidget> pickerConsumer;
 QStringList pickerIds;
 QString pickerCollection;
 qint64 pickerRequested=0;
 bool pickerActive()const{return pickerConsumer&&pickerConsumer->isVisible()&&clock.elapsed()-pickerRequested<650;}
 void clearPickerRequest(){pickerConsumer.clear();pickerIds.clear();pickerCollection.clear();if(warmingKey.startsWith("picker/"))cancelSnapshotWarmup();}
 bool updatePickerSnapshots(){
  if(!pickerActive()){clearPickerRequest();return false;}
  if(stopping||!captureAllowed()||pickerCollection!=currentCollection()){cancelSnapshotWarmup();return true;}
  const auto now=clock.elapsed();
  if(warming&&!warmingKey.startsWith("picker/"))cancelSnapshotWarmup();
  auto capture=[&](const QString&id,obs_source_t*s){
   attempted.insert(id,now);
   if(!captureAllowed()||!s||obs_source_removed(s))return;
   auto image=snapshotCapture.capture(s);if(!hasVisiblePixels(image))return;
   auto pix=QPixmap::fromImage(image);thumbnails.insert(id,pix);
   for(const auto&key:keys.values(id)){auto l=labels.value(key);if(l&&snapshotKeys.contains(key)&&!artworkOverrides.contains(id))l->setPixmap(pix.scaled(l->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));}
  };
  if(warming){
   if(!pickerIds.contains(warmingUid)||obs_source_removed(warming.get())){cancelSnapshotWarmup();return true;}
   if(now-warmingSince<800)return true;
   if(!obs_source_showing(warming.get())&&now-warmingSince<2000)return true;
   capture(warmingUid,warming.get());cancelSnapshotWarmup();return true;
  }
  for(const auto&id:pickerIds){
   if(thumbnails.contains(id)||(attempted.contains(id)&&now-attempted.value(id)<10000))continue;
   auto s=source(id);if(!s||obs_source_removed(s.get())||!(obs_source_get_output_flags(s.get())&OBS_SOURCE_VIDEO))continue;
   if(!captureAllowed())return true;
   if(obs_source_showing(s.get())){capture(id,s.get());return true;}
   attempted.insert(id,now);obs_source_inc_showing(s.get());warming.reset(s.release());warmingKey="picker/"+id;warmingUid=id;warmingSince=now;return true;
  }
  return true;
 }
 bool captureAllowed()const{
  return !snapshotOutputStarting&&canCapture(snapshotMode,{obs_frontend_streaming_active(),obs_frontend_recording_active(),obs_frontend_replay_buffer_active(),obs_frontend_virtualcam_active()});
 }
 bool resetRows=false,animateStructure=false;
 void finishRetiring(){
  for(auto shell:retiring)if(shell){shell->onSettled={};rows->removeWidget(shell);delete shell;}
  retiring.clear();
 }
 bool layoutMoving()const{
  if(rows->moving()||drawer->moving()||inspector->motionActive())return true;
  for(auto shell:retiring)if(shell&&shell->moving())return true;
  for(const auto&e:rowEntries)if(e.shell->moving()||e.row->motionActive())return true;
  return false;
 }
 void setMotion(int ms){
  motionDuration=ms;navigation.saveMotion(ms);inspector->setMotionDuration(ms);if(!ms&&drawer->moving())drawer->finish();
  if(!ms){rows->finish();finishRetiring();}
  for(auto&e:rowEntries){e.row->setMotionDuration(ms);if(!ms)e.shell->finish();}
  for(auto*b:toolbar)b->setMotionDuration(ms);
 }

 bool searching()const{return !query.trimmed().isEmpty()||searchScope!=All||!searchType.isEmpty();}
 void searchChanged(){
  animateStructure=true;collapse->setEnabled(!searching());expand->setEnabled(!searching());
  if(searchFacet)searchFacet->setToolTip(searchScope==All&&searchType.isEmpty()?"Search filters":"Search filters active — click to change");
  dirty=true;request();
 }
 void addSearchFilterNames(Node &n,obs_source_t *s){
  if(!searching()||!s)return;
  obs_source_enum_filters(s,[](obs_source_t*,obs_source_t*f,void*p){
   auto &text=*static_cast<QString*>(p);
   text+=" "+QString::fromUtf8(obs_source_get_name(f))+" "+QString::fromUtf8(obs_source_get_unversioned_id(f))+" "+QString::fromUtf8(obs_source_get_display_name(obs_source_get_id(f)));
  },&n.filterText);
 }
 bool matchesSearch(const Node &n)const{
  if(searchScope==Scenes&&!n.scene)return false;
  if(searchScope==Sources&&(n.scene||n.folder))return false;
  if(searchScope==FilterMatches&&n.filterText.trimmed().isEmpty())return false;
  if(!searchType.isEmpty()&&n.type!=searchType)return false;
  if(searchScope==FilterMatches)return searchTerms(query,n.filterText);
  return searchTerms(query,n.title+" "+n.type+" "+n.typeName+" "+n.filterText);
 }
 void searchMenu(){
  QMenu menu(this);auto *scope=menu.addMenu("Search scope");auto *group=new QActionGroup(scope);group->setExclusive(true);
  const QStringList labels{"Everything","Scenes","Sources","Sources with matching filters"};
  for(int i=0;i<labels.size();++i){auto*a=scope->addAction(labels[i]);a->setCheckable(true);a->setChecked(i==searchScope);group->addAction(a);connect(a,&QAction::triggered,this,[this,i]{searchScope=static_cast<SearchScope>(i);searchType.clear();searchChanged();});}
  auto *types=menu.addMenu("Source type");QMap<QString,QString> available;
  auto add=[](void *opaque,obs_source_t *s){
   auto &map=*static_cast<QMap<QString,QString>*>(opaque);
   if(!obs_source_removed(s)){auto id=QString::fromUtf8(obs_source_get_unversioned_id(s));if(!id.isEmpty()){auto label=QString::fromUtf8(obs_source_get_display_name(obs_source_get_id(s)));map[id]=label.isEmpty()?id:label;}}
   return true;
  };
  obs_enum_sources(add,&available);obs_enum_scenes(add,&available);
  auto *typeGroup=new QActionGroup(types);typeGroup->setExclusive(true);
  auto addType=[&](const QString &id,const QString &label){auto*a=types->addAction(label);a->setCheckable(true);a->setChecked(id==searchType);typeGroup->addAction(a);connect(a,&QAction::triggered,this,[this,id]{searchType=id;searchChanged();});};
  addType({},"All types");for(auto it=available.cbegin();it!=available.cend();++it)addType(it.key(),it.value());
  auto *all=menu.addAction("Search across all tabs");all->setCheckable(true);all->setChecked(allTabsSearch);connect(all,&QAction::toggled,this,[this](bool value){allTabsSearch=value;navigation.saveSearchAllTabs(value);search->setPlaceholderText(value?"Find across tabs…":"Find in tab…");searchChanged();});
  menu.addSeparator();menu.addAction("Clear search and filters",this,[this]{searchType.clear();searchScope=All;search->clear();searchChanged();});
  menu.exec(searchFacet->mapToGlobal(QPoint(0,searchFacet->height())));
 }
 Density density(const Node&n)const{return n.folder?Density::Compact:n.scene?sceneDensity:sourceDensity;}
 void saveOpened(){if(!collection.isEmpty()&&!navigation.saveOpened(collection,opened))blog(LOG_WARNING,"[Unscene] Could not save expansion settings");}
 void changeDensity(bool scenes,Density d){
  (scenes?sceneDensity:sourceDensity)=d;
  if(!navigation.saveDensity(sceneDensity,sourceDensity))blog(LOG_WARNING,"[Unscene] Could not save density settings");
  dirty=true;request();
 }
 void selectTab(const QString&id){
  if(!sameCollection(collection)||!folders.validTab(id)||id==activeTab)return;
  activeTab=id;folderStore.saveTab(collection,id);tabsDirty=true;dirty=true;animateStructure=false;
  clearDrag();selected.clear();request();
 }
 void refreshTabs(){
  if(sceneTabs->gestureActive())return;
  if(!folders.validTab(activeTab)){activeTab.clear();folderStore.saveTab(collection,activeTab);}
  QVector<QPair<QString,QString>> wanted{{{},QStringLiteral("Unfiled")}};
  for(const auto&f:folders.folders())if(f.parent.isEmpty())wanted.append({f.id,f.name});
  auto label=[&](const QPair<QString,QString>&t){return QString("%1  %2").arg(QString(t.second).replace("&","&&")).arg(tabCounts.value(t.first));};
  QSignalBlocker block(sceneTabs);
  bool rebuild=sceneTabs->count()!=wanted.size();
  for(int i=0;!rebuild&&i<wanted.size();++i)rebuild=sceneTabs->tabData(i).toString()!=wanted[i].first||sceneTabs->tabText(i)!=label(wanted[i]);
  if(rebuild){while(sceneTabs->count())sceneTabs->removeTab(0);
   for(const auto&t:wanted){int i=sceneTabs->addTab(label(t));sceneTabs->setTabData(i,t.first);}
  }
  for(int i=0;i<wanted.size();++i){
   auto id=wanted[i].first;auto title=wanted[i].second;bool live=id==programTab,preview=id==previewTab;
   QString tip=QString("%1 — %2 scene(s)").arg(title).arg(tabCounts.value(id));if(live)tip+=" — contains live scene";if(preview)tip+=" — contains preview scene";
   sceneTabs->setTabToolTip(i,tip);
   QIcon icon;auto appearance=appearances.load(id);
   auto art=live?glyphPixmap("live",sceneTabs->palette().color(QPalette::Text),16,sceneTabs->devicePixelRatioF()):appearancePixmap(appearance,sceneTabs->palette(),QSize(16,16));
   if(appearance.color.isValid()){
    if(art.isNull()){art=QPixmap(16,16);art.fill(Qt::transparent);}
    QPainter p(&art);p.setRenderHint(QPainter::Antialiasing);auto r=QRectF(0,0,art.deviceIndependentSize().width(),art.deviceIndependentSize().height());
    p.setPen(QPen(sceneTabs->palette().color(QPalette::Base),1));p.setBrush(appearance.color);
    p.drawEllipse(live||appearance.mode!="auto"?r.adjusted(9,9,-1,-1):r.adjusted(3,3,-3,-3));
   }
   if(!art.isNull())icon=QIcon(art);
   sceneTabs->setTabIcon(i,icon);
   if(id==activeTab)sceneTabs->setCurrentIndex(i);
  }
  tabStrip->setVisible(showSceneTabStrip(sceneTabs->count(),hideSingleTab));
  tabsDirty=false;
 }
 void tabOverflow(QWidget*anchor){
  QMenu menu(this);for(int i=0;i<sceneTabs->count();++i){
   auto id=sceneTabs->tabData(i).toString();auto*a=menu.addAction(sceneTabs->tabIcon(i),sceneTabs->tabText(i));
   a->setCheckable(true);a->setChecked(id==activeTab);connect(a,&QAction::triggered,this,[this,id]{selectTab(id);});
  }
  if(!favorites.isEmpty()){
   auto*sub=menu.addMenu("Pinned scenes");obs_frontend_source_list list={};obs_frontend_get_scenes(&list);
   for(size_t i=0;i<list.sources.num;i++){auto*s=list.sources.array[i];auto id=uuid(s);if(!favorites.contains(id))continue;
    auto*a=sub->addAction(QString::fromUtf8(obs_source_get_name(s)));auto expected=collection;connect(a,&QAction::triggered,this,[this,id,expected]{if(sameCollection(expected))jumpToScene(id);});
   }obs_frontend_source_list_free(&list);
   if(sub->actions().isEmpty())sub->setEnabled(false);
  }
  menu.exec(anchor->mapToGlobal(QPoint(0,anchor->height())));
 }
 void jumpToScene(const QString&id){
  if(!sameCollection(collection))return;
  auto s=source(id);if(!s||obs_source_removed(s.get())||!obs_scene_from_source(s.get()))return;
  searchScope=All;searchType.clear();search->clear();searchChanged();selectTab(folders.rootForScene(id));
  for(auto p=folders.parentOfScene(id);!p.isEmpty();p=folders.parentOfFolder(p))opened.insert(p);
  opened.insert(id);selected=id;saveOpened();dirty=true;request();
  QTimer::singleShot(0,this,[this,id]{auto it=rowEntries.find(id);if(it!=rowEntries.end())scroll->ensureWidgetVisible(it->row);});
 }
 void toggleFavorite(const QString&id,const QString&expected){
  if(!sameCollection(expected))return;
  auto next=favorites;if(next.contains(id))next.remove(id);else next.insert(id);
  if(navigation.saveFavorites(expected,next)){favorites=next;dirty=true;request();}
 }
 QStringList siblingScenes(const QString&parent){
  obs_frontend_source_list list={};obs_frontend_get_scenes(&list);QStringList ids;
  for(size_t i=0;i<list.sources.num;i++){auto id=uuid(list.sources.array[i]);if(folders.parentOfScene(id)==parent)ids.append(id);}
  obs_frontend_source_list_free(&list);return folders.orderedScenes(parent,ids);
 }
 void reorderScene(const QString&id,const QString&target,bool before,const QString&expected){
  if(!sameCollection(expected)||id==target||folders.parentOfScene(id)!=folders.parentOfScene(target)||favorites.contains(id)!=favorites.contains(target))return;
  auto parent=folders.parentOfScene(id);auto ids=siblingScenes(parent);if(!ids.contains(id)||!ids.contains(target))return;
  ids.removeAll(id);auto index=ids.indexOf(target);ids.insert(index+(before?0:1),id);
  auto next=folders;if(next.reorderScenes(parent,ids))saveFolders(next,expected);
 }
 void saveTabSelection(const QString&id){activeTab=id;folderStore.saveTab(collection,id);tabsDirty=true;dirty=true;request();}
 bool saveFolders(const SceneFolders&next,const QString&expected,bool record=true){
  if(!sameCollection(expected))return false;
  const auto before=folders.encode(),after=next.encode();
  if(before==after)return true;
  if(!folderStore.save(expected,next)){QMessageBox::warning(this,"Unscene","Could not save scene folders.");return false;}
  if(record)folderHistory.record(before,after);
  folders=next;tabsDirty=true;animateStructure=true;dirty=true;request();return true;
 }
 void restoreOrganization(bool undo){
  auto target=undo?folderHistory.undoTarget(folders.encode()):folderHistory.redoTarget(folders.encode());
  if(target.isEmpty())return;
  if(saveFolders(SceneFolders::decode(target),collection,false)){
   if(undo)folderHistory.didUndo();else folderHistory.didRedo();
  }
 }
 void addOrganizationHistory(QMenu&menu){
  auto*undo=menu.addAction("Undo organization change");undo->setEnabled(folderHistory.canUndo());
  auto*redo=menu.addAction("Redo organization change");redo->setEnabled(folderHistory.canRedo());
  connect(undo,&QAction::triggered,this,[this]{restoreOrganization(true);});
  connect(redo,&QAction::triggered,this,[this]{restoreOrganization(false);});
 }
 void moveOrganization(const Node&n,const QString&id,const QString&expected){
  if(!sameCollection(expected))return;
  if(!n.folder){auto scene=source(n.uid);if(!scene||obs_source_removed(scene.get())||!obs_scene_from_source(scene.get()))return;}
  auto next=folders;if(!(n.folder?next.moveFolder(n.key,id):next.moveScene(n.uid,id)))return;
  if(saveFolders(next,expected)&&!id.isEmpty()){
   for(auto current=id;!current.isEmpty();current=folders.parentOfFolder(current))opened.insert(current);
   saveOpened();
  }
 }
 void createScene(const QString&parent,const QString&expected,const QString&duplicate={}){
  if(!sameCollection(expected)||(!parent.isEmpty()&&!folders.contains(parent)))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  auto original=duplicate.isEmpty()?Source(nullptr,obs_source_release):source(duplicate);
  if(!duplicate.isEmpty()&&(!original||!obs_scene_from_source(original.get())||obs_source_removed(original.get())))return;
  QString base=original?QString::fromUtf8(obs_source_get_name(original.get()))+" copy":QStringLiteral("Scene");
  QString suggested=base;for(int i=2;;++i){
   Source exists(obs_get_source_by_name(suggested.toUtf8().constData()),obs_source_release);if(!exists)break;
   suggested=base+" "+QString::number(i);
  }
  bool ok=false;auto name=QInputDialog::getText(this,original?"Duplicate scene (shared sources)":"New scene","Scene name",QLineEdit::Normal,suggested,&ok).trimmed();
  if(!ok||name.isEmpty()||!sameCollection(expected)||(!parent.isEmpty()&&!folders.contains(parent)))return;
  Source exists(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);
  if(exists){QMessageBox::warning(this,"Unscene","That scene or source name is already in use.");return;}
  if(original&&obs_source_removed(original.get()))return;
  std::unique_ptr<obs_scene_t,decltype(&obs_scene_release)> scene(original?obs_scene_duplicate(obs_scene_from_source(original.get()),name.toUtf8().constData(),OBS_SCENE_DUP_REFS):obs_scene_create(name.toUtf8().constData()),obs_scene_release);
  if(!scene){QMessageBox::warning(this,"Unscene","OBS could not create the scene.");return;}
  auto id=uuid(obs_scene_get_source(scene.get()));
  auto next=folders;if(next.moveScene(id,parent))saveFolders(next,expected);
  obs_frontend_save();dirty=true;tabsDirty=true;request();
 }
 void newFolder(const QString&parent,const QString&expected){
  if(!sameCollection(expected))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  bool ok=false;auto name=QInputDialog::getText(this,parent.isEmpty()?"New scene tab":"New scene folder",parent.isEmpty()?"Tab name":"Folder name",QLineEdit::Normal,parent.isEmpty()?"New tab":"New folder",&ok).trimmed();
  if(!ok||name.isEmpty()||!sameCollection(expected))return;
  auto next=folders;auto id=next.add(name,parent);
  if(id.isEmpty()){QMessageBox::information(this,"Unscene","Folder limit reached or parent unavailable.");return;}
  if(saveFolders(next,expected)){opened.insert(id);if(!parent.isEmpty())opened.insert(parent);else saveTabSelection(id);saveOpened();}
 }
 void moveFolderMenu(QMenu&menu,const Node&n,const QString&expected){
  auto*sub=menu.addMenu("Move to tab / folder");
  auto parent=n.folder?folders.parentOfFolder(n.key):folders.parentOfScene(n.uid);
  auto add=[&](const QString&id,const QString&title){
   auto candidate=folders;bool valid=n.folder?candidate.moveFolder(n.key,id):candidate.moveScene(n.uid,id);
   auto*a=sub->addAction(title);a->setEnabled(valid&&id!=parent);
   connect(a,&QAction::triggered,this,[this,n,id,expected]{
    moveOrganization(n,id,expected);
   });
  };
  add({},"Unfiled");for(const auto&f:folders.folders())add(f.id,folders.path(f.id));
 }
 void folderMenu(const Node&n,const QPoint&pos){
  auto expected=collection;if(!sameCollection(expected)||!folders.contains(n.key))return;
  QMenu menu(this);
  auto*newScene=menu.addAction("New scene here…");connect(newScene,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{createScene(n.key,expected);});});
  auto*create=menu.addAction("New subfolder…");
  connect(create,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{newFolder(n.key,expected);});});
  moveFolderMenu(menu,n,expected);
  const bool isTab=folders.validTab(n.key);
  if(isTab){
   auto order=folders.rootTabs();int index=order.indexOf(n.key);
   for(int offset:{-1,1}){
    auto*a=menu.addAction(offset<0?"Move tab left":"Move tab right");a->setEnabled(index>=0&&index+offset>=0&&index+offset<order.size());
    connect(a,&QAction::triggered,this,[this,n,expected,offset]{
     auto next=folders;auto ids=next.rootTabs();int i=ids.indexOf(n.key);
     if(i>=0&&i+offset>=0&&i+offset<ids.size()){ids.move(i,i+offset);if(next.reorderTabs(ids))saveFolders(next,expected);}
    });
   }
   auto*duplicate=menu.addAction("Duplicate folder structure…");
   connect(duplicate,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{
    if(!sameCollection(expected))return;QScopedValueRollback<bool> guard(editingAppearance,true);
    bool ok=false;auto name=QInputDialog::getText(this,"Duplicate tab structure","New tab name (no scenes copied)",QLineEdit::Normal,n.title+" copy",&ok).trimmed();
    if(!ok||!sameCollection(expected))return;auto next=folders;auto id=next.duplicateStructure(n.key,name);
    if(id.isEmpty()){QMessageBox::information(this,"Unscene","Could not duplicate folder structure.");return;}
    if(saveFolders(next,expected))saveTabSelection(id);
   });});
  }
  auto*rename=menu.addAction(isTab?"Rename tab…":"Rename folder…");
  connect(rename,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{
   if(!sameCollection(expected))return;QScopedValueRollback<bool> guard(editingAppearance,true);
   bool ok=false;auto name=QInputDialog::getText(this,"Rename folder","Name",QLineEdit::Normal,n.title,&ok).trimmed();
   if(ok&&sameCollection(expected)){auto next=folders;if(next.rename(n.key,name))saveFolders(next,expected);}
  });});
  auto*appearance=menu.addAction("Appearance…");connect(appearance,&QAction::triggered,this,[this,n]{queueAppearance(n);});
  auto*remove=menu.addAction(isTab?"Remove tab (keep contents)":"Remove folder (keep contents)");
  connect(remove,&QAction::triggered,this,[this,n,expected]{
   if(!sameCollection(expected))return;auto next=folders;
   if(next.remove(n.key)&&saveFolders(next,expected)){opened.remove(n.key);saveOpened();}
  });
  menu.addSeparator();addOrganizationHistory(menu);
  menu.exec(pos);
 }
 void densityMenu(QWidget*anchor){
  QMenu menu(this);
  auto*production=menu.addAction("Production canvases…");
  connect(production,&QAction::triggered,this,[this]{
   QTimer::singleShot(0,this,[this]{
    if(stopping)return;
    if(auto *open=findChild<QDialog*>("unscene-production-canvases")){open->show();open->raise();return;}
    (new unscene::CanvasProductionDialog(this))->show();
   });
  });
  auto*newScene=menu.addAction("New scene in this tab…");auto tab=activeTab,scope=collection;
  connect(newScene,&QAction::triggered,this,[this,tab,scope]{QTimer::singleShot(0,this,[this,tab,scope]{createScene(tab,scope);});});
  auto*globalSearch=menu.addAction("Search all tabs");globalSearch->setCheckable(true);globalSearch->setChecked(allTabsSearch);
  connect(globalSearch,&QAction::toggled,this,[this](bool on){allTabsSearch=on;navigation.saveSearchAllTabs(on);search->setPlaceholderText(on?"Find across tabs…":"Find in tab…");dirty=true;request();});
  auto*folder=menu.addAction("New scene tab…");auto expected=collection;connect(folder,&QAction::triggered,this,[this,expected]{QTimer::singleShot(0,this,[this,expected]{newFolder({},expected);});});
  auto*hideTabs=menu.addAction("Hide tab row when only one tab");hideTabs->setCheckable(true);hideTabs->setChecked(hideSingleTab);
  connect(hideTabs,&QAction::toggled,this,[this](bool on){
   if(!navigation.saveHideSingleTab(on)){blog(LOG_WARNING,"[Unscene] Could not save tab visibility preference");return;}
   hideSingleTab=on;clearDrag();tabsDirty=true;request();
  });
  // The overflow remains reachable from settings even when the tab strip
  // is hidden, including pinned-scene navigation.
  auto*allTabs=menu.addAction("All scene tabs / pinned scenes…");
  connect(allTabs,&QAction::triggered,this,[this,anchor]{QTimer::singleShot(0,this,[this,anchor]{tabOverflow(anchor);});});
  addOrganizationHistory(menu);
  menu.addSeparator();
  auto*backgrounds=menu.addMenu("Alternating backgrounds");
  for(bool scenes:{true,false}){
   auto*sub=backgrounds->addMenu(scenes?"Scenes":"Sources");auto*group=new QActionGroup(sub);group->setExclusive(true);
   for(int mode:{-1,1,0}){
    auto*a=sub->addAction(mode<0?"Follow Aftermarket":mode==1?"On":"Off");a->setCheckable(true);a->setChecked(navigation.stripeMode(scenes)==mode);group->addAction(a);
    connect(a,&QAction::triggered,this,[this,scenes,mode]{navigation.saveStripeMode(scenes,mode);dirty=true;request();});
   }
  }
  for(bool scenes:{true,false}){
   auto*sub=menu.addMenu(scenes?"Scene thumbnails":"Source thumbnails");
   auto*group=new QActionGroup(sub);group->setExclusive(true);
   for(auto d:{Density::Compact,Density::Normal,Density::Large}){
    auto*a=sub->addAction(d==Density::Compact?"Compact (icons)":d==Density::Normal?"Standard":"Large");
    a->setCheckable(true);a->setChecked((scenes?sceneDensity:sourceDensity)==d);group->addAction(a);
    connect(a,&QAction::triggered,this,[this,scenes,d]{changeDensity(scenes,d);});
   }
  }
  auto*captures=menu.addMenu("Snapshot capture");auto*captureGroup=new QActionGroup(captures);
  for(auto mode:{SnapshotMode::CachedOnly,SnapshotMode::IdleOnly}){
   auto*a=captures->addAction(mode==SnapshotMode::CachedOnly?"Cached artwork only (no GPU capture)":"Automatic thumbnails (when outputs are idle)");
   a->setCheckable(true);a->setChecked(mode==snapshotMode);captureGroup->addAction(a);
   connect(a,&QAction::triggered,this,[this,mode]{cancelSnapshotWarmup();snapshotMode=mode;navigation.saveSnapshotMode(mode);request();});
  }
  auto*motion=menu.addMenu("Animations");auto*motionGroup=new QActionGroup(motion);
  for(int ms:{0,90,150}){auto*a=motion->addAction(ms==0?"Off":ms==90?"Fast":"Smooth");a->setCheckable(true);a->setChecked(ms==motionDuration);motionGroup->addAction(a);connect(a,&QAction::triggered,this,[this,ms]{setMotion(ms);});}
  menu.exec(anchor->mapToGlobal(QPoint(0,anchor->height())));
 }
 QSet<QString> artworkOverrides;
 bool editingAppearance=false;
 std::optional<ItemCopy> copied;
 QString copiedParent;int64_t copiedItem=0;
 bool sameCollection(const QString&expected)const{
  char*raw=obs_frontend_get_current_scene_collection();
  auto current=QString::fromUtf8(raw?raw:"");bfree(raw);
  return !stopping&&!expected.isEmpty()&&current==expected;
 }
 void changedScene(const QString&sceneKey){
  const auto root=sceneKey.section('/',0,0);
  thumbnails.remove(root);attempted.remove(root);
  obs_frontend_save();dirty=true;request();
 }
 void revealScene(const Node&n){
  if(!opened.contains(n.key)){opened.insert(n.key);saveOpened();}
  changedScene(n.key);
 }
 void addFileSource(const QString &path,const QString&expected,const QRect&anchor){
  if(editingAppearance||!sameCollection(expected))return;
  const QFileInfo file(path);
  if(!file.isFile()||!file.isReadable())return;
  QVector<unscene::FileSourceKind> choices;
  QStringList ids;
  for(const auto&kind:unscene::fileSourceKinds(path)){
   const char*id=obs_get_latest_input_type_id(kind.id.toUtf8().constData());
   if(!id||!*id||!obs_source_get_display_name(id))continue;
   if(obs_get_source_output_flags(id)&(OBS_SOURCE_DEPRECATED|OBS_SOURCE_CAP_DISABLED))continue;
   // Confirm the installed source still exposes the mapped file property.
   std::unique_ptr<obs_properties_t,decltype(&obs_properties_destroy)> props(obs_get_source_properties(id),obs_properties_destroy);
   auto*field=props?obs_properties_get(props.get(),kind.key.toUtf8().constData()):nullptr;
   if(!field||obs_property_get_type(field)!=OBS_PROPERTY_PATH||obs_property_path_type(field)!=OBS_PATH_FILE)continue;
   choices.append(kind);ids.append(QString::fromUtf8(id));
  }
  if(choices.isEmpty()){QMessageBox::information(this,"Add file as source","No supported installed OBS source type is mapped to this file. You can still browse and drag the file to another application.");return;}
  QScopedValueRollback<bool> guard(editingAppearance,true);
  QDialog dialog(this);dialog.setWindowTitle("Add file as source");dialog.setObjectName("unscene-add-file-dialog");
  auto *layout=new QVBoxLayout(&dialog);auto*label=new QLabel(file.fileName(),&dialog);label->setTextFormat(Qt::PlainText);label->setWordWrap(true);label->setToolTip(path);layout->addWidget(label);
  auto*form=new QFormLayout;auto*types=new QComboBox(&dialog);types->setObjectName("unscene-file-source-type");
  const unscene::PluginThemeIcons pluginIcons;
  auto*window=static_cast<QWidget*>(obs_frontend_get_main_window());
  for(int i=0;i<ids.size();++i){
   const auto&id=ids[i];const auto bytes=id.toUtf8();
   auto glyph=pluginIcons.source(choices[i].id,id);
   QIcon icon;if(glyph.valid())icon=glyph.itemIcon(types->palette(),QPalette::Text,QPalette::Active,types->devicePixelRatioF());
   Node sample;sample.iconType=obs_source_get_icon_type(bytes.constData());
   const auto flags=obs_get_source_output_flags(bytes.constData());sample.video=flags&OBS_SOURCE_VIDEO;sample.audio=flags&OBS_SOURCE_AUDIO;
   if(icon.isNull()&&window)icon=qvariant_cast<QIcon>(window->property(nativeIconProperty(sample)));
   if(icon.isNull())icon=QIcon(glyphPixmap(sourceGlyph(sample),types->palette().color(QPalette::Text),16,types->devicePixelRatioF()));
   types->addItem(icon,QString::fromUtf8(obs_source_get_display_name(bytes.constData())));
  }
  auto*dest=new QComboBox(&dialog);dest->setObjectName("unscene-file-destination");
  const auto preferred=editingSceneUid();
  obs_frontend_source_list list{};obs_frontend_get_scenes(&list);
  for(size_t i=0;i<list.sources.num;++i){auto*s=list.sources.array[i];dest->addItem(QString::fromUtf8(obs_source_get_name(s)),uuid(s));}
  obs_frontend_source_list_free(&list);
  if(dest->count()==0)return;
  int index=dest->findData(preferred);if(index>=0)dest->setCurrentIndex(index);
  auto*visible=new QCheckBox("Make source visible",&dialog);visible->setChecked(true);
  form->addRow("Source type",types);form->addRow("Destination scene",dest);form->addRow(visible);layout->addLayout(form);
  auto*buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);buttons->button(QDialogButtonBox::Ok)->setText("Add source");layout->addWidget(buttons);
  connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  placeSourceDialog(dialog,this,anchor);
  if(dialog.exec()!=QDialog::Accepted||!sameCollection(expected)||!QFileInfo(path).isFile()||!QFileInfo(path).isReadable())return;
  const auto targetId=dest->currentData().toString();
  auto target=source(targetId);auto*scene=target&&!obs_source_removed(target.get())?obs_scene_from_source(target.get()):nullptr;if(!scene)return;
  const int which=types->currentIndex();if(which<0||which>=choices.size())return;
  const auto&kind=choices[which];const auto id=ids[which];
  QString base=file.completeBaseName();if(base.isEmpty())base=file.fileName();QString name=base;
  for(int i=2;;++i){Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);if(!used)break;name=base+" "+QString::number(i);}
  Data settings(obs_data_create(),obs_data_release);
  obs_data_set_string(settings.get(),kind.key.toUtf8().constData(),file.absoluteFilePath().toUtf8().constData());
  if(!kind.enable.isEmpty())obs_data_set_bool(settings.get(),kind.enable.toUtf8().constData(),true);
  Source input(obs_source_create(id.toUtf8().constData(),name.toUtf8().constData(),settings.get(),nullptr),obs_source_release);
  auto*item=input?obs_scene_add(scene,input.get()):nullptr;
  if(!item){QMessageBox::warning(this,"Unscene","Could not add the selected file as a source.");return;}
  obs_sceneitem_set_visible(item,visible->isChecked());changedScene(targetId);
 }
 void addSource(const Node&n,const QString&expected,const QRect&anchor){
  if(editingAppearance||!n.scene||!sameCollection(expected))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  QVector<SourceChoice> existing,types;
  obs_enum_sources([](void*opaque,obs_source_t*s){
   auto&list=*static_cast<QVector<SourceChoice>*>(opaque);
   if(obs_source_get_type(s)!=OBS_SOURCE_TYPE_INPUT||obs_source_removed(s)||obs_source_is_group(s)||obs_source_is_scene(s))return true;
   auto name=QString::fromUtf8(obs_source_get_name(s));auto id=uuid(s);
   if(!name.isEmpty()&&!id.isEmpty())list.append({id,name,false,{},QString::fromUtf8(obs_source_get_unversioned_id(s))});
   return true;
  },&existing);
  QSet<QString> seen;
  const char*id=nullptr,*base=nullptr;
  for(size_t i=0;obs_enum_input_types2(i,&id,&base);++i){
   if(!id||!base||!strcmp(base,"scene")||!strcmp(base,"group"))continue;
   auto flags=obs_get_source_output_flags(id);
   if(flags&(OBS_SOURCE_DEPRECATED|OBS_SOURCE_CAP_DISABLED))continue;
   if(seen.contains(QString::fromUtf8(base)))continue;
   auto label=QString::fromUtf8(obs_source_get_display_name(id));
   if(label.isEmpty())continue;
   seen.insert(QString::fromUtf8(base));types.append({QString::fromUtf8(id),label,true,{},QString::fromUtf8(base)});
  }
  const unscene::PluginThemeIcons pluginIcons;
  auto decorate=[this,&pluginIcons](SourceChoice&choice,int kind,uint32_t flags,const QString &registeredType){
   auto glyph=pluginIcons.source(choice.type,registeredType);
   if(glyph.valid())choice.icon=glyph.itemIcon(palette(),QPalette::Text,QPalette::Active,devicePixelRatioF());
   Node sample;sample.iconType=kind;sample.video=flags&OBS_SOURCE_VIDEO;sample.audio=flags&OBS_SOURCE_AUDIO;
   auto*window=static_cast<QWidget*>(obs_frontend_get_main_window());
   if(window&&choice.icon.isNull())choice.icon=qvariant_cast<QIcon>(window->property(nativeIconProperty(sample)));
   if(choice.icon.isNull())choice.icon=QIcon(glyphPixmap(sourceGlyph(sample),palette().color(QPalette::WindowText),18,devicePixelRatioF()));
   if(!choice.create){
    const auto cached=thumbnails.lookup(choice.id);
    if(!cached.isNull())choice.icon=QIcon(cached);
    const auto appearance=appearances.load(choice.id);
    const auto art=appearancePixmap(appearance,palette(),QSize(36,36));
    if(!art.isNull()){choice.icon=QIcon(art);choice.customArtwork=true;}
   }
  };
  for(auto&t:types)decorate(t,obs_source_get_icon_type(t.id.toUtf8().constData()),obs_get_source_output_flags(t.id.toUtf8().constData()),t.id);
  SourcePicker picker(n.title,std::move(existing),std::move(types),this,anchor);
  picker.setExistingArtworkProvider([this,&decorate,expected](SourceChoice&choice){
   if(!sameCollection(expected))return;
   auto s=source(choice.id);
   if(s&&!obs_source_removed(s.get()))decorate(choice,obs_source_get_icon_type(obs_source_get_id(s.get())),obs_source_get_output_flags(s.get()),QString::fromUtf8(obs_source_get_id(s.get())));
  });
  picker.setThumbnailProvider([this](QWidget*w,const QStringList&ids){return pickerSnapshots(w,ids);});
  if(picker.exec()!=QDialog::Accepted||!sameCollection(expected))return;
  const auto choices=picker.choices();if(choices.isEmpty())return;
  const auto choice=choices.first();const bool visible=picker.initialVisibility();
  QString name;
  if(choice.create){
   name=choice.label;
   for(int i=2;;++i){Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);if(!used)break;name=choice.label+" "+QString::number(i);}
   QInputDialog naming(this);naming.setWindowTitle("New source");naming.setLabelText("Source name");naming.setTextValue(name);
   placeSourceDialog(naming,this,anchor);
   if(naming.exec()!=QDialog::Accepted||!sameCollection(expected))return;
   name=naming.textValue().trimmed();if(name.isEmpty())return;
   Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);
   if(used){QMessageBox::warning(this,"Unscene","That source name is already in use.");return;}
  }
  auto target=source(n.uid);auto*scene=target&&!obs_source_removed(target.get())?obs_scene_from_source(target.get()):nullptr;
  if(!scene||!sameCollection(expected))return;
  // Resolve every UUID before mutating the destination; no partial batch
  // if a selected source disappeared while the picker was open.
  std::vector<Source> inputs;
  for(const auto&selected:choices){
   Source input(selected.create?obs_source_create(selected.id.toUtf8().constData(),name.toUtf8().constData(),nullptr,nullptr):obs_get_source_by_uuid(selected.id.toUtf8().constData()),obs_source_release);
   if(!input||obs_source_removed(input.get())||obs_source_get_type(input.get())!=OBS_SOURCE_TYPE_INPUT||obs_source_is_group(input.get())||obs_source_is_scene(input.get())){
    QMessageBox::warning(this,"Unscene","A selected source is no longer available.");return;
   }
   inputs.push_back(std::move(input));
  }
  QVector<obs_sceneitem_t*> added;
  for(const auto&input:inputs){
   auto*item=obs_scene_add(scene,input.get());
   if(!item){
    for(auto*created:added)obs_sceneitem_remove(created);
    QMessageBox::warning(this,"Unscene","Could not add the selected sources to this scene.");return;
   }
   obs_sceneitem_set_visible(item,visible);added.append(item);
  }
  revealScene(n);
  if(choice.create&&obs_source_configurable(inputs.front().get()))obs_frontend_open_source_properties(inputs.front().get());
 }
 bool canPaste(bool duplicate){
  if(!copied)return false;
  auto s=source(copied->uid);
  return s&&!obs_source_removed(s.get())&&(!duplicate||!(obs_source_get_output_flags(s.get())&OBS_SOURCE_DO_NOT_DUPLICATE));
 }
 void pasteSource(const Node&n,bool duplicate){
  if(stopping||!n.scene||!sameCollection(collection)||!canPaste(duplicate))return;
  auto target=source(n.uid);auto*scene=target?obs_scene_from_source(target.get()):nullptr;
  auto input=source(copied->uid);if(!scene||!input)return;
  if(duplicate){
   const auto base=QString::fromUtf8(obs_source_get_name(input.get()))+" copy";
   QString name=base;
   for(int i=2;;++i){Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);if(!used)break;name=base+" "+QString::number(i);}
   Source dup(obs_source_duplicate(input.get(),name.toUtf8().constData(),false),obs_source_release);
   if(!dup||dup.get()==input.get()){QMessageBox::warning(this,"Unscene","This source cannot be duplicated independently.");return;}
   input=std::move(dup);
  }
  const auto before=currentOrder(scene);
  auto*item=copied->paste(scene,input.get());
  if(!item){QMessageBox::warning(this,"Unscene","Could not paste the source into this scene.");return;}
  if(!duplicate){
   const auto snapshot=saveReferencePlacement(item);
   const auto id=obs_sceneitem_get_id(item);
   const auto after=currentOrder(scene);
   registerPlacementHistory("paste reference "+QString::fromUtf8(obs_source_get_name(input.get())),collection,n.uid,copied->uid,id,{copiedParent,copiedItem},snapshot,before,after,obs_sceneitem_get_order_position(item),false);
  }
  revealScene(n);
 }
 bool canPasteLinkedVideo(){
  if(!copied)return false;
  auto input=source(copied->uid);return unscene::canLinkVideo(input.get());
 }
 void pasteLinkedVideo(const Node &n,const QString &expected){
  if(stopping||!n.scene||!sameCollection(expected)||!canPasteLinkedVideo())return;
  auto target=source(n.uid);auto *scene=target?obs_scene_from_source(target.get()):nullptr;
  auto input=source(copied->uid);if(!scene||!input)return;
  const auto base=QString::fromUtf8(obs_source_get_name(input.get()))+" linked video";
  auto name=base;
  for(int i=2;;++i){Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);if(!used)break;name=base+" "+QString::number(i);}
  obs_source_t *createdTap=nullptr;
  Source link(unscene::createLinkedVideo(input.get(),name.toUtf8().constData(),&createdTap),obs_source_release);
  Source tap(createdTap,obs_source_release);
  if(!link||!copied->paste(scene,link.get())){
   if(tap)obs_source_filter_remove(input.get(),tap.get());
   QMessageBox::warning(this,"Unscene","Could not create the linked video source.");return;
  }
  revealScene(n);
 }
 void transferSource(const Node&n,const QString&expected,bool file,bool importing){
  if(stopping||editingAppearance||!sameCollection(expected))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  if(!importing){
   QByteArray bytes;bool transitions=false;
   withItem(n.parent,n.id,n.uid,[&](auto*i){
    auto item=ItemCopy::capture(i);if(!item)return;
    transitions=obs_sceneitem_get_transition(i,true)||obs_sceneitem_get_transition(i,false);
    if(!transitions)bytes=encodePortableSource(savePortableSource(obs_sceneitem_get_source(i)),*item);
   });
   if(!decodePortableSource(bytes)){QMessageBox::warning(this,"Unscene",transitions?"Show/hide transition transfers are not supported yet.":"This source could not be serialized.");return;}
   if(QMessageBox::question(this,"Share source settings","Source settings may contain private paths, URLs or credentials. Only share with trusted recipients. Continue?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
   if(!file){QGuiApplication::clipboard()->setText(QString::fromUtf8(bytes));return;}
   auto path=QFileDialog::getSaveFileName(this,"Export source","source.json","JSON files (*.json)");
   if(path.isEmpty())return;QSaveFile out(path);
   if(!out.open(QIODevice::WriteOnly)||out.write(bytes)!=bytes.size()||!out.commit())QMessageBox::warning(this,"Unscene","Could not export source.");
   return;
  }
  if(!n.scene)return;
  QByteArray bytes;
  if(!file)bytes=QGuiApplication::clipboard()->text().toUtf8();
  else{
   auto path=QFileDialog::getOpenFileName(this,"Import source",QString(),"JSON files (*.json)");if(path.isEmpty())return;
   QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.size()>PortableFilterMaxBytes){QMessageBox::warning(this,"Unscene","Could not read source file or it exceeds 8 MiB.");return;}
   bytes=f.read(PortableFilterMaxBytes+1);
  }
  auto payload=decodePortableSource(bytes);
  if(!payload){QMessageBox::warning(this,"Unscene","Invalid or unsupported source JSON. Nested scenes, groups and show/hide transitions are not supported yet.");return;}
  auto error=portableSourceError(payload->source);
  if(!error.isEmpty()){QMessageBox::warning(this,"Unscene",error);return;}
  auto base=payload->source["name"].toString().trimmed(),name=base;
  for(int i=2;;++i){Source used(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);if(!used)break;name=base+" "+QString::number(i);}
  QMessageBox confirm(QMessageBox::Question,"Import source","Create a new independent source? Only import settings you trust.",QMessageBox::Yes|QMessageBox::Cancel,this);
  confirm.setTextFormat(Qt::PlainText);confirm.setInformativeText(QString("%1 → %2 (%3 filter(s)). External files are not included; hotkey bindings are not copied.").arg(name,n.title).arg(payload->source["filters"].toArray().size()));confirm.setDefaultButton(QMessageBox::Cancel);
  if(confirm.exec()!=QMessageBox::Yes||!sameCollection(expected))return;
  auto parent=source(n.uid);auto*scene=parent?obs_scene_from_source(parent.get()):nullptr;
  Source collision(obs_get_source_by_name(name.toUtf8().constData()),obs_source_release);
  if(!scene||collision){QMessageBox::warning(this,"Unscene","Destination or source name changed; retry import.");return;}
  auto prepared=preparePortableSource(payload->source,name);
  auto input=loadPortableSource(prepared);
  if(!input){QMessageBox::warning(this,"Unscene","Could not load the source and its filters.");return;}
  auto*i=payload->item.paste(scene,input.get());
  if(!i){QMessageBox::warning(this,"Unscene","Could not insert source.");return;}
  auto actual=ItemCopy::capture(i);
  if(actual){
   auto snapshot=encodePortableSource(savePortableSource(input.get()),*actual);
   if(decodePortableSource(snapshot)){
    QJsonObject undo{{"collection",expected},{"parent",n.uid},{"item",QString::number(obs_sceneitem_get_id(i))},{"payload",QString::fromUtf8(snapshot)},{"remove",true}};
    auto redo=undo;redo["remove"]=false;
    auto a=QJsonDocument(undo).toJson(QJsonDocument::Compact),b=QJsonDocument(redo).toJson(QJsonDocument::Compact);
    auto title=("Unscene: import "+name).toUtf8();
    obs_frontend_add_undo_redo_action(title.constData(),restorePortableItem,restorePortableItem,a.constData(),b.constData(),false);
   }
  }
  revealScene(n);
 }
 void portableMenu(QMenu&menu,const Node&n,const QString&expected,bool importing){
  auto*sub=menu.addMenu("Portable source");
  for(bool file:{false,true}){
   auto*a=sub->addAction(importing?(file?"Import JSON…":"Paste from clipboard…"):(file?"Export JSON…":"Copy to clipboard…"));
   connect(a,&QAction::triggered,this,[this,n,expected,file,importing]{QTimer::singleShot(0,this,[this,n,expected,file,importing]{transferSource(n,expected,file,importing);});});
  }
 }
 void removeItem(const Node&n,const QString&expected){
  if(n.scene||n.group||n.folder||editingAppearance||!sameCollection(expected))return;
  if(!inspectorSource(n,expected))return;
  PlacementAnchor anchor;
  QJsonObject snapshot;
  QStringList before;
  int position=-1;
  withItem(n.parent,n.id,n.uid,[&](auto*i){
   auto parent=source(n.parent);
   auto*scene=parent?obs_scene_from_source(parent.get()):nullptr;
   if(!scene||obs_sceneitem_get_transition(i,true)||obs_sceneitem_get_transition(i,false))return;
   anchor=findPlacementAnchor(n.parent,n.id,n.uid);
   if(anchor.id<=0)return;
   snapshot=saveReferencePlacement(i);before=currentOrder(scene);
   position=obs_sceneitem_get_order_position(i);
  });
  const bool undoable=anchor.id>0&&!snapshot.isEmpty()&&position>=0&&position<before.size()&&before.value(before.size()-1-position)==nodeOrderKey(n);
  QScopedValueRollback<bool> guard(editingAppearance,true);
  QMessageBox question(QMessageBox::Question,"Remove source",undoable?
   "Remove this placement? The shared source remains in use. OBS Undo can restore the placement while the other reference remains available.":
   "Remove this source instance from its scene? Other instances, if any, will remain. OBS Undo is not available for this removal.",QMessageBox::Yes|QMessageBox::Cancel,this);
  question.setInformativeText(n.title);question.setTextFormat(Qt::PlainText);question.setDefaultButton(QMessageBox::Cancel);
  if(question.exec()!=QMessageBox::Yes||!sameCollection(expected))return;
  bool changed=false;
  itemAction(n,[&](auto*i){
   if(undoable){
    auto*scene=obs_sceneitem_get_scene(i);
    if(!withItem(anchor.parent,anchor.id,n.uid,[](auto*){})||currentOrder(scene)!=before||saveReferencePlacement(i)!=snapshot)return;
    obs_sceneitem_remove(i);
    registerPlacementHistory("remove placement "+n.title,expected,n.parent,n.uid,n.id,anchor,snapshot,currentOrder(scene),before,position,true);
   }else obs_sceneitem_remove(i);
   changed=true;changedScene(n.key);
  });
  if(!changed)QMessageBox::warning(this,"Unscene","The placement or its recovery conditions changed. Removal was not applied; retry.");
 }
 void renameSource(const Node&n,const QString&expected){
  if(editingAppearance||stopping||!sameCollection(expected))return;
  auto s=source(n.uid);if(!s||obs_source_removed(s.get()))return;
  const auto before=QString::fromUtf8(obs_source_get_name(s.get()));
  // Do not retain a source reference through a nested dialog event loop.
  s.reset();
  QScopedValueRollback<bool> guard(editingAppearance,true);
  bool ok=false;auto name=QInputDialog::getText(this,"Rename source","Name (applies to every instance)",QLineEdit::Normal,before,&ok).trimmed();
  if(!ok||name.isEmpty()||name==before||!sameCollection(expected))return;
  if(!renameExactSource(expected,n.uid,before,name)){
   QMessageBox::warning(this,"Unscene","Source or name availability changed. Rename was not applied; retry.");return;
  }
  auto a=sourceRenameData(expected,n.uid,name,before),b=sourceRenameData(expected,n.uid,before,name);
  auto title=("Unscene: rename "+before).toUtf8();
  obs_frontend_add_undo_redo_action(title.constData(),restoreSourceName,restoreSourceName,a.constData(),b.constData(),false);
  dirty=true;request();
 }
 QString editingSceneUid()const{
  Source editing(obs_frontend_preview_program_mode_active()?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene(),obs_source_release);
  return uuid(editing.get());
 }
 static void nativeRows(obs_scene_t*scene,QVector<NativeRow>&out,int depth=0){
  if(!scene||depth>24)return;
  struct Ctx{QVector<NativeRow>*out;int depth;};
  Ctx ctx{&out,depth};
  obs_scene_enum_items(scene,[](obs_scene_t*parent,obs_sceneitem_t*i,void*opaque){
   auto&ctx=*static_cast<Ctx*>(opaque);
   auto*s=obs_sceneitem_get_source(i);if(!s||obs_source_removed(s))return true;
   if(obs_sceneitem_is_group(i)){
    auto*data=obs_sceneitem_get_private_settings(i);
    bool collapsed=data&&obs_data_get_bool(data,"collapsed");if(data)obs_data_release(data);
    if(!collapsed)nativeRows(obs_sceneitem_group_get_scene(i),*ctx.out,ctx.depth+1);
   }
   ctx.out->prepend({uuid(obs_scene_get_source(parent)),obs_sceneitem_get_id(i),uuid(s),QString::fromUtf8(obs_source_get_name(s))});
   return true;
  },&ctx);
 }
 // Read native placement selection from the editing scene, independent of
 // native dock visibility and Unscene's own expanded/filter state.
 static void selectedPlacements(obs_scene_t *scene,const QString &path,QStringList &keys,int depth=0){
  if(!scene||depth>=maxDepth)return;
  struct Context{const QString &path;QStringList &keys;int depth;};
  Context context{path,keys,depth};
  obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t *item,void *opaque){
   auto &c=*static_cast<Context*>(opaque);
   auto *s=obs_sceneitem_get_source(item);if(!s||obs_source_removed(s))return true;
   const QString key=c.path+"/"+QString::number(obs_sceneitem_get_id(item))+":"+uuid(s);
   if(obs_sceneitem_selected(item))c.keys.append(key);
   if(obs_sceneitem_is_group(item))selectedPlacements(obs_sceneitem_group_get_scene(item),key,c.keys,c.depth+1);
   return true;
  },&context);
 }
 QString followNativeSelection(obs_source_t *editing){
  const QString root=uuid(editing);QStringList order;
  if(editing)selectedPlacements(obs_scene_from_source(editing),root,order);
  const QSet<QString> next(order.begin(),order.end());
  if(root==nativeSelectionRoot&&next==nativeSelection)return {};
  const bool changedRoot=root!=nativeSelectionRoot;
  const auto old=nativeSelection;
  const auto previousPrimary=selected;
  nativeSelectionRoot=root;nativeSelection=next;dirty=true;
  if(next.isEmpty()){
   if(changedRoot||old.contains(selected))selected.clear();
   return {};
  }
  // Keep one primary row for expanded controls/inspector; highlight all
  // selected native placements. Prefer a newly selected item on Ctrl-click.
  QString primary;
  for(const auto &key:order)if(!old.contains(key))primary=key;
  if(primary.isEmpty())primary=next.contains(selected)?selected:order.last();
  if(!searching()&&primary!=previousPrimary){
   selectTab(folders.rootForScene(root));
   for(auto folder=folders.parentOfScene(root);!folder.isEmpty();folder=folders.parentOfFolder(folder))opened.insert(folder);
   for(auto branch:order)
    while(branch.contains('/')){branch=branch.left(branch.lastIndexOf('/'));opened.insert(branch);}
  }
  selected=primary;
  return primary!=previousPrimary?primary:QString{};
 }
 static bool selectOnePreviewItem(obs_scene_t*,obs_sceneitem_t*item,void*target){
  if(obs_sceneitem_is_group(item))obs_sceneitem_group_enum_items(item,selectOnePreviewItem,target);
  obs_sceneitem_select(item,item==target);return true;
 }
 // Resolve the entire placement from the editing scene. Never select an
 // inactive scene, or an identically named/shared source in another placement.
 bool selectPreviewItem(const Node&n,bool select){
  if(stopping||n.scene||n.folder||!sameCollection(collection))return false;
  const auto root=n.key.section('/',0,0);
  if(root!=editingSceneUid())return false;
  auto owner=source(root);auto*scene=owner?obs_scene_from_source(owner.get()):nullptr;
  auto*parent=scene;obs_sceneitem_t*target=nullptr;
  const auto parts=n.key.split('/');
  if(parts.size()<2||parts.size()>maxDepth+1)return false;
  for(int j=1;j<parts.size();++j){
   bool ok=false;const auto id=parts[j].section(':',0,0).toLongLong(&ok);
   target=ok&&parent?obs_scene_find_sceneitem_by_id(parent,id):nullptr;
   if(!target||uuid(obs_sceneitem_get_source(target))!=parts[j].section(':',1))return false;
   if(j+1<parts.size())parent=obs_sceneitem_is_group(target)?obs_sceneitem_group_get_scene(target):nullptr;
  }
  if(!target||obs_sceneitem_get_id(target)!=n.id||uuid(obs_scene_get_source(parent))!=n.parent||uuid(obs_sceneitem_get_source(target))!=n.uid)return false;
  if(!select)obs_sceneitem_select(target,false);
  else obs_scene_enum_items(scene,selectOnePreviewItem,target);
  // A local click has already established its own primary row and disclosure
  // state. Record the native result now, so polling cannot replay the click as
  // an incoming selection and scroll/reopen a row during its animation.
  QStringList keys;selectedPlacements(scene,root,keys);
  nativeSelectionRoot=root;nativeSelection=QSet<QString>(keys.begin(),keys.end());
  return true;

 }
 void clearPreviewHover(const QString&key={}){
  if(!key.isEmpty()&&key!=nativeHoverKey)return;
  auto row=nativeHoverRow;nativeHoverRow.clear();nativeHoverKey.clear();
  if(row){QEvent leave(QEvent::Leave);QCoreApplication::sendEvent(row,&leave);}
 }
 void hoverPreviewItem(const Node&n,bool entered){
  if(!entered){clearPreviewHover(n.key);return;}
  clearPreviewHover();
  if(stopping||n.scene||n.folder||!n.video||!n.visible||!sameCollection(collection)||n.key.section('/',0,0)!=editingSceneUid())return;
  auto*window=static_cast<QWidget*>(obs_frontend_get_main_window());
  auto*view=window?window->findChild<QListView*>("sources"):nullptr;
  if(!view||!view->model())return;
  auto root=source(n.key.section('/',0,0));
  QVector<NativeRow> native;nativeRows(root?obs_scene_from_source(root.get()):nullptr,native);
  const int index=nativeRowIndex(native,view->model(),n.parent,n.id,n.uid);
  if(index<0)return;
  auto*row=view->indexWidget(view->model()->index(index,0));
  // Reuse OBS's native SourceTreeItem hover behavior, not its private
  // preview data structures. Unknown widget implementations safely opt out.
  if(!row||!row->inherits("SourceTreeItem"))return;
  nativeHoverRow=row;nativeHoverKey=n.key;
  const QPointF local(row->rect().center()),global(row->mapToGlobal(local.toPoint()));
  QEnterEvent enter(local,global,global);QCoreApplication::sendEvent(row,&enter);
 }
 bool nativeContext(const Node&n){
  if(editingAppearance||stopping||!sameCollection(collection))return false;
  const auto root=n.key.section('/',0,0);
  auto*window=static_cast<QWidget*>(obs_frontend_get_main_window());
  if(!window)return false;
  auto*scenes=window->findChild<QListWidget*>("scenes");
  if(!scenes||!scenes->currentItem())return false;
  Source nativeCurrent(obs_get_source_by_name(scenes->currentItem()->text().toUtf8().constData()),obs_source_release);
  if(!canUseNativeMenu(root,editingSceneUid(),uuid(nativeCurrent.get())))return false;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  if(n.scene){
   if(window->metaObject()->indexOfMethod("on_scenes_customContextMenuRequested(QPoint)")<0)return false;
   auto*item=scenes->currentItem();
   if(scenes->selectedItems().size()!=1||!item->isSelected())return false;
   scenes->scrollToItem(item);
   const auto pos=scenes->visualItemRect(item).center();
   if(scenes->itemAt(pos)!=item)return false;
   return QMetaObject::invokeMethod(window,"on_scenes_customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,pos));
  }
  auto*view=window->findChild<QListView*>("sources");
  if(!view||!view->model()||!view->selectionModel()||window->metaObject()->indexOfMethod("on_sources_customContextMenuRequested(QPoint)")<0)return false;
  auto s=source(root);auto*scene=s?obs_scene_from_source(s.get()):nullptr;
  QVector<NativeRow> native;nativeRows(scene,native);
  const int row=nativeRowIndex(native,view->model(),n.parent,n.id,n.uid);
  if(row<0)return false;
  auto idx=view->model()->index(row,0);
  view->scrollTo(idx);
  const auto pos=view->visualRect(idx).center();
  if(view->indexAt(pos)!=idx)return false;
  auto parent=source(n.parent);auto*owner=parent?obs_scene_from_source(parent.get()):nullptr;
  if(!owner&&parent)owner=obs_group_from_source(parent.get());
  auto*i=owner?obs_scene_find_sceneitem_by_id(owner,n.id):nullptr;
  if(!i||uuid(obs_sceneitem_get_source(i))!=n.uid)return false;
  view->selectionModel()->setCurrentIndex(idx,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
  if(!obs_sceneitem_selected(i)||view->selectionModel()->selectedRows().size()!=1||view->currentIndex()!=idx)return false;
  // OBS's native menu actions use the current selection. Never open them
  // against an inactive scene or a model whose identity could not be proven.
  return QMetaObject::invokeMethod(window,"on_sources_customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,pos));
 }
 void queueNativeContext(const Node&n){
  const auto pos=QCursor::pos();const auto expected=collection;
  QTimer::singleShot(0,this,[this,n,pos,expected]{
   if(!sameCollection(expected))return;
   if(!nativeContext(n))contextMenu(n,pos,true);
   dirty=true;request();
  });
 }
 struct TransitionChoice{QString label,id;};
 std::optional<SceneOverride> transitionDialog(const QString&title,const QString&note,const QVector<TransitionChoice>&choices,const SceneOverride&current,const QString&noneLabel){
  QDialog dialog(this);dialog.setWindowTitle(title);auto*layout=new QVBoxLayout(&dialog);
  auto*description=new QLabel(note,&dialog);description->setWordWrap(true);layout->addWidget(description);
  auto*form=new QFormLayout;auto*type=new QComboBox(&dialog);type->addItem(noneLabel,QString());
  for(const auto&c:choices)type->addItem(c.label,c.id);
  int index=type->findData(current.name);if(index<0&&!current.name.isEmpty()){type->addItem(current.name+" (unavailable)",current.name);index=type->count()-1;}
  type->setCurrentIndex(qMax(0,index));auto*duration=new QSpinBox(&dialog);duration->setRange(50,20000);duration->setSuffix(" ms");duration->setSingleStep(50);duration->setValue(transitionDuration(current.duration,300));
  duration->setEnabled(type->currentIndex()>0);connect(type,qOverload<int>(&QComboBox::currentIndexChanged),duration,[duration](int i){duration->setEnabled(i>0);});
  form->addRow("Transition",type);form->addRow("Duration",duration);layout->addLayout(form);
  auto*buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);
  if(dialog.exec()!=QDialog::Accepted)return {};
  return SceneOverride{type->currentData().toString(),duration->value()};
 }
 QVector<TransitionChoice> sceneTransitions(){
  QVector<TransitionChoice> choices;obs_frontend_source_list list={};obs_frontend_get_transitions(&list);
  for(size_t i=0;i<list.sources.num;i++){auto name=QString::fromUtf8(obs_source_get_name(list.sources.array[i]));choices.append({name,name});}
  obs_frontend_source_list_free(&list);return choices;
 }
 void editSceneTransition(const Node&n,const QString&expected,bool outgoing){
  if(!sameCollection(expected))return;
  auto scene=source(n.uid);if(!scene||!obs_scene_from_source(scene.get()))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  auto old=readSceneOverride(scene.get(),outgoing);auto choices=sceneTransitions();
  auto next=transitionDialog(outgoing?"Scene out transition":"Scene in transition",
   outgoing?"Unscene activation only (normal mode). Used when the destination has no native override. Studio Mode and other OBS controls are unchanged.":"Native OBS transition override when entering this scene.",choices,old,"Use default");
  if(!next||!sameCollection(expected)||obs_source_removed(scene.get()))return;
  if(!next->name.isEmpty()&&std::none_of(choices.begin(),choices.end(),[&](const auto&c){return c.id==next->name;}))return;
  Data d(obs_source_get_private_settings(scene.get()),obs_data_release);
  obs_data_set_string(d.get(),outgoing?"unscene_out_transition":"transition",next->name.toUtf8().constData());
  obs_data_set_int(d.get(),outgoing?"unscene_out_duration":"transition_duration",next->duration);
  changedScene(n.key);
 }
 void activateScene(const Node&n){
  if(!sameCollection(collection))return;
  auto dest=source(n.uid);if(!dest||!obs_scene_from_source(dest.get()))return;
  if(obs_frontend_preview_program_mode_active()){obs_frontend_set_current_preview_scene(dest.get());request();return;}
  Source live(obs_frontend_get_current_scene(),obs_source_release);
  if(!live||live.get()==dest.get())return;
  auto incoming=readSceneOverride(dest.get(),false),outgoing=readSceneOverride(live.get(),true);
  auto choice=chooseSceneOverride(incoming,outgoing);
  auto available=sceneTransitions();
  if(incoming.name.isEmpty()&&!choice.name.isEmpty()&&std::any_of(available.begin(),available.end(),[&](const auto&c){return c.id==choice.name;})){
   // OBS consumes the native destination override synchronously on the GUI thread.
   // Restore exact user-value presence immediately, and persist the restored settings.
   Data d(obs_source_get_private_settings(dest.get()),obs_data_release);
   bool hadName=obs_data_has_user_value(d.get(),"transition"),hadDuration=obs_data_has_user_value(d.get(),"transition_duration");
   auto name=QByteArray(obs_data_get_string(d.get(),"transition"));auto duration=obs_data_get_int(d.get(),"transition_duration");
   obs_data_set_string(d.get(),"transition",choice.name.toUtf8().constData());obs_data_set_int(d.get(),"transition_duration",choice.duration);
   obs_frontend_set_current_scene(dest.get());
   if(hadName)obs_data_set_string(d.get(),"transition",name.constData());else obs_data_unset_user_value(d.get(),"transition");
   if(hadDuration)obs_data_set_int(d.get(),"transition_duration",duration);else obs_data_unset_user_value(d.get(),"transition_duration");
   obs_frontend_save();
  }else obs_frontend_set_current_scene(dest.get());
  request();
 }
 void editItemTransition(const Node&n,const QString&expected,bool show){
  if(!sameCollection(expected))return;
  SceneOverride current;QByteArray before;
  if(!withItem(n.parent,n.id,n.uid,[&](auto*i){
   auto*t=obs_sceneitem_get_transition(i,show);if(t)current.name=QString::fromUtf8(obs_source_get_id(t));
   current.duration=transitionDuration(int(obs_sceneitem_get_transition_duration(i,show)),obs_frontend_get_transition_duration());before=itemTransitionJson(i,show);
  }))return;
  QScopedValueRollback<bool> guard(editingAppearance,true);
  QVector<TransitionChoice> choices;const char*id=nullptr;
  for(size_t i=0;obs_enum_transition_types(i,&id);++i){auto name=obs_source_get_display_name(id);if(name&&*name)choices.append({QString::fromUtf8(name),QString::fromUtf8(id)});}
  auto next=transitionDialog(show?"Source in transition":"Source out transition","Applied when this source instance becomes visible or hidden.",choices,current,"None");
  if(!next||!sameCollection(expected))return;
  if(!next->name.isEmpty()&&std::none_of(choices.begin(),choices.end(),[&](const auto&c){return c.id==next->name;}))return;
  withItem(n.parent,n.id,n.uid,[&](auto*i){
   if(itemTransitionJson(i,show)!=before)return;
   auto*t=obs_sceneitem_get_transition(i,show);
   if(next->name.isEmpty())obs_sceneitem_set_transition(i,show,nullptr);
   else if(!t||next->name!=QString::fromUtf8(obs_source_get_id(t))){
    Source created(obs_source_create_private(next->name.toUtf8().constData(),(n.title+(show?" In":" Out")).toUtf8().constData(),nullptr),obs_source_release);
    if(!created)return;obs_sceneitem_set_transition(i,show,created.get());
   }
   obs_sceneitem_set_transition_duration(i,show,next->name.isEmpty()?0:next->duration);
   auto after=itemTransitionJson(i,show);if(before!=after){
    auto payload=[&](const QByteArray&from,const QByteArray&to){return QJsonDocument(QJsonObject{{"collection",expected},{"parent",n.parent},{"source",n.uid},{"item",QString::number(n.id)},{"show",show},{"expected",QString::fromUtf8(from)},{"next",QString::fromUtf8(to)}}).toJson(QJsonDocument::Compact);};
    auto undo=payload(after,before),redo=payload(before,after),label=(QString("Unscene: ")+(show?"show":"hide")+" transition "+n.title).toUtf8();
    obs_frontend_add_undo_redo_action(label.constData(),restoreItemTransition,restoreItemTransition,undo.constData(),redo.constData(),false);changedScene(n.key);
   }
  });
 }
 void itemTransitionProperties(const Node&n,const QString&expected,bool show){
  if(!sameCollection(expected))return;
  Source transition(nullptr,obs_source_release);
  withItem(n.parent,n.id,n.uid,[&](auto*i){transition.reset(obs_source_get_ref(obs_sceneitem_get_transition(i,show)));});
  if(transition&&obs_source_configurable(transition.get()))obs_frontend_open_source_properties(transition.get());
 }
 void queueTransition(const Node&n,bool show){
  auto expected=collection;QTimer::singleShot(0,this,[this,n,expected,show]{
   if(n.scene)editSceneTransition(n,expected,!show);else editItemTransition(n,expected,show);
  });
 }
 void queueBlend(const Node&n){
  auto expected=collection;auto pos=QCursor::pos();
  QTimer::singleShot(0,this,[this,n,expected,pos]{
   if(!sameCollection(expected))return;QMenu root(this);
   if(!withItem(n.parent,n.id,n.uid,[&](auto*i){choiceMenu(&root,"Blending mode",blendChoices(),obs_sceneitem_get_blending_mode(i),[this,n,expected](int v){changeItemState(n,expected,"blend",v);});choiceMenu(&root,"Blending method",blendMethodChoices(),obs_sceneitem_get_blending_method(i),[this,n,expected](int v){changeItemState(n,expected,"blend-method",v);});}))return;
   root.exec(pos);
  });
 }
 void openTargetFilters(const Node&n,const QString&expected){
  if(!sameCollection(expected))return;
  auto s=source(n.uid);if(s&&!obs_source_removed(s.get()))obs_frontend_open_source_filters(s.get());
 }
 void projectorMenu(QMenu *menu,const Node&n,const QString&expected){
  auto src=source(n.uid);if(!src||obs_source_removed(src.get())||!(obs_source_get_output_flags(src.get())&OBS_SOURCE_VIDEO))return;
  // Resolve UUID and collection on invocation, not when the menu is built.
  auto open=[this,n,expected](int monitor,std::optional<ProjectorSize> preset){
   if(!sameCollection(expected))return;
   auto s=source(n.uid);if(!s||obs_source_removed(s.get())||!(obs_source_get_output_flags(s.get())&OBS_SOURCE_VIDEO))return;
   QByteArray geometry;
   if(preset){
    auto*display=screen();if(!display)display=QGuiApplication::primaryScreen();if(!display)return;
    const auto w=obs_source_get_width(s.get()),h=obs_source_get_height(s.get());
    const QSize dimensions(w>0&&w<=INT_MAX?int(w):0,h>0&&h<=INT_MAX?int(h):0);
    geometry=projectorGeometry(projectorWindowRect(dimensions,display->availableGeometry(),*preset));
   }
   obs_frontend_open_projector(n.scene?"Scene":"Source",monitor,geometry.isEmpty()?nullptr:geometry.constData(),obs_source_get_name(s.get()));
  };
  for(auto preset:{ProjectorSize::Monitor,ProjectorSize::Review}){
   auto*a=menu->addAction(preset==ProjectorSize::Monitor?"Compact monitor window":"Large review window");
   a->setToolTip(preset==ProjectorSize::Monitor?"Small aspect-matched preview; use the native projector menu for Always on Top.":"Larger aspect-matched preview for inspecting details.");
   connect(a,&QAction::triggered,this,[open,preset]{open(-1,preset);});
  }
  auto*window=menu->addAction("Windowed projector");connect(window,&QAction::triggered,this,[open]{open(-1,{});});
  menu->addSeparator();
  const auto screens=QGuiApplication::screens();
  for(int i=0;i<qMin(10,int(screens.size()));++i){
   QPointer<QScreen> display=screens[i];
   auto*a=menu->addAction(QString("Fullscreen — display %1 (%2)").arg(i+1).arg(display->name()));
   connect(a,&QAction::triggered,this,[open,display]{
    if(!display)return;
    const int current=QGuiApplication::screens().indexOf(display.data());
    if(current>=0&&current<10)open(current,{});
   });
  }
 }
 void queueProjector(const Node&n){
  const auto expected=collection;const auto pos=QCursor::pos();
  QTimer::singleShot(0,this,[this,n,expected,pos]{
   if(!sameCollection(expected))return;
   QMenu menu(this);projectorMenu(&menu,n,expected);if(!menu.isEmpty())menu.exec(pos);
  });
 }
 void addTargetActions(QMenu&menu,const Node&n,const QString&expected){
  auto src=source(n.uid);if(!src||obs_source_removed(src.get()))return;
  auto addSourceAction=[&](QMenu*where,const QString&label,std::function<void(obs_source_t*)> fn){
   auto*a=where->addAction(label);connect(a,&QAction::triggered,this,[this,n,expected,fn]{
    if(!sameCollection(expected))return;
    auto s=source(n.uid);if(s&&!obs_source_removed(s.get()))fn(s.get());
   });return a;
  };
  const auto flags=obs_source_get_output_flags(src.get());
  if(n.scene||(flags&OBS_SOURCE_VIDEO)){
   auto*project=menu.addMenu(n.scene?"Open scene projector":"Open source projector");
   projectorMenu(project,n,expected);
   addSourceAction(&menu,n.scene?"Save scene screenshot":"Save source screenshot",[](auto*s){obs_frontend_take_source_screenshot(s);});
  }
  if(n.scene){
   for(bool show:{true,false}){auto*a=menu.addAction(show?"In transition…":"Out transition (Unscene)…");connect(a,&QAction::triggered,this,[this,n,show]{queueTransition(n,show);});}
   addSourceAction(&menu,"Filters",[](auto*s){obs_frontend_open_source_filters(s);});
   return;
  }
  if(flags&OBS_SOURCE_INTERACTION)addSourceAction(&menu,"Interact",[](auto*s){obs_frontend_open_source_interaction(s);});
  itemAction(n,[&](auto*i){
   auto itemToggle=[&](const QString&label,bool checked,const QString&field){
    auto*a=menu.addAction(label);a->setCheckable(true);a->setChecked(checked);
    connect(a,&QAction::triggered,this,[this,n,expected,field]{changeItemState(n,expected,field);});
   };
   menu.addSeparator();
   itemToggle("Visible",obs_sceneitem_visible(i),"visibility");
   itemToggle("Locked",obs_sceneitem_locked(i),"locked");
   auto*order=menu.addMenu("Order");
   for(auto c:QVector<MenuChoice>{{"Move up",OBS_ORDER_MOVE_UP},{"Move down",OBS_ORDER_MOVE_DOWN},{"Move to top",OBS_ORDER_MOVE_TOP},{"Move to bottom",OBS_ORDER_MOVE_BOTTOM}}){
    auto*a=order->addAction(c.label);a->setEnabled(!obs_sceneitem_locked(i));connect(a,&QAction::triggered,this,[this,n,expected,c]{if(sameCollection(expected))moveItem(n,c.value);});
   }
   if(!(flags&OBS_SOURCE_VIDEO))return;
   for(bool show:{true,false}){
    auto*a=menu.addAction(show?"In transition…":"Out transition…");connect(a,&QAction::triggered,this,[this,n,show]{queueTransition(n,show);});
    auto*t=obs_sceneitem_get_transition(i,show);if(t&&obs_source_configurable(t)){auto*p=menu.addAction(show?"In transition properties…":"Out transition properties…");connect(p,&QAction::triggered,this,[this,n,expected,show]{QTimer::singleShot(0,this,[this,n,expected,show]{itemTransitionProperties(n,expected,show);});});}
   }
   choiceMenu(&menu,"Scale filtering",scaleChoices(),obs_sceneitem_get_scale_filter(i),[this,n,expected](int v){changeItemState(n,expected,"scale",v);});
   choiceMenu(&menu,"Blending mode",blendChoices(),obs_sceneitem_get_blending_mode(i),[this,n,expected](int v){changeItemState(n,expected,"blend",v);});
   choiceMenu(&menu,"Blending method",blendMethodChoices(),obs_sceneitem_get_blending_method(i),[this,n,expected](int v){changeItemState(n,expected,"blend-method",v);});
   auto*transform=menu.addMenu("Transform");
   auto*reset=transform->addAction("Reset transform…");reset->setEnabled(!obs_sceneitem_locked(i));
   connect(reset,&QAction::triggered,this,[this,n,expected]{
    if(QMessageBox::question(this,"Reset transform","Reset position, scale, rotation, bounds and crop?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
    if(!sameCollection(expected))return;
    withItem(n.parent,n.id,n.uid,[&](auto*x){
     if(obs_sceneitem_locked(x))return;
     auto old=TransformState::read(x);TransformState next;next.info=resetTransform();next.apply(x);auto actual=TransformState::read(x);
     if(old.encode()==actual.encode())return;
     auto a=transformUndoData(n,expected,old),b=transformUndoData(n,expected,actual),title=("Unscene: reset transform "+n.title).toUtf8();
     obs_frontend_add_undo_redo_action(title.constData(),restoreInspectorTransform,restoreInspectorTransform,a.constData(),b.constData(),false);
     changedScene(n.key);
    });
   });
  });
 }
 void contextMenu(const Node&n,const QPoint&pos,bool nativeFallback=false){
  if(editingAppearance||stopping)return;
  auto expected=collection;
  QMenu menu(this);
  if(nativeFallback){
   const auto root=n.key.section('/',0,0);
   const bool inactive=root!=editingSceneUid();
   auto*notice=menu.addAction(inactive?"Native menu requires the editing scene":"Native menu unavailable for this row");
   notice->setEnabled(false);
   if(inactive){
    auto*activate=menu.addAction(obs_frontend_preview_program_mode_active()?"Select preview scene and open OBS menu…":"Activate scene and open OBS menu…");
    connect(activate,&QAction::triggered,this,[this,n,root,expected]{
     QTimer::singleShot(0,this,[this,n,root,expected]{
      if(!sameCollection(expected))return;
      auto s=source(root);if(!s||!obs_scene_from_source(s.get()))return;
      if(obs_frontend_preview_program_mode_active())obs_frontend_set_current_preview_scene(s.get());else obs_frontend_set_current_scene(s.get());
      QTimer::singleShot(100,this,[this,n,expected]{
       if(!sameCollection(expected))return;
       if(!nativeContext(n))QMessageBox::information(this,"Unscene","OBS's native menu is unavailable for this row. Use More actions instead.");
       dirty=true;request();
      });
     });
    });
   }
   menu.addSeparator();
  }
  if(n.scene){
   auto*duplicateScene=menu.addAction("Duplicate scene (shared sources)…");connect(duplicateScene,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{createScene(folders.parentOfScene(n.uid),expected,n.uid);});});
   auto*pin=menu.addAction(favorites.contains(n.uid)?"Unpin scene":"Pin scene");connect(pin,&QAction::triggered,this,[this,n,expected]{toggleFavorite(n.uid,expected);});
   if(searching()&&allTabsSearch){auto*jump=menu.addAction("Go to scene tab");connect(jump,&QAction::triggered,this,[this,n]{jumpToScene(n.uid);});}
   moveFolderMenu(menu,n,expected);
   auto ids=favoriteFirst(siblingScenes(folders.parentOfScene(n.uid)),favorites);int index=ids.indexOf(n.uid);
   for(int delta:{-1,1}){auto*a=menu.addAction(delta<0?"Move scene up in folder":"Move scene down in folder");
    const int target=index+delta;bool valid=index>=0&&target>=0&&target<ids.size()&&favorites.contains(ids[target])==favorites.contains(n.uid);
    a->setEnabled(valid);if(valid){auto other=ids[target];connect(a,&QAction::triggered,this,[this,n,other,delta,expected]{reorderScene(n.uid,other,delta<0,expected);});}
   }
   auto*add=menu.addAction("Add source…");connect(add,&QAction::triggered,this,[this,n,expected,pos]{const QRect anchor(pos,QSize(1,1));QTimer::singleShot(0,this,[this,n,expected,anchor]{addSource(n,expected,anchor);});});
   auto*ref=menu.addAction("Paste (reference)");ref->setEnabled(canPaste(false));
   connect(ref,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))QTimer::singleShot(0,this,[this,n,expected]{if(sameCollection(expected))pasteSource(n,false);});});
   portableMenu(menu,n,expected,true);
   auto*dup=menu.addAction("Paste (duplicate)");dup->setEnabled(canPaste(true));
   connect(dup,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))QTimer::singleShot(0,this,[this,n,expected]{if(sameCollection(expected))pasteSource(n,true);});});
   auto*linked=menu.addAction("Paste (linked asynchronous video)");
   linked->setEnabled(canPasteLinkedVideo());
   linked->setToolTip("Share the original live video input with independent filters. Video only; requires an asynchronous leaf input.");
   connect(linked,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{pasteLinkedVideo(n,expected);});});
  }else{
   auto*props=menu.addAction("Properties");connect(props,&QAction::triggered,this,[n]{auto s=source(n.uid);if(s)obs_frontend_open_source_properties(s.get());});
   auto*filters=menu.addAction("Filters");connect(filters,&QAction::triggered,this,[n]{auto s=source(n.uid);if(s)obs_frontend_open_source_filters(s.get());});
   {auto*a=menu.addAction("Open inspector");connect(a,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))QTimer::singleShot(0,this,[this,n,expected]{if(sameCollection(expected))inspect(n,true);});});}
   auto*transform=menu.addAction("Edit transform");transform->setEnabled(n.key.section('/',0,0)==editingSceneUid());connect(transform,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))itemAction(n,[](auto*i){obs_frontend_open_sceneitem_edit_transform(i);});});
   if(!n.group){
    menu.addSeparator();
    auto*copy=menu.addAction("Copy source");auto input=source(n.uid);copy->setEnabled(input&&!obs_source_is_scene(input.get()));connect(copy,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))itemAction(n,[this,n](auto*i){copied=ItemCopy::capture(i);if(copied){copiedParent=n.parent;copiedItem=n.id;obs_frontend_copy_sceneitem(i);}});});
    if(input&&!obs_source_is_scene(input.get()))portableMenu(menu,n,expected,false);
    auto*remove=menu.addAction("Remove from scene…");connect(remove,&QAction::triggered,this,[this,n,expected]{if(sameCollection(expected))QTimer::singleShot(0,this,[this,n,expected]{removeItem(n,expected);});});
   }
  }
  addTargetActions(menu,n,expected);
  menu.addSeparator();
  auto*note=menu.addAction(notes->get(noteKeyFor(n)).isEmpty()?"Add note…":"Edit note…");
  connect(note,&QAction::triggered,this,[this,n,expected]{queueNote(n,false,expected);});
  if(!n.scene){
   auto*placement=menu.addAction(notes->get(noteKeyFor(n,true)).isEmpty()?"Add placement note…":"Edit placement note…");
   connect(placement,&QAction::triggered,this,[this,n,expected]{queueNote(n,true,expected);});
  }
  auto*rename=menu.addAction("Rename…");connect(rename,&QAction::triggered,this,[this,n,expected]{QTimer::singleShot(0,this,[this,n,expected]{renameSource(n,expected);});});
  auto*appearance=menu.addAction("Appearance…");connect(appearance,&QAction::triggered,this,[this,n]{queueAppearance(n);});
  menu.exec(pos);
 }
 void queueContext(const Node&n){const auto pos=QCursor::pos();QTimer::singleShot(0,this,[this,n,pos]{contextMenu(n,pos);});}

 void editAppearance(const Node& n){
  if(editingAppearance||stopping)return;
  editingAppearance=true;
  AppearanceDialog dialog(n.title,appearances.load(n.uid),this);
  if(dialog.exec()==QDialog::Accepted){
   if(!appearances.save(n.uid,dialog.value()))QMessageBox::warning(this,"Unscene","Could not save appearance settings.");
   dirty=true;tabsDirty=true;
  }
  editingAppearance=false;request();
 }
 void queueAppearance(const Node&n){QTimer::singleShot(0,this,[this,n]{editAppearance(n);});}
 static constexpr int maxDepth=24;
 void updateSnapshots(){
  if(pickerActive())return;
  if(!isVisible()||!dragKey.isEmpty()||layoutMoving()||!captureAllowed()){cancelSnapshotWarmup();return;}
  const auto now=clock.elapsed();
  auto eligible=[&](const Node&n){
   auto label=labels.value(n.key);
   return snapshotKeys.contains(n.key)&&!artworkOverrides.contains(n.uid)&&n.video&&label&&label->isVisible()&&!thumbnails.contains(n.uid)&&scroll->viewport()->rect().intersects(QRect(label->mapTo(scroll->viewport(),QPoint()),label->size()));
  };
  auto capture=[&](const Node&n,obs_source_t*s){
   if(!captureAllowed()||!s||obs_source_removed(s))return;
   attempted.insert(n.uid,now);
   const auto image=snapshotCapture.capture(s);if(!hasVisiblePixels(image))return;
   auto pix=QPixmap::fromImage(image);thumbnails.insert(n.uid,pix);
   for(const auto&key:keys.values(n.uid)){auto l=labels.value(key);if(l&&snapshotKeys.contains(key))l->setPixmap(pix.scaled(l->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));}
  };
  if(warming){
   const auto it=std::find_if(previous.cbegin(),previous.cend(),[&](const Node&n){return n.key==warmingKey&&n.uid==warmingUid&&eligible(n);});
   if(it==previous.cend()||obs_source_removed(warming.get())){cancelSnapshotWarmup();return;}
   // Give capture/browser/media sources time to respond to AUX_VIEW show.
   // Never retain a warming reference indefinitely when the source fails.
   if(now-warmingSince<800)return;
   if(!obs_source_showing(warming.get())&&now-warmingSince<2000)return;
   capture(*it,warming.get());cancelSnapshotWarmup();return;
  }
  // One capture or warm-up per tick; failed sources yield to other rows.
  for(const auto&n:previous){
   if(!eligible(n))continue;
   if(attempted.contains(n.uid)&&now-attempted.value(n.uid)<10000)continue;
   auto s=source(n.uid);if(!s||obs_source_removed(s.get()))continue;
   if(!captureAllowed())return;
   if(obs_source_showing(s.get())){capture(n,s.get());return;}
   attempted.insert(n.uid,now);
   obs_source_inc_showing(s.get());warming.reset(s.release());warmingKey=n.key;warmingUid=n.uid;warmingSince=now;return;
  }
 }
 void collect(obs_scene_t *scene,const QString &path,int depth,QVector<Node>&out) {
  if(!scene||path.count('/')>=maxDepth)return;
  struct Context {QVector<Node> nodes; QString parent,path; int depth;};
  Context c{{},uuid(obs_scene_get_source(scene)),path,depth};
  obs_scene_enum_items(scene,[](obs_scene_t*,obs_sceneitem_t *item,void *p){
   auto &c=*static_cast<Context*>(p); auto *s=obs_sceneitem_get_source(item); if(!s)return true;
   auto n=makeNode(s); n.parent=c.parent; n.id=obs_sceneitem_get_id(item); n.key=c.path+"/"+QString::number(n.id)+":"+n.uid; n.depth=c.depth;
   n.visible=obs_sceneitem_visible(item); n.locked=obs_sceneitem_locked(item); n.group=obs_sceneitem_is_group(item); c.nodes.prepend(n); return true;
  },&c);
  for(auto n:c.nodes){
   if(searching()){auto s=source(n.uid);addSearchFilterNames(n,s.get());}
   out.append(n);
   if(n.group&&(searching()||opened.contains(n.key))){auto s=source(n.uid); if(s)collect(obs_group_from_source(s.get()),n.key,depth+1,out);}
  }
 }
 template<class F> void itemAction(const Node&n,F f){
  auto p=source(n.parent); if(!p)return; auto *scene=obs_scene_from_source(p.get()); if(!scene)scene=obs_group_from_source(p.get()); if(!scene)return;
  auto *item=obs_scene_find_sceneitem_by_id(scene,n.id); if(!item||uuid(obs_sceneitem_get_source(item))!=n.uid)return;
  obs_sceneitem_addref(item); f(item); obs_sceneitem_release(item); request();
 }
 void request(){if(pending||stopping)return;pending=true;QTimer::singleShot(0,this,[this]{pending=false;refresh();});}
 void toggle(const Node &n){
  animateStructure=true;
  if(n.scene){
   if(searching())return;
   if(opened.contains(n.key)){
    opened.remove(n.key);
    if(selected==n.key||selected.startsWith(n.key+"/"))selected.clear();
   }else opened.insert(n.key);
   saveOpened();
  }else{
   if((n.group||n.folder)&&!searching()){if(opened.contains(n.key))opened.remove(n.key);else opened.insert(n.key);saveOpened();}
   if(!n.folder){
    const bool deselect=selected==n.key;
    selected=deselect?QString():n.key;
    selectPreviewItem(n,!deselect);
    if(!selected.isEmpty())inspect(n,false);
   }
  }
  dirty=true;request();
 }
 void render(const QVector<Node>&nodes){
  const unscene::PluginThemeIcons pluginIcons;
  if(!nativeHoverKey.isEmpty()){
   auto found=rowEntries.find(nativeHoverKey);
   if(resetRows||!nativeHoverRow||found==rowEntries.end()||
      std::none_of(nodes.begin(),nodes.end(),[&](const Node&n){return n.key==nativeHoverKey&&n==found->node;}))
    clearPreviewHover();
  }
  clearDrag();
  const auto origins=rows->positions();
  bool reorder=motionDuration&&!resetRows&&!searching()&&retiring.isEmpty()&&nodes.size()==rowOrder.size()&&nodes.size()<=96;
  bool changedOrder=false;
  if(reorder)for(int i=0;i<nodes.size();++i){
   const auto&n=nodes[i];auto it=rowEntries.find(n.key);
   if(it==rowEntries.end()||!(it->node==n)||it->shell->moving()||it->row->motionActive()){reorder=false;break;}
   changedOrder|=rowOrder[i]!=n.key;
  }
  reorder=reorder&&changedOrder;
  rows->finish();
  const int pos=scroll->verticalScrollBar()->value();
  labels.clear();keys.clear();artworkOverrides.clear();snapshotKeys.clear();
  finishRetiring();
  int changes=0;QSet<QString> nextKeys;
  for(const auto&n:nodes){nextKeys.insert(n.key);if(!rowEntries.contains(n.key))++changes;}
  for(auto it=rowEntries.cbegin();it!=rowEntries.cend();++it)if(!nextKeys.contains(it.key()))++changes;
  const bool animate=animateStructure&&!resetRows&&motionDuration&&changes<=24&&nodes.size()+rowEntries.size()<=96;
  animateStructure=false;
  QSet<QString> incoming;for(const auto&n:nodes)incoming.insert(n.key);
  QHash<QString,Reveal*> exits;
  for(auto it=rowEntries.begin();it!=rowEntries.end();){
   if(resetRows||!incoming.contains(it.key())){
    auto*shell=it->shell;
    if(animate){exits.insert(it.key(),shell);shell->setEnabled(false);}
    else{rows->removeWidget(shell);delete shell;}
    it=rowEntries.erase(it);
   }else ++it;
  }
  resetRows=false;
  while(auto*it=rows->takeAt(0)){auto*w=it->widget();if(w&&w->property("unsceneEmpty").toBool())delete w;delete it;}
  QVector<QString> nextOrder;
  int index=0;
  auto insertExitsBefore=[&](const QString&key){
   if(rowOrder.indexOf(key,index)<0)return;
   while(index<rowOrder.size()&&rowOrder[index]!=key){auto*shell=exits.take(rowOrder[index++]);if(shell)rows->addWidget(shell);}
   if(index<rowOrder.size())++index;
  };
  QColor sceneColor;int sceneParity=0,sourceParity=0;
  for(int nodeIndex=0;nodeIndex<nodes.size();++nodeIndex){
   const auto&n=nodes[nodeIndex];
   const bool isOpen=searching()||opened.contains(n.key);
   const bool expanded=n.scene?(isOpen&&!searching()):selected==n.key;
   const bool hasSources=n.scene&&nodeIndex+1<nodes.size()&&nodes[nodeIndex+1].key.startsWith(n.key+"/");
   auto found=rowEntries.find(n.key);
   bool fresh=found==rowEntries.end(),created=fresh;
   if(!fresh&&!(found->node==n)){rows->removeWidget(found->shell);delete found->shell;rowEntries.erase(found);fresh=true;}
   Row*r;Reveal*shell;
   if(fresh){
    r=new Row(n.title,n.scene||n.folder,expanded,n.depth);
    r->setSceneTitlePresentation(n.scene);
    if(n.scene)r->useHoverSceneDisclosure();
    shell=new Reveal(r,body,true);
    rowEntries.insert(n.key,{n,r,shell});
   }else{r=found->row;shell=found->shell;}
   r->setMotionDuration(fresh?0:motionDuration);
   r->setExpanded(expanded);
   r->setNativeList(nativeList);
   r->setDisclosure(n.scene||n.group||n.folder,isOpen);
   r->thumb->setFixedSize(thumbnailSize(density(n),n.scene));
   r->setSelected(n.program||n.preview||selected==n.key||nativeSelection.contains(n.key));
   r->setCardHeader(hasSources);
   r->setSourceVisible(n.visible);
   if(n.scene||n.folder)r->setStatus(!n.program&&n.preview?(favorites.contains(n.uid)&&n.scene?"★ PREVIEW":"PREVIEW"):n.scene&&favorites.contains(n.uid)?"★":"");
   r->thumb->setPixmap(sourceArtwork(n,r,pluginIcons));
   labels.insert(n.key,r->thumb);keys.insert(n.uid,n.key);
   if(density(n)!=Density::Compact){snapshotKeys.insert(n.key);}
   if(snapshotKeys.contains(n.key)&&thumbnails.contains(n.uid))r->thumb->setPixmap(thumbnails.lookup(n.uid).scaled(r->thumb->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));
   const auto appearance=appearances.load(n.uid);
   const auto art=appearancePixmap(appearance,artworkPalette(r),r->thumb->size());
   if(!art.isNull()){artworkOverrides.insert(n.uid);r->thumb->setPixmap(art);}
   r->setAccent(appearance.color);
   if(n.scene||n.folder)sceneColor=appearance.color;
   else r->setBranchColor(sceneColor,false,nodeIndex+1==nodes.size()||nodes[nodeIndex+1].scene||nodes[nodeIndex+1].folder);
   if(n.scene||n.folder)sourceParity=0;
   const bool stripe=n.scene?stripeEnabled(true):!n.folder&&stripeEnabled(false);
   const bool odd=n.scene?(sceneParity++%2)!=0:!n.folder&&(sourceParity++%2)!=0;
   r->setStripe(stripes,stripe,odd);
   if(!n.folder){
    auto shared=notes->get(noteKeyFor(n)),item=notes->get(noteKeyFor(n,true));
    const auto note=shared.isEmpty()?item:item.isEmpty()?shared:"Shared note: "+shared+ "\n\nPlacement note: "+item;
    auto expected=collection;r->setNote(note,[this,n,expected]{noteBadgeClicked(n,expected);});
   }
   if(art.isNull()&&(!snapshotKeys.contains(n.key)||!thumbnails.contains(n.uid)))r->thumb->setPixmap(sourceArtwork(n,r,pluginIcons));
   if(fresh){
   r->onAppearance=[this,n]{if(n.folder){auto pos=QCursor::pos();QTimer::singleShot(0,this,[this,n,pos]{folderMenu(n,pos);});}else queueNativeContext(n);};
   r->onBody=[this,n]{toggle(n);};
   if(!n.scene&&!n.folder)r->onDoubleClick=[this,n,expected=collection]{
    QTimer::singleShot(0,this,[this,n,expected]{
     // Resolve the exact item again: refresh or collection changes can
     // invalidate a row between the click and opening the native dialog.
     auto s=inspectorSource(n,expected);
     if(s&&!obs_source_removed(s.get())&&obs_source_configurable(s.get()))obs_frontend_open_source_properties(s.get());
    });
   };
   if(!n.scene&&!n.folder)r->onHover=[this,n](bool entered){hoverPreviewItem(n,entered);};
   if(n.scene){
    r->onDisclosure=[this,n]{toggle(n);};
    r->onDoubleClick=[this,n,expected=collection]{QTimer::singleShot(0,this,[this,n,expected]{
     if(!sameCollection(expected))return;
     auto dest=source(n.uid);if(!dest||obs_source_removed(dest.get())||!obs_scene_from_source(dest.get()))return;
     const bool studio=obs_frontend_preview_program_mode_active();
     activateScene(n);
     if(studio&&sameCollection(expected)&&obs_frontend_preview_program_mode_active()){
      Source preview(obs_frontend_get_current_preview_scene(),obs_source_release);
      Source program(obs_frontend_get_current_scene(),obs_source_release);
      if(preview.get()==dest.get()&&program.get()!=dest.get())obs_frontend_preview_program_trigger_transition();
     }
    });};
   }
   if(!n.locked){
    r->onDragMove=[this,n](QPoint pos){return dragMove(n,pos);};
    r->onDrop=[this,n](QPoint pos){finishDrag(n,pos);};
    r->onDragCancel=[this]{clearDrag();};
   }
   if(n.folder){
    r->addHover("Folder actions","more",[this,n]{auto pos=QCursor::pos();QTimer::singleShot(0,this,[this,n,pos]{folderMenu(n,pos);});});
   }else if(n.scene){
    r->addSceneActivation(n.program,obs_frontend_preview_program_mode_active(),n.preview,[this,n]{activateScene(n);});
    r->addHover("Add source","plus",[this,n,r,expected=collection]{
     QRect anchor=sourceAnchorRect(r);
     for(auto*b:r->hoverButtons)if(b->toolTip()=="Add source"&&b->isVisible()){anchor=sourceAnchorRect(b);break;}
     QTimer::singleShot(0,this,[this,n,expected,anchor]{addSource(n,expected,anchor);});
    });
    r->addHover("More actions","more",[this,n]{queueContext(n);});
    r->addSecondary("Scene in transition","transition-in",[this,n]{queueTransition(n,true);});
    r->addSecondary("Scene out transition (Unscene activation)","transition-out",[this,n]{queueTransition(n,false);});
    r->addSecondary("Scene filters","filters",[this,n,expected=collection]{openTargetFilters(n,expected);});
    r->addSecondary("Scene projector","projector",[this,n]{queueProjector(n);});
   }else{
    r->addHover("Properties","properties",[n]{auto s=source(n.uid);if(s)obs_frontend_open_source_properties(s.get());});
    r->addHover("Filters","filters",[n]{auto s=source(n.uid);if(s)obs_frontend_open_source_filters(s.get());});
    r->addHover(n.visible?"Hide source":"Show source",n.visible?"eye":"eye-off",[this,n]{changeItemState(n,collection,"visibility");},!n.visible);
    r->addSecondary(n.video?"Transform inspector":"Inspector",n.video?"transform":"inspector",[this,n]{inspect(n,true);if(inspected&&inspected->key==n.key&&n.video)inspector->showTransform();});
    if(n.video){
     r->addSecondary("In transition","transition-in",[this,n]{queueTransition(n,true);});
     r->addSecondary("Out transition","transition-out",[this,n]{queueTransition(n,false);});
     r->addSecondary("Blending mode / method","blend",[this,n]{queueBlend(n);});
     r->addSecondary("Source projector","projector",[this,n]{queueProjector(n);});
    }
    r->addSecondary(n.locked?"Unlock source":"Lock source",n.locked?"lock":"unlock",[this,n]{changeItemState(n,collection,"locked");});
    r->addSecondary("Move up","up",[this,n]{moveItem(n,OBS_ORDER_MOVE_UP);});
    r->addSecondary("Move down","down",[this,n]{moveItem(n,OBS_ORDER_MOVE_DOWN);});
    if(!n.group){
     auto *remove=r->addSecondary("Remove from scene…","trash",[this,n,expected=collection]{QTimer::singleShot(0,this,[this,n,expected]{removeItem(n,expected);});});
     remove->setObjectName("unscene-remove-source");
    }
    r->addSecondary("More actions","more",[this,n]{queueContext(n);});
    if(n.audio)r->addSecondary("Toggle mute",n.muted?"mute":"volume",[n]{auto s=source(n.uid);if(s)obs_source_set_muted(s.get(),!obs_source_muted(s.get()));});
   }
   }
   r->setExpanded(expanded);r->setMotionDuration(motionDuration);
   if(animate&&!created)insertExitsBefore(n.key);
   rows->addWidget(shell);
   if(animate&&created){shell->setOpen(false,0);shell->setOpen(true,motionDuration);}
   else if(created)shell->show();
   else if(!shell->isOpen())shell->setOpen(true,0);
   nextOrder.append(n.key);
  }
  for(const auto&key:rowOrder)if(auto*shell=exits.take(key))rows->addWidget(shell);
  for(auto*shell:exits)rows->addWidget(shell);
  // Exiting rows remain clipped at their old position until the finite animation ends.
  for(int i=0;i<rows->count();++i){
   auto*shell=dynamic_cast<Reveal*>(rows->itemAt(i)->widget());
   if(!shell||shell->isEnabled())continue;
   retiring.append(shell);
   shell->onSettled=[shell](bool open){if(!open)shell->deleteLater();};
   shell->setOpen(false,motionDuration);
  }
  rowOrder=nextOrder;
  if(nodes.isEmpty()){
   auto*empty=new QLabel(searching()?"No matches in this tab":"No scenes in this tab",body);empty->setProperty("unsceneEmpty",true);empty->setAlignment(Qt::AlignCenter);empty->setContentsMargins(4,12,4,12);rows->addWidget(empty);
  }
  rows->addStretch(); scroll->verticalScrollBar()->setValue(pos);
  if(reorder){
   rows->activate();auto preferred=rowEntries.find(reorderLead.isEmpty()?selected:reorderLead);
   rows->animateFrom(origins,motionDuration,preferred==rowEntries.end()?nullptr:preferred->shell);
  }
  reorderLead.clear();
 }
public:
 // GUI-thread-only optional peer service. Copy implicit-shared pixmaps,
 // never return borrowed texture handles or run capture inside the caller.
 QHash<QString,QPixmap> pickerSnapshots(QWidget*consumer,const QStringList&ids){
  QHash<QString,QPixmap> result;
  if(stopping||!consumer||!consumer->isVisible())return result;
  const auto current=currentCollection();if(current.isEmpty())return result;
  if(pickerConsumer!=consumer||pickerCollection!=current){clearPickerRequest();if(current!=collection){thumbnails.clear();attempted.clear();}}
  pickerConsumer=consumer;pickerCollection=current;pickerRequested=clock.elapsed();
  pickerIds=ids.mid(0,32);pickerIds.removeDuplicates();
  if(warmingKey.startsWith("picker/")&&!pickerIds.contains(warmingUid))cancelSnapshotWarmup();
  for(const auto&id:pickerIds){auto pix=thumbnails.lookup(id);if(!pix.isNull())result.insert(id,pix);}
  return result;
 }
 bool revealPlacement(const QString &rootId,const QString &key){
  if(stopping||rootId.isEmpty()||key.section('/',0,0)!=rootId)return false;
  obs_frontend_source_list scenes{};obs_frontend_get_scenes(&scenes);
  bool present=false;for(size_t i=0;i<scenes.sources.num;++i)if(uuid(scenes.sources.array[i])==rootId)present=true;
  obs_frontend_source_list_free(&scenes);if(!present)return false;
  auto root=source(rootId);if(!root||obs_source_removed(root.get()))return false;
  auto *scene=obs_scene_from_source(root.get());const auto parts=key.split('/');
  QString prefix=rootId;QStringList branches{rootId};
  if(parts.size()<2)return false;
  QVector<std::shared_ptr<obs_source_t>> owners;
  for(int i=1;i<parts.size();++i){
   bool ok=false;const auto id=parts[i].section(':',0,0).toLongLong(&ok);
   auto *item=ok&&scene?obs_scene_find_sceneitem_by_id(scene,id):nullptr;
   if(!item||uuid(obs_sceneitem_get_source(item))!=parts[i].section(':',1))return false;
   prefix+="/"+parts[i];
   if(i+1<parts.size()){
    if(!obs_sceneitem_is_group(item))return false;
    auto *ref=obs_source_get_ref(obs_sceneitem_get_source(item));if(!ref)return false;
    owners.append(std::shared_ptr<obs_source_t>(ref,obs_source_release));
    scene=obs_sceneitem_group_get_scene(item);branches.append(prefix);
   }
  }
  // Only display the existing Unscene dock; never activate an OBS scene.
  for(auto *parent=parentWidget();parent;parent=parent->parentWidget())
   if(auto *d=qobject_cast<QDockWidget*>(parent)){d->show();d->raise();break;}
  show();if(viewTabs)viewTabs->setCurrentIndex(0);refresh();if(!sameCollection(collection))return false;
  jumpToScene(rootId);
  for(const auto &branch:branches)opened.insert(branch);
  selected=key;saveOpened();dirty=true;refresh();
  auto it=rowEntries.find(key);if(it==rowEntries.end())return false;
  scroll->ensureWidgetVisible(it->row);return true;
 }
 Dock(){
  setObjectName("UnsceneContent");
  nativeList=new QListView(this);nativeList->hide();nativeList->ensurePolished();
  auto*outer=new QVBoxLayout(this);dockLayout=outer;
  viewTabs=new QTabBar(this);viewTabs->setObjectName("unscene-view-tabs");viewTabs->setAccessibleName("Unscene views");viewTabs->setExpanding(true);viewTabs->addTab("Scenes");viewTabs->addTab("Files");outer->addWidget(viewTabs);
  viewPages=new QStackedWidget(this);viewPages->setMinimumSize(0,0);viewPages->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);outer->addWidget(viewPages,1);
  auto*scenePage=new QWidget(viewPages);auto*l=new QVBoxLayout(scenePage);l->setContentsMargins(0,0,0,0);l->setSpacing(2);viewPages->addWidget(scenePage);
  connect(viewTabs,&QTabBar::currentChanged,this,[this](int index){
   if(index==1){
    cancelSnapshotWarmup();clearPreviewHover();clearDrag();
    if(!files){files=new FileBrowser(viewPages,configPath("file-shortcuts.ini"));files->onAdd=[this](QString path,QRect anchor){const auto expected=currentCollection();QTimer::singleShot(0,this,[this,path,expected,anchor]{addFileSource(path,expected,anchor);});};viewPages->addWidget(files);}
   }
   viewPages->setCurrentIndex(index);if(index==0){dirty=true;request();}
  });
  bar=new QToolBar(this);bar->setMovable(false);bar->setFloatable(false); collapse=new GlyphButton("collapse-all",bar);collapse->setToolTip("Collapse all scenes");
  expand=new GlyphButton("expand-all",bar);expand->setToolTip("Expand all scenes");
  auto*refreshButton=new GlyphButton("refresh",bar);refreshButton->setToolTip("Refresh snapshots (when idle capture is enabled and outputs are idle)");
  connect(refreshButton,&QToolButton::clicked,this,[this,refreshButton]{refreshButton->spin();if(!captureAllowed())return;cancelSnapshotWarmup();thumbnails.clear();attempted.clear();dirty=true;request();});
  auto*settingsButton=new GlyphButton("properties",bar);settingsButton->setToolTip("Dock settings");settingsButton->setAccessibleName("Dock settings");
  tabStrip=new QWidget(this);tabStrip->setObjectName("UnsceneTabStrip");tabStrip->setVisible(!hideSingleTab);auto*tabLayout=new QHBoxLayout(tabStrip);tabLayout->setContentsMargins(0,0,0,0);tabLayout->setSpacing(2);
  sceneTabs=new SceneTabBar(tabStrip);sceneTabs->setObjectName("UnsceneSceneTabs");sceneTabs->setAccessibleName("Scene organization tabs");
  sceneTabs->setExpanding(false);sceneTabs->setUsesScrollButtons(true);sceneTabs->setElideMode(Qt::ElideRight);sceneTabs->setDrawBase(true);
  sceneTabs->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);sceneTabs->setMinimumWidth(0);
  sceneTabs->setContextMenuPolicy(Qt::CustomContextMenu);
  sceneTabs->onOrder=[this](const QStringList&order){auto next=folders;if(next.reorderTabs(order))saveFolders(next,collection);tabsDirty=true;request();};
  connect(sceneTabs,&QTabBar::currentChanged,this,[this](int i){if(i>=0)selectTab(sceneTabs->tabData(i).toString());});
  connect(sceneTabs,&QWidget::customContextMenuRequested,this,[this](const QPoint&p){
   int i=sceneTabs->tabAt(p);if(i<0)return;auto id=sceneTabs->tabData(i).toString();
   if(id.isEmpty()){
    QMenu menu(this);auto expected=collection;auto*a=menu.addAction("New unfiled scene…");
    connect(a,&QAction::triggered,this,[this,expected]{QTimer::singleShot(0,this,[this,expected]{createScene({},expected);});});
    addOrganizationHistory(menu);menu.exec(sceneTabs->mapToGlobal(p));return;
   }Node n;n.folder=true;n.key=n.uid=id;n.title=folders.path(id);folderMenu(n,sceneTabs->mapToGlobal(p));
  });
  auto*newFolderButton=new GlyphButton("plus",tabStrip);newFolderButton->setToolTip("New scene tab");newFolderButton->setAccessibleName("New scene tab");
  auto*overflowButton=new GlyphButton("down",tabStrip);overflowButton->setToolTip("All scene tabs");overflowButton->setAccessibleName("All scene tabs");
  connect(newFolderButton,&QToolButton::clicked,this,[this]{newFolder({},collection);});
  connect(overflowButton,&QToolButton::clicked,this,[this,overflowButton]{tabOverflow(overflowButton);});
  tabLayout->addWidget(sceneTabs,1);tabLayout->addWidget(newFolderButton);tabLayout->addWidget(overflowButton);l->addWidget(tabStrip);
  toolbar={refreshButton,collapse,expand,newFolderButton,overflowButton,settingsButton};for(auto*b:toolbar)b->setMotionDuration(motionDuration);
  connect(settingsButton,&QToolButton::clicked,this,[this,settingsButton]{densityMenu(settingsButton);});
  search=new QLineEdit(bar);search->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);search->setPlaceholderText(allTabsSearch?"Find across tabs…":"Find in tab…");search->setClearButtonEnabled(true);search->setAccessibleName("Find scenes or sources in tab");search->setMinimumWidth(50);
  searchFacet=new GlyphButton("filters",bar);searchFacet->setObjectName("unscene-search-facets");searchFacet->setAccessibleName("Search filters");searchFacet->setToolTip("Search filters");
  connect(searchFacet,&QToolButton::clicked,this,[this]{searchMenu();});
  searchCount=new QLabel(this);searchCount->setObjectName("unscene-search-count");searchCount->hide();
  bar->addWidget(search);bar->addWidget(searchFacet);bar->addWidget(refreshButton);bar->addWidget(collapse);bar->addWidget(expand);bar->addWidget(settingsButton);l->addWidget(bar);l->addWidget(searchCount);
  connect(search,&QLineEdit::textChanged,this,[this](const QString&t){query=t;searchChanged();});
  scroll=new QScrollArea(this);scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);body=new QWidget;rows=new ReorderLayout(body);rows->setContentsMargins(0,0,0,0);rows->setSpacing(1);scroll->setWidget(body);
  splitter=new QSplitter(Qt::Vertical,this);splitter->setChildrenCollapsible(false);splitter->addWidget(scroll);
  inspector=new Inspector(configPath("transform-presets.ini"));drawer=new InspectorDrawer(inspector,splitter);splitter->addWidget(drawer);inspector->setMotionDuration(motionDuration);l->addWidget(splitter,1);
  inspector->onUsageRefresh=[this]{refreshInspectorExtras(true);};
  inspector->onFilterAction=[this](QString action,QString id){if(inspected){auto n=*inspected;auto expected=inspectorCollection;QTimer::singleShot(0,this,[this,n,expected,action,id]{filterAction(n,expected,action,id);});}};
  inspector->onClose=[this]{if(canDiscardDraft())closeInspector(true);};
  inspector->onApply=[this]{applyInspector();};
  inspector->onDiscard=[this]{loadInspector();};
  inspector->onProperties=[this]{if(inspected&&sameCollection(inspectorCollection)){auto s=source(inspected->uid);if(s)obs_frontend_open_source_properties(s.get());}};
  inspector->onFilters=[this]{if(inspected&&sameCollection(inspectorCollection)){auto s=source(inspected->uid);if(s)obs_frontend_open_source_filters(s.get());}};
  themeGeometry();
  connect(collapse,&QToolButton::clicked,this,[this]{animateStructure=true;
   for(auto it=opened.begin();it!=opened.end();){if(sceneKeys.contains(it->section('/',0,0)))it=opened.erase(it);else ++it;}
   selected.clear();saveOpened();dirty=true;request();});
  connect(expand,&QToolButton::clicked,this,[this]{animateStructure=true;opened.unite(sceneKeys);saveOpened();dirty=true;request();});
  dragScrollTimer.setInterval(25);connect(&dragScrollTimer,&QTimer::timeout,this,[this]{scrollDraggedRow();});
  notes->onChanged([this]{dirty=true;request();refreshInspectorExtras();});
  sharedWatch=std::make_unique<unscene::SharedFileWatch>(QStringList{sharedConfigPath("context-notes.json"),sharedConfigPath("rules.json")},[this]{if(!stopping)reloadSharedAppearance();});
  reloadSharedAppearance();
  connect(&timer,&QTimer::timeout,this,[this]{if(!updatePickerSnapshots())refresh();});clock.start();timer.start(400); // Bounded polling and at most one idle capture per tick.
 }
 void themeGeometry(){
  int h=themeSpacing(this,Qt::Horizontal),v=themeSpacing(this,Qt::Vertical);
  dockLayout->setContentsMargins(1,qBound(1,v/3,3),qBound(1,h/3,3),qBound(1,v/3,3));dockLayout->setSpacing(qBound(1,v/3,3));
  rows->setSpacing(0);search->setMinimumWidth(search->fontMetrics().horizontalAdvance("MMMM"));
  sceneTabs->setFont(rowTypography(font(),TypographyRole::Tab));sceneTabs->updateGeometry();
  bar->updateGeometry();
 }
 void previewSceneChanged(){clearPreviewHover();request();}
 void snapshotCollectionChanging(){clearPickerRequest();cancelSnapshotWarmup();thumbnails.clear();attempted.clear();previewSceneChanged();}
 void snapshotOutputEvent(obs_frontend_event e){
  switch(e){
  case OBS_FRONTEND_EVENT_STREAMING_STARTING:case OBS_FRONTEND_EVENT_RECORDING_STARTING:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTING: snapshotOutputStarting=true;cancelSnapshotWarmup();break;
  case OBS_FRONTEND_EVENT_STREAMING_STARTED:case OBS_FRONTEND_EVENT_RECORDING_STARTED:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTED:case OBS_FRONTEND_EVENT_VIRTUALCAM_STARTED: snapshotOutputStarting=false;cancelSnapshotWarmup();break;
  case OBS_FRONTEND_EVENT_STREAMING_STOPPED:case OBS_FRONTEND_EVENT_RECORDING_STOPPED:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPED:case OBS_FRONTEND_EVENT_VIRTUALCAM_STOPPED: snapshotOutputStarting=false;request();break;
  default:break;
  }
 }
 void themeChanged(){tabsDirty=true;if(drawer->moving())drawer->finish();inspector->finishMotion();themeGeometry();resetRows=true;dirty=true;request();}
 void hideEvent(QHideEvent*e)override{cancelSnapshotWarmup();clearPreviewHover();clearDrag();rows->finish();if(drawer->moving())drawer->finish();inspector->finishMotion();QWidget::hideEvent(e);}
 void stop(){if(auto *production=findChild<QDialog*>("unscene-production-canvases"))delete production;clearPreviewHover();stopping=true;notes->onChanged({});sharedWatch.reset();clearDrag();rows->finish();if(drawer->moving())drawer->finish();inspector->finishMotion();timer.stop();clearPickerRequest();cancelSnapshotWarmup();snapshotCapture.reset();}
 void refreshMediaHealth(){
  // Read once per source UUID, outside scene enumeration. No row recreation,
  // media actions, or network calls; reuse the existing visible dock timer.
  QHash<QString,QString> sampled;
  int queried=0;
  for(const auto &n:previous){
   if(n.scene||n.folder||n.group)continue;
   auto found=rowEntries.find(n.key);if(found==rowEntries.end())continue;
   QString detail;
   if(n.visible&&(n.type=="streaming_media_youtube"||n.type=="streaming_media_audio")){
    auto existing=sampled.constFind(n.uid);
    if(existing!=sampled.cend())detail=existing.value();
    else{
     if(queried<128){
      ++queried;
      auto s=source(n.uid);
      if(s&&!obs_source_removed(s.get())&&!obs_obj_is_private(s.get())&&
         obs_source_enabled(s.get())&&obs_source_active(s.get())){
       calldata_t call;calldata_init(&call);
       const char *phase=nullptr;long long age=-1;
       if(proc_handler_call(obs_source_get_proc_handler(s.get()),"streaming_media_playback_health_v1",&call)&&
          calldata_get_string(&call,"phase",&phase)&&phase&&
          calldata_get_int(&call,"sampleAgeMs",&age)){
        detail=unscene::mediaHealthDetail(QString::fromUtf8(phase),age);
       }
       calldata_free(&call);
      }
     }
     sampled.insert(n.uid,detail);
    }
   }
   found->row->setStatus(detail.isEmpty()?QString():QStringLiteral("!"),detail);
  }
 }
 void refresh(){
  if(stopping||editingAppearance||!isVisible()||(viewTabs&&viewTabs->currentIndex()!=0))return;
  char *raw=obs_frontend_get_current_scene_collection();QString now=QString::fromUtf8(raw?raw:"");bfree(raw);
  if(collection!=now){cancelSnapshotWarmup();if(auto *production=findChild<QDialog*>("unscene-production-canvases"))production->close();closeInspector();resetRows=true;collection=now;folderHistory.clear();favorites=navigation.favorites(now);folders=folderStore.load(now);activeTab=folderStore.tab(now);tabsDirty=true;copied.reset();thumbnails.clear();attempted.clear();opened.clear();selected.clear();nativeSelection.clear();nativeSelectionRoot.clear();initialized=false;dirty=true;}
  Source live(obs_frontend_get_current_scene(),obs_source_release);
  Source preview(obs_frontend_preview_program_mode_active()?obs_frontend_get_current_preview_scene():nullptr,obs_source_release);
  if(!initialized&&!now.isEmpty()){auto saved=navigation.opened(now);if(saved)opened=*saved;else if(live)opened.insert(uuid(live.get()));initialized=true;}
  const auto followKey=followNativeSelection(preview?preview.get():live.get());
  obs_frontend_source_list list={};obs_frontend_get_scenes(&list);
  QVector<Node> nodes;sceneKeys.clear();
  auto nextProgram=live?folders.rootForScene(uuid(live.get())):QStringLiteral("no-program");
  auto nextPreview=preview?folders.rootForScene(uuid(preview.get())):QStringLiteral("no-preview");
  if(programTab!=nextProgram||previewTab!=nextPreview){programTab=nextProgram;previewTab=nextPreview;tabsDirty=true;}
  QHash<QString,int> counts;QHash<QString,obs_source_t*> byId;QHash<QString,QStringList> byParent;
  for(size_t i=0;i<list.sources.num;i++){auto*s=list.sources.array[i];auto id=uuid(s);byId.insert(id,s);byParent[folders.parentOfScene(id)].append(id);counts[folders.rootForScene(id)]++;}
  if(counts!=tabCounts){tabCounts=counts;tabsDirty=true;}
  if(tabsDirty)refreshTabs();
  for(const auto&f:folders.folders())if(f.id!=activeTab&&folders.rootForFolder(f.id)==activeTab)sceneKeys.insert(f.id);
  for(size_t i=0;i<list.sources.num;i++){auto id=uuid(list.sources.array[i]);if(folders.rootForScene(id)==activeTab)sceneKeys.insert(id);}
  // The folder model is presentation-only; OBS retains the native scene list and source identity.
  std::function<void(const QString&,int)> append=[&](const QString&parent,int depth){
   for(const auto&f:folders.folders())if(!parent.isEmpty()&&f.parent==parent){
    Node n;n.folder=true;n.key=n.uid=f.id;n.title=f.name;n.depth=depth;nodes.append(n);
    if(searching()||opened.contains(n.key))append(n.key,depth+1);
   }
   for(const auto&id:favoriteFirst(folders.orderedScenes(parent,byParent.value(parent)),favorites)){
    auto*s=byId.value(id);if(!s)continue;auto n=makeNode(s);
    n.scene=true;n.key=n.uid;n.depth=depth;addSearchFilterNames(n,s);n.program=s==live.get();n.preview=s==preview.get();nodes.append(n);
    if(searching()||opened.contains(n.key))collect(obs_scene_from_source(s),n.key,depth+1,nodes);
   }
  };
  if(searching()&&allTabsSearch){
   append({},0);
   for(const auto&f:folders.folders())if(f.parent.isEmpty()){
    Node n;n.folder=true;n.key=n.uid=f.id;n.title=f.name;nodes.append(n);append(f.id,1);
   }
  }else append(activeTab,0);
  obs_frontend_source_list_free(&list);
  if(searching()){
   int hits=0;for(const auto &n:nodes)if(matchesSearch(n))++hits;
   nodes=filterHierarchyIf(nodes,[this](const Node&n){return matchesSearch(n);},searchScope==All&&searchType.isEmpty());
   searchCount->setText(QString("%1 match(es) · %2 visible rows").arg(hits).arg(nodes.size()));searchCount->show();
  }else searchCount->hide();
  if(dirty||nodes!=previous){previous=nodes;dirty=false;render(nodes);}
  if(!followKey.isEmpty()){
   auto found=rowEntries.find(followKey);
   if(found!=rowEntries.end()){
    scroll->ensureWidgetVisible(found->row);
    inspect(found->node,false);
   }
  }
  refreshMediaHealth();refreshInspector();updateSnapshots();
 }
};
QPointer<Dock> dock;
void event(obs_frontend_event e,void*){if(!dock)return;if(e==OBS_FRONTEND_EVENT_EXIT)dock->stop();else if(e==OBS_FRONTEND_EVENT_THEME_CHANGED)dock->themeChanged();else if(e==OBS_FRONTEND_EVENT_SCENE_CHANGED||e==OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED )dock->previewSceneChanged();else if(e==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING)dock->snapshotCollectionChanging();else dock->snapshotOutputEvent(e);}
}
MODULE_EXPORT bool unscene_can_link_video_v1(obs_source_t *source){return unscene::canLinkVideo(source);}
MODULE_EXPORT obs_source_t *unscene_create_linked_video_v1(obs_source_t *source,const char *name,obs_source_t **newTap){
 if(!qApp||QThread::currentThread()!=qApp->thread())return nullptr;
 return unscene::createLinkedVideo(source,name,newTap);
}
MODULE_EXPORT bool unscene_picker_thumbnails_v1(QWidget*consumer,const QStringList*ids,QHash<QString,QPixmap>*out){
 if(!dock||!consumer||!ids||!out||!qApp||QThread::currentThread()!=qApp->thread())return false;
 *out=dock->pickerSnapshots(consumer,*ids);return true;
}
MODULE_EXPORT bool unscene_reveal_placement_v1(const char *root,const char *key){
 if(!dock||!root||!key||!qApp||QThread::currentThread()!=qApp->thread())return false;
 return dock->revealPlacement(QString::fromUtf8(root),QString::fromUtf8(key));
}
bool obs_module_load(void){unscene::registerLinkedVideo();dock=new Dock;if(!obs_frontend_add_dock_by_id("unscene.dock","Unscene",dock)){delete dock;return false;}obs_frontend_add_save_callback(unscene::productionCanvasSave,nullptr);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_save_callback(unscene::productionCanvasSave,nullptr);obs_frontend_remove_event_callback(event,nullptr);if(dock){dock->stop();obs_frontend_remove_dock("unscene.dock");}}
