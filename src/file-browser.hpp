#pragma once
#include <QWidget>
#include <QFileSystemModel>
#include <QTreeView>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QLabel>
#include <QMenu>
#include <functional>
#include "theme.hpp"
#include "file-thumbnails.hpp"
#include "file-folder-shortcuts.hpp"

// A read-only filesystem explorer. The model's own worker enumerates
// directories; nothing traverses the disk from an OBS frame callback.
class FileBrowser final:public QWidget{
 file_thumbnails::Model *model;
 QTimer thumbnailTimer;
 FileFolderShortcuts shortcuts;
 QMenu *shortcutMenu=nullptr;
 GlyphButton *savedFolders=nullptr;
 QTreeView *tree;
 QLineEdit *path;
 QLabel *status;
 QPushButton *add=nullptr;
 QStringList history;
 int position=-1;
 GlyphButton *back,*forward,*up;
 QString selectedFile() const{
  const auto i=tree->currentIndex();
  const auto f=model->fileInfo(i);
  return i.isValid()&&f.isFile()&&f.isReadable()?f.absoluteFilePath():QString();
 }
 void navigate(const QString &value,bool record=true){
  QString raw=value.trimmed();if(raw=="~")raw=QDir::homePath();else if(raw.startsWith("~/"))raw=QDir::homePath()+raw.mid(1);
  const QString directory=raw.isEmpty()?QString():QDir::cleanPath(QDir::fromNativeSeparators(raw));
  if(!directory.isEmpty()&&(!QFileInfo(directory).isDir()||!QFileInfo(directory).isReadable())){
   status->setText("Folder is unavailable.");path->setText(QDir::toNativeSeparators(model->rootPath()));return;
  }
  const auto root=directory.isEmpty()?QString():QFileInfo(directory).absoluteFilePath();
  if(record&&(position<0||history.value(position)!=root)){
   while(history.size()>position+1)history.removeLast();
   history.append(root);if(history.size()>64)history.removeFirst();position=history.size()-1;
  }
  model->cancel();tree->setRootIndex(model->setRootPath(root));path->setText(QDir::toNativeSeparators(root));status->clear();
  back->setEnabled(position>0);forward->setEnabled(position+1<history.size());up->setEnabled(!root.isEmpty());
  tree->clearSelection();tree->setCurrentIndex({});add->setEnabled(false);
 }
 void saveFolder(const QString&folder){
  if(shortcuts.add(folder))status->setText("Folder shortcut saved.");
  else status->setText("Could not save folder shortcut (storage error or 64-folder limit).");
 }
 void removeFolder(const QString&folder){
  if(shortcuts.remove(folder))status->setText("Folder shortcut removed.");
  else status->setText("Could not remove folder shortcut.");
 }
 void showShortcuts(){
  delete shortcutMenu;
  shortcutMenu=new QMenu(this);shortcutMenu->setObjectName("unscene-file-favorites-menu");
  const auto current=model->rootPath();
  auto*pin=shortcutMenu->addAction("Save current folder");pin->setObjectName("unscene-file-favorite-add");
  pin->setEnabled(!current.isEmpty()&&!shortcuts.contains(current)&&shortcuts.entries().size()<64);
  connect(pin,&QAction::triggered,this,[this,current]{saveFolder(current);});
  shortcutMenu->addSeparator();
  if(shortcuts.entries().isEmpty()){auto*empty=shortcutMenu->addAction("No saved folders");empty->setEnabled(false);}
  for(const auto&folder:shortcuts.entries()){
   auto*action=shortcutMenu->addAction(QDir::toNativeSeparators(folder).replace("&","&&"));
   action->setObjectName("unscene-file-favorite-open");action->setData(folder);
   connect(action,&QAction::triggered,this,[this,folder]{navigate(folder);});
  }
  if(!shortcuts.entries().isEmpty()){
   shortcutMenu->addSeparator();auto*remove=shortcutMenu->addMenu("Remove saved folder");
   for(const auto&folder:shortcuts.entries()){
    auto*action=remove->addAction(QDir::toNativeSeparators(folder).replace("&","&&"));
    action->setObjectName("unscene-file-favorite-remove");action->setData(folder);
    connect(action,&QAction::triggered,this,[this,folder]{removeFolder(folder);});
   }
  }
  shortcutMenu->popup(savedFolders->mapToGlobal(QPoint(0,savedFolders->height())));
 }
 void updateAddIcon(){
  if(!add)return;
  auto icon=unscene_dockicons::nativeAction("plus",add);
  if(icon.isNull())icon=QIcon(glyphPixmap("plus",add->palette().color(QPalette::ButtonText),16,add->devicePixelRatioF()));
  add->setIcon(icon);
 }
 void addSelected(const QRect&anchor){const auto file=selectedFile();if(!file.isEmpty()&&onAdd)onAdd(file,anchor);}
public:
 std::function<void(QString,QRect)> onAdd;
 explicit FileBrowser(QWidget *parent=nullptr,const QString&shortcutSettings={}):QWidget(parent),shortcuts(shortcutSettings){
  setObjectName("unscene-file-browser");
  auto*l=new QVBoxLayout(this);l->setContentsMargins(0,0,0,0);l->setSpacing(3);
  auto*nav=new QHBoxLayout;
  auto make=[&](const QString&glyph,const QString&tip){auto*b=new GlyphButton(glyph,this);b->setToolTip(tip);b->setAccessibleName(tip);nav->addWidget(b);return b;};
  back=make("right","Back");back->setAngle(180);forward=make("right","Forward");up=make("up","Parent folder");
  auto*home=make("folder","Home folder");auto*computer=make("screen","Computer / drives");auto*browse=make("more","Choose folder…");
  savedFolders=make("star","Saved folders");savedFolders->setObjectName("unscene-file-favorites");
  connect(savedFolders,&QToolButton::clicked,this,[this]{showShortcuts();});
  nav->addStretch();l->addLayout(nav);
  path=new QLineEdit(this);path->setObjectName("unscene-file-path");path->setAccessibleName("Folder location");path->setPlaceholderText("Computer / drives");path->setClearButtonEnabled(true);l->addWidget(path);
  model=new file_thumbnails::Model(this);model->setReadOnly(true);model->setFilter(QDir::AllEntries|QDir::NoDotAndDotDot|QDir::Drives);
  // Avoid expensive per-file custom icon lookups on network/removable drives.
  model->setOption(QFileSystemModel::DontUseCustomDirectoryIcons);
  tree=new QTreeView(this);tree->setObjectName("unscene-file-tree");tree->setAccessibleName("System files");tree->setModel(model);tree->setSortingEnabled(true);tree->sortByColumn(0,Qt::AscendingOrder);
  tree->setSelectionMode(QAbstractItemView::SingleSelection);tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tree->setDragEnabled(true);tree->setDragDropMode(QAbstractItemView::DragOnly);tree->setDefaultDropAction(Qt::CopyAction);
  tree->setIconSize(QSize(32,32));tree->setRootIsDecorated(true);tree->setUniformRowHeights(true);tree->setColumnHidden(1,true);tree->setColumnHidden(2,true);tree->setColumnHidden(3,true);tree->header()->setStretchLastSection(true);
  l->addWidget(tree,1);
  status=new QLabel(this);status->setWordWrap(true);l->addWidget(status);
  add=new QPushButton("Add as source…",this);add->setObjectName("unscene-file-add");add->setEnabled(false);l->addWidget(add);updateAddIcon();
  connect(path,&QLineEdit::returnPressed,this,[this]{navigate(path->text());});
  connect(back,&QToolButton::clicked,this,[this]{if(position>0)navigate(history.at(--position),false);});
  connect(forward,&QToolButton::clicked,this,[this]{if(position+1<history.size())navigate(history.at(++position),false);});
  connect(up,&QToolButton::clicked,this,[this]{QDir d(model->rootPath());if(d.cdUp())navigate(d.absolutePath());else navigate({});});
  connect(home,&QToolButton::clicked,this,[this]{navigate(QDir::homePath());});
  connect(computer,&QToolButton::clicked,this,[this]{navigate({});});
  connect(browse,&QToolButton::clicked,this,[this]{auto folder=QFileDialog::getExistingDirectory(this,"Choose folder",model->rootPath());if(!folder.isEmpty())navigate(folder);});
  connect(tree->selectionModel(),&QItemSelectionModel::currentChanged,this,[this]{add->setEnabled(!selectedFile().isEmpty());});
  connect(tree,&QTreeView::doubleClicked,this,[this](const QModelIndex&i){auto f=model->fileInfo(i);if(f.isDir())navigate(f.absoluteFilePath());else addSelected(QRect(tree->viewport()->mapToGlobal(tree->visualRect(i).topLeft()),tree->visualRect(i).size()));});
  tree->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(tree,&QTreeView::customContextMenuRequested,this,[this](QPoint p){
   const auto i=tree->indexAt(p);if(!i.isValid())return;tree->setCurrentIndex(i);
   QMenu menu(tree);const auto f=model->fileInfo(i);
   if(f.isDir()){menu.addAction("Open folder",this,[this,f]{navigate(f.absoluteFilePath());});
    const auto folder=f.absoluteFilePath();
    if(shortcuts.contains(folder))menu.addAction("Remove folder shortcut",this,[this,folder]{removeFolder(folder);});
    else menu.addAction("Save folder shortcut",this,[this,folder]{saveFolder(folder);});
   }
   else if(f.isFile()&&f.isReadable())menu.addAction(add->icon(),"Add as source…",this,[this,p]{addSelected(QRect(tree->viewport()->mapToGlobal(p),QSize(1,1)));});
   if(!menu.isEmpty())menu.exec(tree->viewport()->mapToGlobal(p));
  });
  connect(add,&QPushButton::clicked,this,[this]{addSelected(QRect(add->mapToGlobal(QPoint()),add->size()));});
  thumbnailTimer.setInterval(100);connect(&thumbnailTimer,&QTimer::timeout,this,[this]{model->tick(tree);});
  navigate(QDir::homePath());
 }
protected:
 void showEvent(QShowEvent*e)override{QWidget::showEvent(e);thumbnailTimer.start();}
 void hideEvent(QHideEvent*e)override{thumbnailTimer.stop();model->cancel();QWidget::hideEvent(e);}
 void changeEvent(QEvent*e)override{QWidget::changeEvent(e);if(e->type()==QEvent::StyleChange||e->type()==QEvent::PaletteChange)updateAddIcon();}
};
