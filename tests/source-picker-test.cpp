#include "../src/source-picker.hpp"
#include <QApplication>
#include <QStyleOptionViewItem>
#include <QPainter>
#include "widget-events.hpp"
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 QPixmap glyph(16,16);glyph.fill(Qt::transparent);
 {QPainter p(&glyph);p.fillRect(3,3,10,10,Qt::blue);}
 SourcePicker inkPicker("Scene",{},{{"color","Color",true,QIcon(glyph),"color"}},nullptr);
 auto*inkList=inkPicker.findChild<QListWidget*>("sourceChoices");
 auto pal=inkList->palette();pal.setColor(QPalette::Text,QColor("#a52a72"));pal.setColor(QPalette::HighlightedText,QColor("#174a80"));inkList->setPalette(pal);
 auto paintIcon=[](QListWidget*w,int row,bool selected,QColor ink){
  QImage im(240,44,QImage::Format_ARGB32_Premultiplied);im.fill(Qt::transparent);
  QStyleOptionViewItem opt;opt.initFrom(w);opt.rect=im.rect();opt.widget=w;opt.decorationSize=w->iconSize();opt.palette=w->palette();
  opt.state=QStyle::State_Active|QStyle::State_Enabled;
  if(selected)opt.state|=QStyle::State_Selected;
  QPainter p(&im);w->itemDelegate()->paint(&p,opt,w->model()->index(row,0));p.end();
  int solid=0;for(int y=0;y<im.height();++y)for(int x=0;x<24;++x)solid+=im.pixelColor(x,y)==ink;
  return solid>8;
 };
 CHECK(paintIcon(inkList,0,false,QColor("#a52a72")));
 CHECK(paintIcon(inkList,0,true,QColor("#174a80")));
 pal.setColor(QPalette::Text,QColor("#229966"));inkList->setPalette(pal);
 CHECK(paintIcon(inkList,0,false,QColor("#229966")));
 CHECK(inkList->item(0)->icon().pixmap(16,16).toImage().pixelColor(8,8)==QColor(Qt::blue));
 SourcePicker picker("Gameplay",{{"uuid-1","Camera",false,{},"camera"},{"uuid-2","Image",false,{},"image"},{"uuid-3","Image 2",false,{},"image"}},{{"image_source","Image",true,{},"image"},{"camera","Camera",true,{},"camera"}},nullptr);
 picker.show();app.processEvents();
 auto*filter=picker.findChild<QLineEdit*>("sourceFilter");
 auto*list=picker.findChild<QListWidget*>("sourceChoices");
 auto*tabs=picker.findChild<QTabBar*>("sourceMode");
 auto*types=picker.findChild<QComboBox*>("sourceExistingType");
 auto*existing=picker.findChild<QListWidget*>("sourceExistingChoices");
 auto*visible=picker.findChild<QCheckBox*>("sourceVisible");
 auto*add=picker.findChild<QPushButton*>("sourceAddExisting");
 CHECK(filter&&list&&tabs&&types&&existing&&visible&&add);
 CHECK(picker.layout()->itemAt(0)->widget()==tabs);
 for(auto*b:picker.findChildren<QToolButton*>())CHECK(b->toolTip()!="Close Add Source");
 QWidget owner;owner.resize(280,560);owner.show();app.processEvents();
 SourcePicker dismiss("Scene",{},{{"color","Color",true,{},"color"}},&owner);
 dismiss.show();app.processEvents();
 CHECK(dismiss.windowFlags().testFlag(Qt::FramelessWindowHint));
 QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
 QApplication::sendEvent(&dismiss,&escape);CHECK(!dismiss.isVisible()&&dismiss.result()==QDialog::Rejected);

 CHECK(tabs->currentIndex()==0&&tabs->tabText(0)=="Add new"&&list->count()==2);
 CHECK(visible->isChecked()&&picker.initialVisibility());
 list->setCurrentRow(0);CHECK(picker.choice().create);
 tabs->setCurrentIndex(1);CHECK(existing->count()==3);
 QStringList requested;QPixmap snapshot(96,54);snapshot.fill(Qt::red);
 picker.setThumbnailProvider([&](QWidget*,const QStringList&ids){
  requested=ids;QHash<QString,QPixmap> result;if(ids.contains("uuid-2"))result.insert("uuid-2",snapshot);return result;
 });
 picker.refreshThumbnails();
 CHECK(requested.contains("uuid-2")&&existing->item(1)->icon().pixmap(64,36).toImage().pixelColor(32,18)==QColor(Qt::red));
 CHECK(paintIcon(existing,1,true,Qt::red));
 filter->setText("Image 2");picker.refreshThumbnails();
 CHECK(requested==QStringList{"uuid-3"});filter->clear();

 types->setCurrentIndex(types->findData("image"));CHECK(existing->count()==2);
 existing->item(0)->setSelected(true);existing->item(1)->setSelected(true);
 CHECK(picker.choices().size()==2&&add->isEnabled());
 filter->setText("Image 2");CHECK(existing->count()==1&&picker.choices().size()==1&&picker.choice().id=="uuid-3");
 filter->setText("missing");CHECK(existing->count()==0&&!add->isEnabled()&&picker.choice().id.isEmpty());
 visible->setChecked(false);CHECK(!picker.initialVisibility());
 filter->clear();existing->item(0)->setSelected(true);existing->item(1)->setSelected(true);
 add->click();CHECK(picker.result()==QDialog::Accepted&&picker.choices().size()==2);
 SourcePicker create("Scene",{},{{"color","Color",true,{},"color"}},nullptr);
 create.show();app.processEvents();
 auto*newList=create.findChild<QListWidget*>("sourceChoices");
 CHECK(newList&&newList->count()==1);
 auto point=newList->visualItemRect(newList->item(0)).center();
 QMouseEvent press(QEvent::MouseButtonPress,QPointF(point),QPointF(newList->viewport()->mapToGlobal(point)),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(newList->viewport(),&press);
 QMouseEvent release(QEvent::MouseButtonRelease,QPointF(point),QPointF(newList->viewport()->mapToGlobal(point)),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
 QApplication::sendEvent(newList->viewport(),&release);
 CHECK(create.result()==QDialog::Accepted&&create.choice().id=="color");
 // Artwork must not load on Add new, nor scan/decode offscreen entries.
 QVector<SourceChoice> many;
 for(int i=0;i<1000;++i)many.append({QString::number(i),QString("Source %1").arg(i,4,10,QChar('0')),false,{},"image"});
 SourcePicker lazy("Scene",many,{{"image_source","Image",true,{},"image"}},nullptr);
 lazy.resize(380,400);lazy.show();app.processEvents();
 auto*lazyTabs=lazy.findChild<QTabBar*>("sourceMode");
 auto*lazyList=lazy.findChild<QListWidget*>("sourceExistingChoices");
 QHash<QString,int> loads;QStringList capture;
 QPixmap custom(36,36);custom.fill(Qt::green);
 lazy.setExistingArtworkProvider([&](SourceChoice&choice){
  ++loads[choice.id];
  if(choice.id=="0"){choice.icon=QIcon(custom);choice.customArtwork=true;choice.fullColorArtwork=true;}
 });
 lazy.setThumbnailProvider([&](QWidget*,const QStringList&ids){capture=ids;return QHash<QString,QPixmap>{{"0",snapshot}};});
 lazy.refreshThumbnails();CHECK(loads.isEmpty()&&capture.isEmpty()&&lazyList->count()==0);
 lazyTabs->setCurrentIndex(1);app.processEvents();lazy.refreshThumbnails();
 CHECK(loads.contains("0")&&loads.size()<32&&!loads.contains("999"));
 CHECK(!capture.contains("0")&&capture.contains("1"));
 CHECK(lazyList->item(0)->icon().pixmap(36,36).toImage().pixelColor(18,18)==QColor(Qt::green));
 CHECK(paintIcon(lazyList,0,true,Qt::green));
 const auto firstLoads=loads;lazy.refreshThumbnails();CHECK(loads==firstLoads);
 lazyList->scrollToBottom();app.processEvents();lazy.refreshThumbnails();
 CHECK(loads.contains("999")&&capture.contains("999")&&loads.size()<64);
 for(auto count:loads)CHECK(count==1);
 lazyList->scrollToTop();app.processEvents();lazy.refreshThumbnails();
 CHECK(loads.value("0")==1);
 auto*lazyFilter=lazy.findChild<QLineEdit*>("sourceFilter");
 lazyFilter->setText("Source 0000");app.processEvents();lazy.refreshThumbnails();
 CHECK(lazyList->count()==1&&lazy.choice().id=="0"&&lazy.choice().customArtwork&&loads.value("0")==1);
 CHECK(lazyList->item(0)->icon().pixmap(36,36).toImage().pixelColor(18,18)==QColor(Qt::green));
 lazy.hide();lazyFilter->clear();const auto beforeHide=loads;lazy.refreshThumbnails();CHECK(loads==beforeHide);

 const QRect work(-500,20,500,320),dock(-490,30,180,250);
 const auto rect=sourcePickerRect(work,dock);
 CHECK(work.contains(rect)&&rect.width()<=380&&rect.height()<=400);
 // A left-side dock near the top must not drag a scene-row popup to the bottom.
 const QRect stacked(905,2160,1920,1080),left(915,2180,270,990),anchor(1140,2220,22,22);
 const auto top=sourcePickerRect(stacked,left,anchor);
 CHECK(stacked.contains(top)&&top.left()>=left.right()&&qAbs(top.top()-anchor.top())<=8);
 const QRect right(2520,2180,290,990),bottom(2760,3140,22,22);
 const auto edge=sourcePickerRect(stacked,right,bottom);
 CHECK(stacked.contains(edge)&&edge.right()<=right.left()&&edge.bottom()>=bottom.bottom());
 // A very wide dock cannot force a popup off-screen or onto another monitor.
 const auto wide=sourcePickerRect(QRect(-700,-500,600,480),QRect(-690,-490,580,460),QRect(-410,-460,20,20));
 CHECK(QRect(-700,-500,600,480).contains(wide)&&wide.top()>=-440);
 const QRect tiny(-3,-2,3,2);
 CHECK(tiny.contains(sourcePickerRect(tiny,tiny))&&sourcePickerRect(tiny,tiny).size()==QSize(1,1));
 CHECK(sourcePickerRect({},dock).isEmpty());
 // If both horizontal sides fit, retain Unscene's larger-side preference,
 // rather than the command center's below-first policy.
 const QRect broad(-1000,50,1000,500), middle(-600,60,300,400), trigger(-510,90,20,20);
 const auto beside=sourcePickerRect(broad,middle,trigger,QSize(150,120));
 CHECK(broad.contains(beside)&&beside.right()<middle.left()&&beside.top()==trigger.top());


 return 0;
}
