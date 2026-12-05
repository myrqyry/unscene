#pragma once
#include "canvas-persistence.hpp"
#include <obs-frontend-api.h>
#include <QDialog>
#include <QComboBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QInputDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTabWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <util/bmem.h>
namespace unscene {
class CanvasProductionDialog final:public QDialog{
 QComboBox *origin,*original,*destination,*target,*layoutMode;
 QTableWidget *substitutions,*placementAnchors;
 QLineEdit *title,*canvasName;QSpinBox *canvasWidth,*canvasHeight;QLabel *message;
 QString collection;
 static QString collectionName(){char *p=obs_frontend_get_current_scene_collection();auto s=QString::fromUtf8(p?p:"");bfree(p);return s;}
 bool valid()const{return collectionName()==collection;}
 static CanvasRef resolve(QComboBox *box){
  auto id=box->currentData().toString();return CanvasRef(id.isEmpty()?nullptr:obs_get_canvas_by_uuid(id.toUtf8().constData()),obs_canvas_release);
 }
 static CanvasSource resolveScene(QComboBox *box,obs_canvas_t *canvas){
  CanvasSource s(obs_get_source_by_uuid(box->currentData().toString().toUtf8().constData()),obs_source_release);
  if(!s||obs_source_removed(s.get())||!obs_source_is_scene(s.get()))return CanvasSource(nullptr,obs_source_release);
  CanvasRef owner(obs_source_get_canvas(s.get()),obs_canvas_release);
  if(owner.get()!=canvas)return CanvasSource(nullptr,obs_source_release);
  return s;
 }
 static bool frontendOwned(obs_canvas_t *canvas){
  obs_frontend_canvas_list list{};obs_frontend_get_canvases(&list);bool found=false;
  for(size_t i=0;i<list.canvases.num;++i)found|=list.canvases.array[i]==canvas;
  obs_frontend_canvas_list_free(&list);return found;
 }
 static QString label(obs_canvas_t *c){
  auto name=QString::fromUtf8(obs_canvas_get_name(c));obs_video_info v{};
  if(obs_canvas_get_video_info(c,&v))name+=QString(" · %1 × %2").arg(v.base_width).arg(v.base_height);
  return name;
 }
 void scenes(QComboBox *canvases,QComboBox *box){
  auto selected=box->currentData();QSignalBlocker block(box);box->clear();
  auto c=resolve(canvases);if(!c||obs_canvas_removed(c.get()))return;
  if(obs_canvas_get_flags(c.get())&MAIN){
   obs_frontend_source_list list{};obs_frontend_get_scenes(&list);
   for(size_t i=0;i<list.sources.num;++i){auto *s=list.sources.array[i];if(s&&!obs_source_removed(s))box->addItem(QString::fromUtf8(obs_source_get_name(s)),canvasSourceId(s));}
   obs_frontend_source_list_free(&list);
  }else obs_canvas_enum_scenes(c.get(),[](void *p,obs_source_t *s){
   if(s&&!obs_source_removed(s)&&!obs_obj_is_private(s)&&obs_source_is_scene(s))
    static_cast<QComboBox*>(p)->addItem(QString::fromUtf8(obs_source_get_name(s)),canvasSourceId(s));return true;
  },box);
  auto index=box->findData(selected);if(index>=0)box->setCurrentIndex(index);
 }
 void resetSubstitutions(){
  substitutions->setRowCount(0);placementAnchors->setRowCount(0);
  auto c=resolve(origin);auto s=c?resolveScene(original,c.get()):CanvasSource(nullptr,obs_source_release);
  if(!s)return;
  if(title->text().isEmpty())title->setText(QString::fromUtf8(obs_source_get_name(s.get()))+" copy");
  const QStringList labels{"Top left","Top center","Top right","Center left","Center","Center right","Bottom left","Bottom center","Bottom right"};
  for(const auto &placement:canvasItems(obs_scene_from_source(s.get()))){
   if(placementAnchors->rowCount()>=2048)break;
   auto *child=obs_sceneitem_get_source(placement.get());if(!child||obs_source_removed(child))continue;
   const auto id=obs_sceneitem_get_id(placement.get());
   int row=placementAnchors->rowCount();placementAnchors->insertRow(row);
   auto *item=new QTableWidgetItem(QString::fromUtf8(obs_source_get_name(child))+QString(" · #%1").arg(id));
   item->setData(Qt::UserRole,QVariant::fromValue<qlonglong>(id));
   item->setData(Qt::UserRole+1,canvasSourceId(child));placementAnchors->setItem(row,0,item);
   auto *choice=new QComboBox(placementAnchors);choice->addItems(labels);choice->setCurrentIndex(4);
   choice->setToolTip("Preserve this placement's scaled offset from the chosen edge or center of the scene.");
   placementAnchors->setCellWidget(row,1,choice);
  }

  QHash<QString,QString> leaves;QSet<QString> visited;int count=0;
  std::function<void(obs_scene_t*,int)> visit=[&](obs_scene_t *scene,int depth){
   if(!scene||depth>24||count>=2048)return;
   const auto id=canvasSourceId(obs_scene_get_source(scene));if(visited.contains(id))return;visited.insert(id);
   for(const auto &i:canvasItems(scene)){
    if(++count>2048)return;
    auto *child=obs_sceneitem_get_source(i.get());if(!child||obs_source_removed(child)||obs_obj_is_private(child))continue;
    auto *nested=obs_sceneitem_is_group(i.get())?obs_sceneitem_group_get_scene(i.get()):obs_scene_from_source(child);
    if(nested)visit(nested,depth+1);
    else if(obs_source_get_type(child)==OBS_SOURCE_TYPE_INPUT)leaves.insert(canvasSourceId(child),QString::fromUtf8(obs_source_get_name(child)));
   }
  };visit(obs_scene_from_source(s.get()),0);
  QList<QPair<QString,QString>> inputs;
  obs_enum_all_sources([](void *p,obs_source_t *s){
   if(s&&!obs_obj_is_private(s)&&!obs_source_removed(s)&&obs_source_get_type(s)==OBS_SOURCE_TYPE_INPUT)
    static_cast<QList<QPair<QString,QString>>*>(p)->append({QString::fromUtf8(obs_source_get_name(s)),canvasSourceId(s)});
   return true;
  },&inputs);
  std::sort(inputs.begin(),inputs.end());auto ids=leaves.keys();std::sort(ids.begin(),ids.end(),[&](const auto &a,const auto &b){return leaves[a]<leaves[b];});
  for(const auto &id:ids){if(substitutions->rowCount()>=128)break;
   const int row=substitutions->rowCount();substitutions->insertRow(row);
   auto *item=new QTableWidgetItem(leaves.value(id));item->setData(Qt::UserRole,id);substitutions->setItem(row,0,item);
   auto *choice=new QComboBox(substitutions);choice->addItem("Keep shared input",QString{});
   for(const auto &input:inputs)if(input.second!=id)choice->addItem(input.first,input.second);
   substitutions->setCellWidget(row,1,choice);
  }
 }
 void refresh(){
  if(!valid()){close();return;}
  const auto from=origin->currentData(),to=destination->currentData();
  QSignalBlocker first(origin),second(destination);origin->clear();destination->clear();
  auto main=CanvasRef(obs_get_main_canvas(),obs_canvas_release);
  if(main)origin->addItem(label(main.get()),canvasId(main.get()));
  obs_frontend_canvas_list list{};obs_frontend_get_canvases(&list);
  for(size_t i=0;i<list.canvases.num;++i){
   auto *c=list.canvases.array[i];if(!c||obs_canvas_removed(c)||(obs_canvas_get_flags(c)&MAIN))continue;
   origin->addItem(label(c),canvasId(c));
   if(obs_canvas_get_flags(c)&SCENE_REF)destination->addItem(label(c),canvasId(c));
  }
  obs_frontend_canvas_list_free(&list);
  if(auto i=origin->findData(from);i>=0)origin->setCurrentIndex(i);
  if(auto i=destination->findData(to);i>=0)destination->setCurrentIndex(i);
  scenes(origin,original);scenes(destination,target);resetSubstitutions();
 }
 void createCanvas(){
  if(!valid())return;
  if(productionCanvases().size()>=32){message->setText("Production canvas limit reached.");return;}
  obs_video_info video{};if(!obs_get_video_info(&video)){message->setText("OBS video configuration is unavailable.");return;}
  const auto text=canvasName->text().trimmed();const auto id=text.toUtf8();
  CanvasRef existing(obs_get_canvas_by_name(id.constData()),obs_canvas_release);
  if(text.isEmpty()||text.size()>100||existing||canvasWidth->value()%2||canvasHeight->value()%2||
     uint64_t(canvasWidth->value())*canvasHeight->value()>8388608){message->setText("Choose a unique name and even dimensions, at most 8.4 million pixels.");return;}
  video.base_width=video.output_width=canvasWidth->value();video.base_height=video.output_height=canvasHeight->value();
  CanvasRef canvas(obs_frontend_add_canvas(id.constData(),&video,SCENE_REF|ACTIVATE),obs_canvas_release);
  if(!canvas||!obs_canvas_has_video(canvas.get())){
   if(canvas)obs_frontend_remove_canvas(canvas.get());message->setText("OBS could not create the canvas.");return;
  }
  rememberProductionCanvas(canvas.get(),video.base_width,video.base_height);
  const auto selected=canvasId(canvas.get());obs_frontend_save();refresh();destination->setCurrentIndex(destination->findData(selected));
  message->setText("Canvas created. Clone a composition into it below.");
 }
 void clone(){
  if(!valid())return;
  auto from=resolve(origin),to=resolve(destination);
  auto src=from?resolveScene(original,from.get()):CanvasSource(nullptr,obs_source_release);
  if(!src||!to||!frontendOwned(to.get())){message->setText("Choose an available source scene and destination canvas.");return;}
  QHash<QString,QString> map;
  for(int i=0;i<substitutions->rowCount();++i){
   auto *choice=qobject_cast<QComboBox*>(substitutions->cellWidget(i,1));if(!choice)continue;
   auto id=choice->currentData().toString();if(!id.isEmpty())map.insert(substitutions->item(i,0)->data(Qt::UserRole).toString(),id);
  }
  const auto mode=static_cast<CanvasLayout>(layoutMode->currentData().toInt());
  QHash<int64_t,PlacementAnchor> anchors;
  if(mode!=CanvasLayout::Pixels)for(int i=0;i<placementAnchors->rowCount();++i){
   auto *choice=qobject_cast<QComboBox*>(placementAnchors->cellWidget(i,1));auto *item=placementAnchors->item(i,0);
   if(!choice||!item)continue;
   int index=choice->currentIndex();if(index<0||index>8)continue;
   anchors.insert(item->data(Qt::UserRole).toLongLong(),{item->data(Qt::UserRole+1).toString(),index%3,index/3});
  }
  QString error;auto scene=cloneCanvasScene(to.get(),obs_scene_from_source(src.get()),title->text().trimmed(),map,&error,mode,anchors);
  if(!scene){message->setText(error);return;}
  const auto id=canvasSourceId(obs_scene_get_source(scene.get()));obs_frontend_save();scenes(destination,target);
  target->setCurrentIndex(target->findData(id));message->setText("Composition cloned. Shared inputs remain shared; scene layouts are independent.");
 }
public:
 explicit CanvasProductionDialog(QWidget *parent):QDialog(parent),collection(collectionName()){
  setObjectName("unscene-production-canvases");setWindowTitle("Production canvases");setAttribute(Qt::WA_DeleteOnClose);resize(680,480);
  auto *layout=new QVBoxLayout(this);auto *help=new QLabel("Create an additional OBS canvas and copy scene layouts into it. Choose pixel coordinates or fit/fill with optional placement anchors. Outputs and the main program are not changed.",this);
  help->setWordWrap(true);layout->addWidget(help);
  auto *form=new QFormLayout;layout->addLayout(form);origin=new QComboBox(this);original=new QComboBox(this);destination=new QComboBox(this);target=new QComboBox(this);title=new QLineEdit(this);title->setObjectName("unscene-canvas-scene-name");origin->setObjectName("unscene-canvas-origin");original->setObjectName("unscene-canvas-original");destination->setObjectName("unscene-canvas-destination");target->setObjectName("unscene-canvas-target");
  form->addRow("Source canvas",origin);form->addRow("Source scene",original);form->addRow("Destination canvas",destination);form->addRow("New scene name",title);
  layoutMode=new QComboBox(this);layoutMode->setObjectName("unscene-canvas-layout-mode");
  layoutMode->addItem("Keep pixels",int(CanvasLayout::Pixels));
  layoutMode->addItem("Fit entire layout",int(CanvasLayout::Fit));
  layoutMode->addItem("Fill canvas (may crop)",int(CanvasLayout::Fill));
  layoutMode->setToolTip("Fit and fill scale the composition uniformly. Nested scenes keep their local size. Groups require Keep pixels.");
  form->addRow("Layout",layoutMode);
  auto *tabs=new QTabWidget(this);layout->addWidget(tabs,1);
  substitutions=new QTableWidget(0,2,tabs);substitutions->setHorizontalHeaderLabels({"Shared input","Replace in clone"});substitutions->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);substitutions->setEditTriggers(QAbstractItemView::NoEditTriggers);tabs->addTab(substitutions,"Input replacements");
  placementAnchors=new QTableWidget(0,2,tabs);placementAnchors->setObjectName("unscene-placement-anchors");
  placementAnchors->setHorizontalHeaderLabels({"Root scene placement","Anchor"});placementAnchors->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  placementAnchors->setEditTriggers(QAbstractItemView::NoEditTriggers);tabs->addTab(placementAnchors,"Placement anchors");
  auto enableAnchors=[this,tabs]{const bool enabled=layoutMode->currentData().toInt()!=int(CanvasLayout::Pixels);tabs->setTabEnabled(1,enabled);};
  connect(layoutMode,&QComboBox::currentIndexChanged,this,enableAnchors);enableAnchors();
  auto *row=new QHBoxLayout;layout->addLayout(row);
  canvasName=new QLineEdit("Vertical",this);canvasName->setObjectName("unscene-canvas-name");canvasWidth=new QSpinBox(this);canvasHeight=new QSpinBox(this);
  for(auto *spin:{canvasWidth,canvasHeight}){spin->setRange(64,4096);spin->setSingleStep(2);}
  canvasWidth->setObjectName("unscene-canvas-width");canvasHeight->setObjectName("unscene-canvas-height");canvasWidth->setValue(1080);canvasHeight->setValue(1920);
  auto *creation=new QHBoxLayout;creation->addWidget(new QLabel("New canvas",this));creation->addWidget(canvasName,1);
  creation->addWidget(canvasWidth);creation->addWidget(canvasHeight);
  canvasWidth->setToolTip("Canvas width");canvasHeight->setToolTip("Canvas height");
  auto *add=new QPushButton("Create",this);add->setObjectName("unscene-canvas-create");creation->addWidget(add);layout->insertLayout(1,creation);
  auto *copy=new QPushButton("Clone scene",this),*reload=new QPushButton("Refresh",this);
  row->addWidget(copy);row->addWidget(reload);
  auto *activation=new QHBoxLayout;activation->addWidget(new QLabel("Scene on destination",this));activation->addWidget(target,1);
  copy->setObjectName("unscene-canvas-clone");auto *activate=new QPushButton("Make active",this);activate->setObjectName("unscene-canvas-activate");activation->addWidget(activate);layout->addLayout(activation);
  message=new QLabel(this);message->setWordWrap(true);layout->addWidget(message);
  connect(add,&QPushButton::clicked,this,[this]{createCanvas();});connect(copy,&QPushButton::clicked,this,[this]{clone();});connect(reload,&QPushButton::clicked,this,[this]{refresh();});
  connect(origin,&QComboBox::currentIndexChanged,this,[this]{scenes(origin,original);resetSubstitutions();});
  connect(original,&QComboBox::currentIndexChanged,this,[this]{resetSubstitutions();});
  connect(destination,&QComboBox::currentIndexChanged,this,[this]{scenes(destination,target);});
  connect(activate,&QPushButton::clicked,this,[this]{
   if(!valid())return;auto c=resolve(destination);auto s=c?resolveScene(target,c.get()):CanvasSource(nullptr,obs_source_release);
   if(!c||!s||!frontendOwned(c.get()))return;
   CanvasSource current(obs_canvas_get_channel(c.get(),0),obs_source_release);
   if(current&&!obs_source_is_scene(current.get())){message->setText("Canvas is managed by a transition or another controller. Use its native scene controls.");return;}
   if(activateCanvasScene(c.get(),s.get())){rememberProductionSelection(c.get(),s.get());obs_frontend_save();message->setText("Destination scene active.");}
   else message->setText("Scene activation refused.");
  });
  refresh();
 }
};
}
