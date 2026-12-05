#pragma once
#include <obs.h>
#include <QWidget>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QJsonDocument>
#include <QJsonArray>
#include <QInputDialog>
#include <QMessageBox>
#include <QScrollArea>
#include <QSignalBlocker>
#include <optional>
#include <functional>
#include <cmath>
#include <QTabWidget>
#include <QVariantAnimation>
#include <QGraphicsOpacityEffect>
#include <QPointer>
#include "filter-panel.hpp"
#include "row.hpp"
#include <QStyleOptionSpinBox>

#include "shared-inspector/transform-editor.hpp"
using loam_inspector::TransformState;
class PresetStore{
 QSettings settings;
 static QString key(const QString&name){return "presets/"+QString::fromLatin1(name.toUtf8().toHex());}
public:
 explicit PresetStore(const QString&p):settings(p,QSettings::IniFormat){}
 QStringList names(){settings.sync();settings.beginGroup("presets");QStringList list;for(auto k:settings.childKeys())list<<QString::fromUtf8(QByteArray::fromHex(k.toLatin1()));settings.endGroup();list.sort(Qt::CaseInsensitive);return list;}
 std::optional<TransformState> load(const QString&name){settings.sync();return TransformState::decode(settings.value(key(name)).toByteArray());}
 bool save(const QString&name,const TransformState&t){if(name.trimmed().isEmpty()||name.size()>128||!TransformState::decode(t.encode()))return false;settings.setValue(key(name),t.encode());settings.sync();return settings.status()==QSettings::NoError;}
 bool remove(const QString&name){settings.remove(key(name));settings.sync();return settings.status()==QSettings::NoError;}
};
class Inspector:public QWidget{
 PresetStore store;
 QVariantAnimation tabMotion;
 QPointer<QWidget> fadingPage;
 int motionDuration=0;
 void fadeTab(){
  finishMotion();
  auto*page=tabs->currentWidget();if(!motionDuration||!isVisible()||!page||page->graphicsEffect())return;
  fadingPage=page;auto*effect=new QGraphicsOpacityEffect(page);effect->setOpacity(.7);page->setGraphicsEffect(effect);
  tabMotion.setDuration(motionDuration);tabMotion.setStartValue(.7);tabMotion.setEndValue(1.0);tabMotion.start();
 }
 QTabWidget*tabs=nullptr;FilterPanel*filterPanel=nullptr;QListWidget*usage;
 ElidedLabel *title;QLabel*notice;
 loam_inspector::TransformEditor *editor;
 QComboBox *presets;
 GlyphButton*pin;
 QPushButton *applyButton,*discardButton;GlyphButton *savePreset,*loadPreset,*removePreset;
 bool locked=false,valid=false;
 void updateActions(){
  const bool changed=dirty();
  applyButton->setEnabled(valid&&!locked&&changed);discardButton->setEnabled(valid&&changed);
  notice->setText(!valid?"Select a source":locked?"Item is locked":changed?"Unapplied changes":"This item only");
  savePreset->setEnabled(valid);loadPreset->setEnabled(valid&&!locked&&presets->count());removePreset->setEnabled(presets->count());
 }
 void reloadPresets(const QString&name={}){
  presets->clear();presets->addItems(store.names());if(!name.isEmpty())presets->setCurrentText(name);updateActions();
 }
 static GlyphButton*iconAction(QWidget*parent,const QString&id,const QString&name,const QString&label){
  auto*b=new GlyphButton(id,parent);b->setObjectName(name);b->setToolTip(label);b->setAccessibleName(label);return b;
 }
 void compactSpacing(){
  const int h=qBound(2,themeSpacing(this,Qt::Horizontal)/2,4),v=qBound(1,themeSpacing(this,Qt::Vertical)/2,3);
  layout()->setContentsMargins(h,v,h,v);
  auto layouts=findChildren<QLayout*>();for(auto*l:layouts){
   auto*w=l->parentWidget();if(w&&(w==filterPanel||filterPanel->isAncestorOf(w)||qobject_cast<QAbstractSpinBox*>(w)||qobject_cast<QComboBox*>(w)||qobject_cast<QAbstractScrollArea*>(w)))continue;
   if(qobject_cast<QFormLayout*>(l)){auto*f=static_cast<QFormLayout*>(l);f->setHorizontalSpacing(h);f->setVerticalSpacing(v);}
   else l->setSpacing(v);
  }
 }
public:
 std::function<void()> onClose,onApply,onDiscard,onProperties,onFilters,onUsageRefresh;
 std::function<void(QString,QString)> onFilterAction;
 explicit Inspector(const QString&path,QWidget*parent=nullptr):QWidget(parent),store(path){
  auto*l=new QVBoxLayout(this);
  auto*header=new QHBoxLayout;title=new ElidedLabel("Inspector",this);auto heading=title->font();heading.setWeight(QFont::DemiBold);title->setFont(heading);header->addWidget(title,1);
  auto*properties=new GlyphButton("properties",this);properties->setObjectName("inspectorProperties");properties->setToolTip("Source properties");properties->setAccessibleName("Source properties");header->addWidget(properties);
  auto*filters=new GlyphButton("filters",this);filters->setObjectName("inspectorFilters");filters->setToolTip("Native source filters");filters->setAccessibleName("Native source filters");header->addWidget(filters);
  pin=iconAction(this,"pin","inspectorPin","Pin inspected source");pin->setCheckable(true);header->addWidget(pin);
  connect(pin,&QToolButton::toggled,this,[this](bool on){pin->setGlyph(on?"pin-filled":"pin");pin->setToolTip(on?"Unpin inspected source":"Pin inspected source");pin->setAccessibleName(pin->toolTip());});
  auto*close=iconAction(this,"close","inspectorClose","Close inspector");header->addWidget(close);l->addLayout(header);
  connect(close,&QToolButton::clicked,this,[this]{if(onClose)onClose();});
  connect(properties,&QToolButton::clicked,this,[this]{if(onProperties)onProperties();});connect(filters,&QToolButton::clicked,this,[this]{if(onFilters)onFilters();});
  tabs=new QTabWidget(this);l->addWidget(tabs,1);auto*transformPage=new QWidget(tabs);auto*tl=new QVBoxLayout(transformPage);tl->setContentsMargins(0,0,0,0);tabs->addTab(transformPage,"Transform");
  editor=new loam_inspector::TransformEditor(transformPage);tl->addWidget(editor,1);
  auto*pr=new QHBoxLayout;presets=new QComboBox(this);presets->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);presets->setMinimumContentsLength(6);pr->addWidget(presets,1);
  presets->setToolTip("Transform presets");presets->setAccessibleName("Transform presets");
  loadPreset=iconAction(this,"load","inspectorLoadPreset","Load transform preset");savePreset=iconAction(this,"save","inspectorSavePreset","Save transform preset");removePreset=iconAction(this,"trash","inspectorRemovePreset","Delete transform preset");pr->addWidget(loadPreset);pr->addWidget(savePreset);pr->addWidget(removePreset);tl->addLayout(pr);
  notice=new QLabel(this);notice->setWordWrap(true);notice->setMinimumWidth(0);notice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
  auto*actions=new QHBoxLayout;discardButton=new QPushButton("Discard",this);applyButton=new QPushButton("Apply",this);actions->addWidget(notice,1);actions->addWidget(discardButton);actions->addWidget(applyButton);tl->addLayout(actions);
  connect(applyButton,&QPushButton::clicked,this,[this]{if(onApply)onApply();});
  connect(discardButton,&QPushButton::clicked,this,[this]{if(onDiscard)onDiscard();});
  connect(loadPreset,&QToolButton::clicked,this,[this]{if(auto t=store.load(presets->currentText()))editor->setDraft(*t);});
  connect(savePreset,&QToolButton::clicked,this,[this]{
   bool ok=false;auto name=QInputDialog::getText(this,"Save transform preset","Name",QLineEdit::Normal,presets->currentText(),&ok).trimmed();if(!ok||name.isEmpty())return;
   if(store.load(name)&&QMessageBox::question(this,"Replace preset","Replace existing preset?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
   if(!store.save(name,draft()))QMessageBox::warning(this,"Unscene","Could not save preset.");reloadPresets(name);
  });
  connect(removePreset,&QToolButton::clicked,this,[this]{auto name=presets->currentText();if(!name.isEmpty()&&QMessageBox::question(this,"Delete preset","Delete this preset?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Yes){store.remove(name);reloadPresets();}});
  filterPanel=new FilterPanel(tabs);tabs->addTab(filterPanel,"Filters");
  filterPanel->onAction=[this](QString a,QString id){if(onFilterAction)onFilterAction(a,id);};
  auto*usagePage=new QWidget(tabs);auto*ul=new QVBoxLayout(usagePage);ul->setContentsMargins(0,0,0,0);
  auto*usageHeader=new QHBoxLayout;auto*hint=new QLabel("Direct scene/group instances",usagePage);hint->setWordWrap(true);hint->setToolTip("Includes collapsed branches; excludes indirect nested scenes.");usageHeader->addWidget(hint,1);
  auto*refresh=iconAction(usagePage,"refresh","inspectorRefreshUsage","Refresh usage");usageHeader->addWidget(refresh);ul->addLayout(usageHeader);
  usage=new QListWidget(usagePage);ul->addWidget(usage,1);
  tabs->addTab(usagePage,"Usage");
  connect(refresh,&QToolButton::clicked,this,[this]{if(onUsageRefresh)onUsageRefresh();});
  tabMotion.setEasingCurve(QEasingCurve::OutCubic);
  connect(&tabMotion,&QVariantAnimation::valueChanged,this,[this](const QVariant&v){if(fadingPage)if(auto*effect=qobject_cast<QGraphicsOpacityEffect*>(fadingPage->graphicsEffect()))effect->setOpacity(v.toReal());});
  connect(&tabMotion,&QVariantAnimation::finished,this,[this]{finishMotion();});
  connect(tabs,&QTabWidget::currentChanged,this,[this](int){if(onUsageRefresh)onUsageRefresh();fadeTab();});
  editor->onChanged=[this]{updateActions();};reloadPresets();compactSpacing();
 }
protected:
 void changeEvent(QEvent*e)override{QWidget::changeEvent(e);if(tabs&&filterPanel&&(e->type()==QEvent::StyleChange||e->type()==QEvent::FontChange))compactSpacing();}
public:
 void finishMotion(){tabMotion.stop();if(fadingPage){fadingPage->setGraphicsEffect(nullptr);fadingPage=nullptr;}}
 void setMotionDuration(int ms){motionDuration=ms;for(auto*b:findChildren<QToolButton*>())if(auto*g=dynamic_cast<GlyphButton*>(b))g->setMotionDuration(ms);if(!ms)finishMotion();}
 bool motionActive()const{return tabMotion.state()==QAbstractAnimation::Running;}
 void showTransform(){if(tabs->isTabEnabled(0))tabs->setCurrentIndex(0);}
 void setVisual(bool visual){tabs->setTabEnabled(0,visual);if(!visual&&tabs->currentIndex()==0)tabs->setCurrentIndex(1);}
 bool filtersVisible()const{return tabs->currentIndex()==1;}
 bool usageVisible()const{return tabs->currentIndex()==2;}
 void setFilters(const QVector<FilterEntry>&entries){filterPanel->setEntries(entries);}
 void setUsage(const QStringList&lines){usage->clear();usage->addItems(lines);}
 bool pinned()const{return pin->isChecked();}
 void unpin(){pin->setChecked(false);}
 TransformState original()const{return editor->original();}
 TransformState draft()const{return editor->draft();}
 bool dirty()const{return valid&&editor->dirty();}
 void load(const QString&name,const QString&scene,const TransformState&t,bool isLocked){
  valid=true;locked=isLocked;title->setFullText(name);title->setToolTip(name+" — "+scene);title->setAccessibleName(name+" — "+scene);editor->load(t,isLocked);updateActions();
 }
 void setLocked(bool value){locked=value;editor->setLocked(value);updateActions();}
 void invalidate(){valid=false;editor->invalidate();unpin();updateActions();}
};
