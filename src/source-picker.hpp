#pragma once
#include "theme.hpp"
#include "shared-qt/popup-geometry.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QLineEdit>
#include <QTabBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QToolButton>
#include <QCheckBox>
#include <QComboBox>
#include <QStackedWidget>
#include <QLabel>
#include <QVector>
#include <QSet>
#include <QIcon>
#include <QScreen>
#include <QGuiApplication>
#include <QSignalBlocker>
#include <QShortcut>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QTimer>
#include <QHash>
#include <functional>
#include <algorithm>

struct SourceChoice {QString id,label;bool create=false;QIcon icon;QString type;bool customArtwork=false;bool fullColorArtwork=false;};
// Use the clicked row/control's screen and vertical position. Prefer space
// beside the dock, not a fixed bottom corner or the main window's monitor.
inline QRect sourcePickerRect(const QRect&work,const QRect&dock,const QRect&anchor={},QSize requested={380,400}){
 if(work.isEmpty())return {};
 const QRect target=anchor.isValid()?anchor:dock;
 const int gap=8;
 const QSize size=loam::qt::fitPopupSize(requested,work,gap);
 const int w=size.width(),h=size.height();
 const int rightRoom=work.right()-dock.right()-gap,leftRoom=dock.left()-work.left()-gap;
 int x,y=target.top();
 if(rightRoom>=w||leftRoom>=w){
  const bool right=rightRoom>=w&&(leftRoom<w||rightRoom>=leftRoom);
  x=right?dock.right()+gap:dock.left()-w-gap;
 }else{
  // Wide docks: stay near the initiating control and prefer a clear
  // vertical side rather than covering it or spilling onto another screen.
  x=target.right()-w+1;
  const int below=work.bottom()-target.bottom()-gap,above=target.top()-work.top()-gap;
  y=loam::qt::preferPositiveSide(below,above,h)?target.bottom()+gap:target.top()-h-gap;
 }
 return QRect(loam::qt::clampPopupOrigin(QPoint(x,y),size,work),size);
}
inline QRect sourceAnchorRect(const QWidget*w){return w?QRect(w->mapToGlobal(QPoint()),w->size()):QRect{};}
inline QRect sourcePickerWork(QWidget*owner,const QRect&anchor){
 if(!owner)return {};
 auto*screen=QGuiApplication::screenAt(anchor.center());
 if(!screen)screen=owner->screen();
 return screen?screen->availableGeometry():sourceAnchorRect(owner);
}
inline void placeSourceDialog(QDialog&dialog,QWidget*owner,const QRect&anchor){
 if(!owner)return;
 const auto dock=sourceAnchorRect(owner),target=anchor.isValid()?anchor:dock;
 const auto work=sourcePickerWork(owner,target);
 dialog.adjustSize();
 // Reserve space for native titlebar and borders on decorated dialogs.
 const auto inset=work.adjusted(8,36,-8,-8);
 const auto rect=sourcePickerRect(inset.isValid()?inset:work,dock,target,dialog.size());
 if(rect.isValid()){dialog.resize(rect.size());dialog.move(rect.topLeft());}
}
// Only source-category glyphs are monochrome. Full-color artwork stays
// unchanged even when Qt asks for Selected/Disabled icon variants.
class SourcePickerInkDelegate final:public QStyledItemDelegate{
 mutable QHash<QString,QIcon> cache;
public:
 static constexpr int FullColorRole=Qt::UserRole+2;
 explicit SourcePickerInkDelegate(QObject*parent):QStyledItemDelegate(parent){}
 void paint(QPainter*p,const QStyleOptionViewItem&option,const QModelIndex&index)const override{
  QStyleOptionViewItem opt(option);initStyleOption(&opt,index);
  if(!opt.icon.isNull()&&!opt.decorationSize.isEmpty()){
   const bool picture=index.data(FullColorRole).toBool();
   const auto group=!(opt.state&QStyle::State_Enabled)?QPalette::Disabled:
       (opt.state&QStyle::State_Active)?QPalette::Active:QPalette::Inactive;
   const auto role=opt.state&QStyle::State_Selected?QPalette::HighlightedText:QPalette::Text;
   const auto ink=opt.palette.color(group,role);
   const auto dpr=p->device()->devicePixelRatioF();
   const auto size=opt.decorationSize;
   const auto key=QString("%1:%2:%3:%4:%5").arg(opt.icon.cacheKey()).arg(size.width()).arg(size.height()).arg(dpr,0,'f',3).arg(picture?QStringLiteral("picture"):ink.name(QColor::HexArgb));
   auto it=cache.constFind(key);
   if(it==cache.cend()){
    auto pix=opt.icon.pixmap(size,dpr,QIcon::Normal);
    if(!picture)pix=unscene_dockicons::tint(pix,ink);
    if(!pix.isNull()){
     QIcon rendered;for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled})rendered.addPixmap(pix,mode);
     if(cache.size()>=256)cache.clear();
     cache.insert(key,rendered);it=cache.constFind(key);
    }
   }
   if(it!=cache.cend())opt.icon=it.value();
  }
  const auto*style=opt.widget?opt.widget->style():QApplication::style();
  style->drawControl(QStyle::CE_ItemViewItem,&opt,p,opt.widget);
 }
};
class SourcePicker:public QDialog {
 QVector<SourceChoice> existing,types;
 QLineEdit*filter;
 QListWidget*list,*existingList;
 QTabBar*tabs;
 QComboBox*typeFilter;
 QStackedWidget*pages;
 QCheckBox*visible;
 QPushButton*add;
 QLabel*empty;
 std::function<QHash<QString,QPixmap>(QWidget*,const QStringList&)> thumbnailProvider;
 std::function<void(SourceChoice&)> artworkProvider;
 QHash<QString,int> existingIndex;
 QSet<QString> artworkLoaded;
 QTimer thumbnailTimer;
 static void compact(QListWidget*w,QSize icons){
  w->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);w->setMinimumSize(0,0);
  w->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
  w->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);w->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  w->setTextElideMode(Qt::ElideRight);w->setIconSize(icons);w->setUniformItemSizes(true);w->setSpacing(0);
  w->setStyleSheet("QListWidget::item {padding: 2px 5px; min-height: 18px;}");
  w->setItemDelegate(new SourcePickerInkDelegate(w));
 }
 static void sort(QVector<SourceChoice>&values){
  std::stable_sort(values.begin(),values.end(),[](const auto&a,const auto&b){return QString::localeAwareCompare(a.label,b.label)<0;});
 }
 static QListWidgetItem* append(QListWidget*w,const SourceChoice&v,int height){
  auto*i=new QListWidgetItem(v.icon,v.label,w);i->setData(Qt::UserRole,v.id);i->setData(SourcePickerInkDelegate::FullColorRole,v.fullColorArtwork);i->setToolTip(v.label);
  i->setSizeHint(QSize(0,qMax(height,w->fontMetrics().height()+6)));return i;
 }
 void updateSelection(){add->setEnabled(!existingList->selectedItems().isEmpty());}
 void populateExisting(){
  QSet<QString> selected;for(auto*i:existingList->selectedItems())selected.insert(i->data(Qt::UserRole).toString());
  const QSignalBlocker block(existingList);existingList->clear();
  const auto type=typeFilter->currentData().toString(),query=filter->text().trimmed();
  for(const auto&v:existing){
   if((!type.isEmpty()&&v.type!=type)||!v.label.contains(query,Qt::CaseInsensitive))continue;
   auto*i=append(existingList,v,44);i->setSelected(selected.contains(v.id));
  }
  // Filtering never retains hidden selections. A sole match is convenient
  // to add with Enter; multiple matches require explicit selection.
  if(existingList->count()==1&&existingList->selectedItems().isEmpty())existingList->item(0)->setSelected(true);
  empty->setVisible(!existingList->count());updateSelection();
 }
public:
 SourcePicker(const QString&target,QVector<SourceChoice>e,QVector<SourceChoice>t,QWidget*parent,const QRect&anchor={}):QDialog(parent),existing(std::move(e)),types(std::move(t)){
  setWindowTitle("Add Source");resize(380,400);
  if(parent){setWindowFlags(Qt::Popup|Qt::FramelessWindowHint);setWindowModality(Qt::WindowModal);}
  auto*l=new QVBoxLayout(this);l->setContentsMargins(6,4,6,6);l->setSpacing(4);l->setSizeConstraint(QLayout::SetNoConstraint);
  // Like Aftermarket, begin directly with the mode tabs. Keep the
  // destination available to accessibility tools without a title strip.
  setAccessibleName("Add source — "+target);
  tabs=new QTabBar(this);tabs->setObjectName("sourceMode");tabs->addTab("Add new");tabs->addTab("Add existing");tabs->setExpanding(true);tabs->setDrawBase(false);l->addWidget(tabs);
  pages=new QStackedWidget(this);pages->setMinimumSize(0,0);pages->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);l->addWidget(pages,1);
  list=new QListWidget(pages);list->setObjectName("sourceChoices");compact(list,{16,16});sort(types);
  for(const auto&v:types)append(list,v,22);
  pages->addWidget(list);
  auto*page=new QWidget(pages);auto*layout=new QVBoxLayout(page);layout->setContentsMargins(0,0,0,0);layout->setSpacing(4);
  typeFilter=new QComboBox(page);typeFilter->setObjectName("sourceExistingType");typeFilter->setAccessibleName("Existing source type");
  typeFilter->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);typeFilter->addItem("All source types",QString{});
  sort(existing);QSet<QString> present;
  for(int i=0;i<existing.size();++i){present.insert(existing[i].type);existingIndex.insert(existing[i].id,i);}
  for(const auto&v:types)if(!v.type.isEmpty()&&present.remove(v.type))typeFilter->addItem(v.icon,v.label,v.type);
  QStringList remaining=present.values();remaining.sort(Qt::CaseInsensitive);for(const auto&type:remaining)if(!type.isEmpty())typeFilter->addItem(type,type);
  layout->addWidget(typeFilter);
  filter=new QLineEdit(page);filter->setObjectName("sourceFilter");filter->setPlaceholderText("Filter by source name");filter->setClearButtonEnabled(true);filter->setAccessibleName("Filter existing sources");layout->addWidget(filter);
  existingList=new QListWidget(page);existingList->setObjectName("sourceExistingChoices");compact(existingList,{64,36});existingList->setSelectionMode(QAbstractItemView::MultiSelection);layout->addWidget(existingList,1);
  empty=new QLabel("No matching sources",page);empty->setAlignment(Qt::AlignCenter);layout->addWidget(empty);
  add=new QPushButton("Add existing",page);add->setObjectName("sourceAddExisting");layout->addWidget(add);
  pages->addWidget(page);
  visible=new QCheckBox("Make source visible",this);visible->setObjectName("sourceVisible");visible->setChecked(true);l->addWidget(visible);
  connect(tabs,&QTabBar::currentChanged,this,[this](int index){pages->setCurrentIndex(index);if(index==1){populateExisting();filter->setFocus();}else list->setFocus();});
  connect(filter,&QLineEdit::textChanged,this,[this]{if(tabs->currentIndex()==1)populateExisting();});
  connect(typeFilter,&QComboBox::currentIndexChanged,this,[this]{if(tabs->currentIndex()==1)populateExisting();});
  connect(existingList,&QListWidget::itemSelectionChanged,this,[this]{updateSelection();});
  auto create=[this](QListWidgetItem*i){if(!i||tabs->currentIndex()!=0)return;list->setCurrentItem(i);accept();};
  connect(list,&QListWidget::itemClicked,this,create);
  for(auto key:{Qt::Key_Return,Qt::Key_Enter}){
   auto*shortcut=new QShortcut(QKeySequence(key),list);shortcut->setContext(Qt::WidgetShortcut);connect(shortcut,&QShortcut::activated,this,[this,create]{create(list->currentItem());});
  }
  connect(add,&QPushButton::clicked,this,[this]{if(!choices().isEmpty())accept();});
  connect(filter,&QLineEdit::returnPressed,this,[this]{if(add->isEnabled())add->click();});
  if(list->count())list->setCurrentRow(0);add->setEnabled(false);empty->hide();list->setFocus();
  thumbnailTimer.setInterval(150);
  connect(&thumbnailTimer,&QTimer::timeout,this,[this]{refreshThumbnails();});
  thumbnailTimer.start();

  if(parent){
   const auto dock=sourceAnchorRect(parent),target=anchor.isValid()?anchor:dock;
   setGeometry(sourcePickerRect(sourcePickerWork(parent,target),dock,target));
  }
 }
 void setThumbnailProvider(std::function<QHash<QString,QPixmap>(QWidget*,const QStringList&)> provider){thumbnailProvider=std::move(provider);}
 void setExistingArtworkProvider(std::function<void(SourceChoice&)> provider){artworkProvider=std::move(provider);artworkLoaded.clear();}
 void refreshThumbnails(){
  if((!thumbnailProvider&&!artworkProvider)||!isVisible()||tabs->currentIndex()!=1||!existingList->isVisible())return;
  const auto area=existingList->viewport()->rect();
  // Rows have uniform height, zero spacing and pixel scrolling. Start at
  // the top visible index rather than scanning all offscreen sources.
  const auto first=existingList->indexAt(QPoint(area.center().x(),area.top()));
  QList<QListWidgetItem*> visibleItems;
  QStringList ids;
  int visited=0;
  if(first.isValid())for(int i=first.row();i<existingList->count()&&visited<32;++i){
   auto*item=existingList->item(i);
   const auto rect=existingList->visualItemRect(item);
   if(rect.top()>area.bottom())break;
   if(item->isHidden()||!area.intersects(rect))continue;
   ++visited;
   const auto id=item->data(Qt::UserRole).toString();
   const int index=existingIndex.value(id,-1);if(index<0)continue;
   auto&choice=existing[index];
   if(artworkProvider&&!artworkLoaded.contains(id)){
    artworkProvider(choice);artworkLoaded.insert(id);
    item->setData(SourcePickerInkDelegate::FullColorRole,choice.fullColorArtwork);
    item->setIcon(choice.icon);
   }
   if(!choice.customArtwork){ids.append(id);visibleItems.append(item);}
  }
  // Even an empty request releases the previous consumer's warming lease.
  if(!thumbnailProvider)return;
  const auto images=thumbnailProvider(existingList,ids);
  for(auto*item:visibleItems){
   const auto pix=images.value(item->data(Qt::UserRole).toString());
   if(!pix.isNull()&&item->data(Qt::UserRole+1).toLongLong()!=pix.cacheKey()){
    item->setData(Qt::UserRole+1,pix.cacheKey());item->setData(SourcePickerInkDelegate::FullColorRole,true);item->setIcon(QIcon(pix));
   }
  }
 }
 QVector<SourceChoice> choices()const{
  QVector<SourceChoice> out;
  auto appendChoice=[&](QListWidgetItem*i,const QVector<SourceChoice>&values){
   if(!i)return;const auto id=i->data(Qt::UserRole).toString();
   for(const auto&v:values)if(v.id==id){out.append(v);break;}
  };
  if(tabs->currentIndex()==0)appendChoice(list->currentItem(),types);
  else for(int i=0;i<existingList->count();++i)if(existingList->item(i)->isSelected())appendChoice(existingList->item(i),existing);
  return out;
 }
 SourceChoice choice()const{const auto all=choices();return all.isEmpty()?SourceChoice{}:all.first();}
 bool initialVisibility()const{return visible->isChecked();}
};
