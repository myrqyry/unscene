#include "../src/inspector.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <QScrollBar>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 TransformState t; t.info.pos.x=123.5;t.info.scale.x=-1;t.info.rot=15;t.info.bounds_type=OBS_BOUNDS_SCALE_INNER;t.info.bounds.x=640;t.crop.left=12;
 auto round=TransformState::decode(t.encode());CHECK(round&&round->encode()==t.encode());
 CHECK(!TransformState::decode(QByteArray("{}")));
 QTemporaryDir tmp;CHECK(tmp.isValid());PresetStore store(tmp.filePath("presets.ini"));
 CHECK(store.save("Wide / test",t));CHECK(store.names()==QStringList{"Wide / test"});
 {PresetStore reloaded(tmp.filePath("presets.ini"));CHECK(reloaded.load("Wide / test")->encode()==t.encode());}
 Inspector panel(tmp.filePath("presets.ini"));panel.show();panel.load("Image","Scene",t,false);
 auto*pos=panel.findChild<QDoubleSpinBox*>("positionX");CHECK(pos&&pos->value()==123.5);
 CHECK(!panel.dirty());pos->setValue(321);CHECK(panel.dirty());CHECK(panel.draft().info.pos.x==321);
 CHECK(panel.draft().info.scale.x==-1&&panel.draft().crop.left==12);
 panel.load("Image","Scene",t,true);CHECK(!panel.dirty()&&!pos->isEnabled());
 t.info.scale.y=0.000000123456f;panel.load("Image","Scene",t,false);CHECK(!panel.dirty());pos->setValue(456);CHECK(panel.draft().info.scale.y==t.info.scale.y);
 auto*properties=panel.findChild<QToolButton*>("inspectorProperties");auto*filters=panel.findChild<QToolButton*>("inspectorFilters");
 CHECK(properties&&filters&&properties->isVisible()&&filters->isVisible());
 int calls=0;panel.onProperties=[&]{++calls;};panel.onFilters=[&]{++calls;};properties->click();filters->click();CHECK(calls==2);
 auto*pin=panel.findChild<QToolButton*>("inspectorPin");auto*close=panel.findChild<QToolButton*>("inspectorClose");
 CHECK(pin&&close&&pin->isCheckable()&&!pin->accessibleName().isEmpty());
 pin->click();CHECK(panel.pinned());panel.unpin();CHECK(!panel.pinned());
 int closed=0;panel.onClose=[&]{++closed;};close->click();CHECK(closed==1);
 for(auto name:{"inspectorLoadPreset","inspectorSavePreset","inspectorRemovePreset","inspectorRefreshUsage"}){
  auto*b=panel.findChild<QToolButton*>(name);CHECK(b&&!b->accessibleName().isEmpty()&&!b->toolTip().isEmpty());
 }
 auto*area=panel.findChild<QScrollArea*>("transformScroll");CHECK(area);
 panel.resize(300,370);app.processEvents();
 CHECK(panel.width()==300);qInfo("native-font transform minimum=%d viewport=%d",area->widget()->minimumSizeHint().width(),area->viewport()->width());CHECK(area->widget()->minimumSizeHint().width()<=area->viewport()->width());
 // A wider native font/style must not force the compact transform form
 // outside its viewport. Keep the numeric range and accessible fields.
 auto originalFont=panel.font();auto wideFont=originalFont;wideFont.setPixelSize(30);panel.setFixedWidth(300);panel.setFont(wideFont);for(int i=0;i<4;++i)app.processEvents();
 qInfo("wide-font transform minimum=%d viewport=%d",area->widget()->minimumSizeHint().width(),area->viewport()->width());
 CHECK(area->widget()->minimumSizeHint().width()<=area->viewport()->width());
 CHECK(area->horizontalScrollBar()->maximum()==0);
 auto*pair=static_cast<QBoxLayout*>(pos->parentWidget()->layout());
 const auto pairNeed=pair->itemAt(0)->minimumSize().width()+pair->spacing()+pair->itemAt(1)->minimumSize().width();
 const auto margins=area->widget()->layout()->contentsMargins();
 const auto available=area->viewport()->width()-margins.left()-margins.right();
 CHECK(pair->direction()==(pairNeed>available?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight));
 // Exercise a still narrower viewport with the same native font. The
 // form must be able to wrap labels independently of the numeric pairs.
 panel.setFixedWidth(250);for(int i=0;i<6;++i)app.processEvents();
 qInfo("narrow wide-font transform minimum=%d viewport=%d",area->widget()->minimumSizeHint().width(),area->viewport()->width());
 CHECK(area->widget()->minimumSizeHint().width()<=area->viewport()->width());
 CHECK(area->horizontalScrollBar()->maximum()==0);
 auto*form=static_cast<QFormLayout*>(area->widget()->layout());
 auto*cropLabel=qobject_cast<QLabel*>(form->itemAt(7,QFormLayout::LabelRole)->widget());
 auto*cropCheck=qobject_cast<QCheckBox*>(form->itemAt(7,QFormLayout::FieldRole)->widget());
 CHECK(cropLabel&&cropCheck&&cropLabel->buddy()==cropCheck&&cropCheck->accessibleName()=="Crop to bounds");
 CHECK(cropLabel->text()==cropCheck->accessibleName());
 const bool beforeCrop=cropCheck->isChecked();
 QMouseEvent release(QEvent::MouseButtonRelease,QPointF(cropLabel->rect().center()),QPointF(cropLabel->mapToGlobal(cropLabel->rect().center())),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
 QApplication::sendEvent(cropLabel,&release);CHECK(cropCheck->isChecked()!=beforeCrop);cropCheck->setChecked(beforeCrop);
 panel.setFixedWidth(300);
 panel.setFont(originalFont);panel.setMinimumWidth(0);panel.setMaximumWidth(QWIDGETSIZE_MAX);for(int i=0;i<4;++i)app.processEvents();
 CHECK(pair->direction()==QBoxLayout::LeftToRight);CHECK(pos->accessibleName()=="Position X");
 auto*type=panel.findChild<QComboBox*>("boundsType");auto*width=panel.findChild<QDoubleSpinBox*>("boundsX");
 CHECK(type&&width&&width->isVisible());
 const auto originalBounds=width->value();
 type->setCurrentIndex(type->findData(int(OBS_BOUNDS_NONE)));app.processEvents();CHECK(!width->isVisible());
 type->setCurrentIndex(type->findData(int(OBS_BOUNDS_SCALE_INNER)));app.processEvents();CHECK(width->isVisible()&&width->value()==originalBounds);
 auto*tabs=panel.findChild<QTabWidget*>();CHECK(tabs);panel.setMotionDuration(150);
 tabs->setCurrentIndex(1);CHECK(panel.motionActive()&&tabs->currentWidget()->graphicsEffect());
 tabs->setCurrentIndex(2);CHECK(!tabs->widget(1)->graphicsEffect()&&panel.motionActive());
 panel.setMotionDuration(0);CHECK(!panel.motionActive()&&!tabs->currentWidget()->graphicsEffect());
 CHECK(panel.dirty()&&panel.draft().info.pos.x==456);
 CHECK(store.remove("Wide / test"));CHECK(store.names().isEmpty());
 return 0;
}
