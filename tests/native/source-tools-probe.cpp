#include <obs-module.h>
#include "../../src/theme-action-icon.hpp"
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QToolButton>
#include <QTimer>
#include <QElapsedTimer>
#include <QPointer>
#include <QCursor>
#include <QTest>
#include <QMessageBox>
#include <QInputDialog>
#include <QMenu>
#include <QAction>
#include <QPushButton>
#include <QTreeView>
#include <QFileSystemModel>
#include <QLineEdit>
#include <QFile>
#include <QDir>
#include <QMimeData>
#include <QTabBar>
#include <QComboBox>
#include <QScreen>
#include <QLayout>
#include <QDialogButtonBox>
#include <QImage>
#include <QDataStream>
#include <QCheckBox>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"TOOLCHECK %s=%d",n,ok);}
static QWidget* row(QWidget*d,const QString&name){for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible())return l->parentWidget()->parentWidget();return nullptr;}
static QToolButton* button(QWidget*r,const QString&name){return r?r->findChild<QToolButton*>(name):nullptr;}
static bool clickRow(QWidget*d,const QString&name){for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible()){QTest::mouseClick(l,Qt::LeftButton);QTest::qWait(350);return true;}return false;}
static bool confirm(QToolButton*b,bool yes,QString*text=nullptr){
 if(!b||!b->isVisible())return false;bool shown=false;
 QTimer::singleShot(150,qApp,[&]{if(auto*box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){shown=true;if(text)*text=box->text();if(auto*action=box->button(yes?QMessageBox::Yes:QMessageBox::Cancel))action->click();}});
 b->click();QTest::qWait(450);return shown;
}
static bool rowAction(QWidget*d,const QString&name,const QString&action){
 auto*r=row(d,name);if(!r){blog(LOG_INFO,"TOOLDETAIL missing row %s",qPrintable(name));return false;}
 QTest::mouseMove(r,r->rect().center());QTest::qWait(200);
 QToolButton*more=nullptr;
 for(auto*b:r->findChildren<QToolButton*>())if(b->toolTip()=="More actions"&&b->isVisible()){more=b;break;}
 if(!more){blog(LOG_INFO,"TOOLDETAIL missing More for %s",qPrintable(name));return false;}
 bool invoked=false;
 QTimer::singleShot(150,qApp,[&]{
  if(auto*menu=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
   for(auto*a:menu->actions())if(a->text()==action&&a->isEnabled()){invoked=true;a->trigger();break;}
   menu->close();
  }
 });
 more->click();QTest::qWait(500);return invoked;
}
static bool renameRow(QWidget*d,const QString&oldName,const QString&next){
 auto*r=row(d,oldName);if(!r)return false;
 QToolButton*more=nullptr;
 for(auto*b:r->findChildren<QToolButton*>())if(b->toolTip()=="More actions"&&b->isVisible()){more=b;break;}
 if(!more)return false;
 bool seen=false;
 QTimer::singleShot(150,qApp,[&]{
  auto*menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
  if(!menu)return;
  for(auto*a:menu->actions())if(a->text()=="Rename…"){
   QTimer::singleShot(150,qApp,[&]{
    if(auto*dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget())){
     seen=true;dialog->setTextValue(next);dialog->accept();
    }
   });
   a->trigger();break;
  }
  menu->close();
 });
 more->click();QTest::qWait(850);return seen;
}
static bool addFile(QWidget*d,QTreeView*tree,QFileSystemModel*model,const QString&path,const QString&destName,bool accept=true,int choices=1){
 if(!tree||!model)return false;
 auto index=model->index(path);if(!index.isValid())return false;
 tree->setCurrentIndex(index);
 auto*add=d->findChild<QPushButton*>("unscene-file-add");if(!add||!add->isEnabled())return false;
 bool dialogSeen=false;
 QTimer::singleShot(200,qApp,[&]{
  auto*dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
  if(dialog&&dialog->objectName()=="unscene-add-file-dialog"){
   auto*dest=dialog->findChild<QComboBox*>("unscene-file-destination");auto*type=dialog->findChild<QComboBox*>("unscene-file-source-type");
   dialogSeen=dest&&type&&type->count()==choices;
   const auto work=add->screen()->availableGeometry();
   const QRect dock(d->mapToGlobal(QPoint()),d->size());
   const auto g=dialog->frameGeometry();
   const auto center=add->mapToGlobal(add->rect().center());
   // The file dialog must be on the initiating monitor and adjacent to
   // the dock when there is room, not centered over the whole OBS window.
   const bool sideRoom=work.right()-dock.right()>g.width()+20||dock.left()-work.left()>g.width()+20;
   dialogSeen=dialogSeen&&work.contains(g)&&(!sideRoom||g.left()>=dock.right()||g.right()<=dock.left())&&qAbs(g.center().y()-center.y())<=g.height()+50;

   if(type)for(int i=0;i<type->count();++i)dialogSeen=dialogSeen&&!type->itemIcon(i).pixmap(16,16).isNull();
   if(dest)dest->setCurrentIndex(dest->findText(destName));
   if(accept)dialog->accept();else dialog->reject();
  }else if(dialog)dialog->reject();
 });
 add->click();QTest::qWait(700);return dialogSeen;
}
static bool createdFile(obs_scene_t*scene,obs_scene_t*other,const QString&name,const QString&type,const char*key,const QString&path,const char*enabled=nullptr){
 auto*s=obs_get_source_by_name(name.toUtf8().constData());if(!s)return false;
 auto*settings=obs_source_get_settings(s);
 bool ok=QString::fromUtf8(obs_source_get_unversioned_id(s))==type&&QString::fromUtf8(obs_data_get_string(settings,key))==path&&(!enabled||obs_data_get_bool(settings,enabled))&&obs_scene_find_source(scene,name.toUtf8().constData())&&!obs_scene_find_source(other,name.toUtf8().constData());
 obs_data_release(settings);obs_source_release(s);return ok;
}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto*d=m->findChild<QWidget*>("UnsceneContent");auto*p=obs_get_source_by_name("Program fixture"),*q=obs_get_source_by_name("Inactive fixture");
 auto*s=obs_source_create("color_source","Shared fixture",nullptr,nullptr);
 check("fixture",d&&p&&q&&s);if(!d||!p||!q||!s){m->close();return;}
 auto*ps=obs_scene_from_source(p),*qs=obs_scene_from_source(q);auto*a=obs_scene_add(ps,s);auto*b=obs_scene_add(qs,s);auto id=obs_sceneitem_get_id(b),aid=obs_sceneitem_get_id(a);
 for(auto*w=d->parentWidget();w;w=w->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(w)){dw->setFloating(true);dw->resize(420,720);dw->show();dw->raise();break;}
 QTest::qWait(600);
 // Move the real floating dock to the left of a large work area.
 auto*host=d->window();const auto work=host->screen()->availableGeometry();host->move(work.topLeft()+QPoint(24,28));QTest::qWait(200);
 // A floating dock may be shown or repositioned under the existing X
 // cursor. Force an actual leave/enter, and wait for the real action rather
 // than assuming one synthetic mouseMove and 200 ms will reveal it.
 bool anchored=false,chromeless=false,pickerInk=false;
 QCursor::setPos(work.bottomRight()-QPoint(10,10));QTest::qWait(100);
 QPointer<QToolButton> addButton;
 QElapsedTimer hoverDeadline;hoverDeadline.start();
 while(!addButton&&hoverDeadline.elapsed()<2000){
  if(auto*r=row(d,"Program fixture")){
   for(auto*l:r->findChildren<QLabel*>())if(l->accessibleName()=="Program fixture"&&l->isVisible()){
    const auto target=l->mapToGlobal(l->rect().center());
    if(QCursor::pos()!=target)QCursor::setPos(target);
    break;
   }
   for(auto*b:r->findChildren<QToolButton*>())if(b->toolTip()=="Add source"&&b->isVisible()&&b->isEnabled()&&!b->testAttribute(Qt::WA_TransparentForMouseEvents)&&!b->size().isEmpty()){
    addButton=b;break;
   }
  }
  if(!addButton)QTest::qWait(25);
 }
 blog(LOG_INFO,"TOOLDETAIL picker trigger ready=%d after=%lldms",bool(addButton),static_cast<long long>(hoverDeadline.elapsed()));
 if(addButton){
  const QRect anchor(addButton->mapToGlobal(QPoint()),addButton->size()),dock(d->mapToGlobal(QPoint()),d->size());
  QTimer popupPoll;popupPoll.setInterval(25);QElapsedTimer popupDeadline;popupDeadline.start();bool observed=false;
  QObject::connect(&popupPoll,&QTimer::timeout,&popupPoll,[&]{
   // Locate the actual visible picker, even if a headless window system
   // has not yet assigned it as the active popup. Preserve all assertions.
   QPointer<QDialog> dialog;
   for(auto*w:QApplication::topLevelWidgets())if(auto*dlg=qobject_cast<QDialog*>(w))
    if(dlg->isVisible()&&dlg->windowTitle()=="Add Source"&&dlg->findChild<QTabBar*>("sourceMode")){dialog=dlg;break;}
   if(!dialog){if(popupDeadline.elapsed()>=3500){popupPoll.stop();blog(LOG_INFO,"TOOLDETAIL picker timed out before opening");}return;}
   popupPoll.stop();observed=true;
   const auto g=dialog->frameGeometry();
   anchored=work.contains(g)&&g.left()>=dock.right()&&qAbs(g.top()-anchor.top())<=12;
   auto*tabs=dialog->findChild<QTabBar*>("sourceMode");
   chromeless=tabs&&dialog->layout()->itemAt(0)->widget()==tabs&&dialog->windowFlags().testFlag(Qt::FramelessWindowHint);
   for(auto*b:dialog->findChildren<QToolButton*>())chromeless=chromeless&&b->toolTip()!="Close Add Source";
   if(auto*list=dialog->findChild<QListWidget*>("sourceChoices")){
    QListWidgetItem*target=nullptr;
    for(int i=0;i<list->count();++i){
      auto*item=list->item(i);if(item->icon().isNull())continue;
      if(!target)target=item;
      if(item->text().contains("color",Qt::CaseInsensitive)){target=item;break;}
    }
    blog(LOG_INFO,"TOOLDETAIL picker category count=%d target=%s",list->count(),target?qPrintable(target->text()):"(none)");
    if(target){
     list->scrollToItem(target,QAbstractItemView::PositionAtCenter);
     if(tabs)QCursor::setPos(tabs->mapToGlobal(tabs->rect().center()));
     pickerInk=true;
     const auto mask=target->icon().pixmap(list->iconSize(),list->devicePixelRatioF(),QIcon::Normal).toImage();
     int opaque=0;for(int y=0;y<mask.height();++y)for(int x=0;x<mask.width();++x)opaque+=mask.pixelColor(x,y).alpha()==255;
     for(bool selected:{false,true}){
      list->clearSelection();if(selected)list->setCurrentItem(target);
      QTest::qWait(40);
      const auto ink=list->palette().color(list->isActiveWindow()?QPalette::Active:QPalette::Inactive,selected?QPalette::HighlightedText:QPalette::Text);
      const auto rect=list->visualItemRect(target);
      const auto im=list->viewport()->grab().toImage();
      auto box=QRect(rect.left()+3,rect.top()+1,22,rect.height()-2).intersected(im.rect());
      int solid=0;
      for(int y=box.top();y<=box.bottom();++y)for(int x=box.left();x<=box.right();++x){
       const auto c=im.pixelColor(x,y);
       if(qAbs(c.red()-ink.red())<=2&&qAbs(c.green()-ink.green())<=2&&qAbs(c.blue()-ink.blue())<=2)++solid;
      }
      blog(LOG_INFO,"TOOLDETAIL picker glyph selected=%d ink=%s solid=%d opaque=%d",selected,qPrintable(ink.name()),solid,opaque);
      pickerInk&=opaque>0&&solid>=opaque&&target->isSelected()==selected;
     }
    }
   }
   dialog->grab().save(qEnvironmentVariable("SELECT_ROOT")+"/source-picker.png");
   blog(LOG_INFO,"TOOLDETAIL picker anchor=%d,%d popup=%d,%d after=%lldms",anchor.x(),anchor.y(),g.x(),g.y(),static_cast<long long>(popupDeadline.elapsed()));
   QTest::keyClick(dialog,Qt::Key_Escape);chromeless=chromeless&&(!dialog||!dialog->isVisible());
   if(dialog&&dialog->isVisible())dialog->reject(); // finish fixture, but leave assertion failed
  });
  popupPoll.start();addButton->click();
  while(!observed&&popupDeadline.elapsed()<3600)QTest::qWait(25);
  popupPoll.stop();QTest::qWait(100);
 }
 check("source_picker_anchor",anchored);
 check("source_picker_chromeless_escape",chromeless);
 check("source_picker_palette_ink",pickerInk);
 for(auto*btn:d->findChildren<QToolButton*>())if(btn->toolTip()=="Collapse all scenes"){btn->click();break;}
 QTest::qWait(400);clickRow(d,"Inactive fixture");
 clickRow(d,"Shared fixture");
 auto*undo=m->findChild<QAction*>("actionMainUndo"),*redo=m->findChild<QAction*>("actionMainRedo");
 if(!undo)undo=m->findChild<QAction*>("actionUndo");
 if(!redo)redo=m->findChild<QAction*>("actionRedo");
 const auto uuid=QString::fromUtf8(obs_source_get_uuid(s));
 check("rename_shared",renameRow(d,"Shared fixture","Renamed fixture")&&QString::fromUtf8(obs_source_get_name(s))=="Renamed fixture"&&obs_sceneitem_get_source(a)==s&&obs_sceneitem_get_source(b)==s);
 const bool undoReady=undo&&undo->isEnabled()&&undo->text().contains("Unscene: rename");
 if(undoReady)undo->trigger();
 QTest::qWait(250);
 check("rename_native_undo",undoReady&&QString::fromUtf8(obs_source_get_name(s))=="Shared fixture"&&QString::fromUtf8(obs_source_get_uuid(s))==uuid);
 const bool redoReady=redo&&redo->isEnabled()&&redo->text().contains("Unscene: rename");
 if(redoReady)redo->trigger();
 QTest::qWait(250);
 check("rename_native_redo",redoReady&&QString::fromUtf8(obs_source_get_name(s))=="Renamed fixture"&&obs_sceneitem_get_source(a)==s&&obs_sceneitem_get_source(b)==s);
 // Undo must not steal the name of a new, unrelated source.
 auto*collision=obs_source_create("color_source","Shared fixture",nullptr,nullptr);
 if(undo&&undo->isEnabled())undo->trigger();
 QTest::qWait(250);
 check("rename_collision_guard",collision&&QString::fromUtf8(obs_source_get_name(s))=="Renamed fixture"&&QString::fromUtf8(obs_source_get_name(collision))=="Shared fixture");
 if(collision){obs_source_remove(collision);obs_source_release(collision);}
 // Restore the expected old name in the fixture and re-establish redo.
 obs_source_set_name(s,"Shared fixture");
 if(redo&&redo->isEnabled())redo->trigger();
 QTest::qWait(250);
 // An external rename must never be overwritten by a stale undo.
 obs_source_set_name(s,"External fixture");
 if(undo&&undo->isEnabled())undo->trigger();
 QTest::qWait(250);
 check("rename_stale_guard",QString::fromUtf8(obs_source_get_name(s))=="External fixture");
 obs_source_set_name(s,"Shared fixture");
 QTest::qWait(400);
 auto*existingTrash=button(row(d,"Shared fixture"),"unscene-remove-source");
 if(!existingTrash||!existingTrash->isVisible())clickRow(d,"Shared fixture");
 auto*trash=button(row(d,"Shared fixture"),"unscene-remove-source");
 check("delete_icon",trash&&trash->isVisible());
 check("cancel_preserves",confirm(trash,false)&&obs_scene_find_sceneitem_by_id(qs,id)==b&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 // A placement with siblings above and below must return to its exact layer.
 auto*lower=obs_scene_add(qs,s);auto*upper=obs_scene_add(qs,s);
 obs_sceneitem_set_order_position(lower,0);
 auto lowerId=obs_sceneitem_get_id(lower),upperId=obs_sceneitem_get_id(upper);
 vec2 removePos{89.f,34.f};obs_sceneitem_set_pos(b,&removePos);
 obs_sceneitem_set_visible(b,false);obs_sceneitem_set_locked(b,true);
 QTest::qWait(300);
 // All three placements share a name; use the already expanded original.
 trash=nullptr;
 for(auto*t:d->findChildren<QToolButton*>("unscene-remove-source"))if(t->isVisible()){trash=t;break;}
 check("remove_exact_placement",confirm(trash,true)&&!obs_scene_find_sceneitem_by_id(qs,id)&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 bool undoRemove=undo&&undo->isEnabled()&&undo->text().contains("Unscene: remove placement");
 if(undoRemove)undo->trigger();QTest::qWait(250);
 auto*back=obs_scene_find_sceneitem_by_id(qs,id);
 vec2 backPos{};if(back)obs_sceneitem_get_pos(back,&backPos);
 check("remove_undo",undoRemove&&back&&obs_sceneitem_get_source(back)==s&&obs_sceneitem_locked(back)&&!obs_sceneitem_visible(back)&&backPos.x==89.f&&backPos.y==34.f&&obs_sceneitem_get_order_position(back)==1&&obs_scene_find_sceneitem_by_id(qs,lowerId)==lower&&obs_scene_find_sceneitem_by_id(qs,upperId)==upper&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 bool redoRemove=redo&&redo->isEnabled()&&redo->text().contains("Unscene: remove placement");
 if(redoRemove)redo->trigger();QTest::qWait(250);
 check("remove_redo",redoRemove&&!obs_scene_find_sceneitem_by_id(qs,id)&&obs_scene_find_sceneitem_by_id(qs,lowerId)==lower&&obs_scene_find_sceneitem_by_id(qs,upperId)==upper);
 if(auto*i=obs_scene_find_sceneitem_by_id(qs,id))obs_sceneitem_remove(i);
 obs_sceneitem_remove(lower);obs_sceneitem_remove(upper);
 // Copy the program placement and paste into the inactive scene.
 vec2 pos{143.f,57.f};obs_sceneitem_set_pos(a,&pos);
 obs_sceneitem_crop crop{3,7,11,13};obs_sceneitem_set_crop(a,&crop);
 obs_sceneitem_set_scale_filter(a,OBS_SCALE_BICUBIC);
 obs_sceneitem_set_locked(a,true);obs_sceneitem_set_visible(a,false);
 for(auto*btn:d->findChildren<QToolButton*>())if(btn->toolTip()=="Collapse all scenes"){btn->click();break;}
 QTest::qWait(400);clickRow(d,"Program fixture");clickRow(d,"Shared fixture");
 bool copied=rowAction(d,"Shared fixture","Copy source");
 for(auto*btn:d->findChildren<QToolButton*>())if(btn->toolTip()=="Collapse all scenes"){btn->click();break;}
 QTest::qWait(400);clickRow(d,"Inactive fixture");
 bool pasted=copied&&rowAction(d,"Inactive fixture","Paste (reference)");
 auto*ref=obs_scene_find_source(qs,"Shared fixture");
 auto refId=ref?obs_sceneitem_get_id(ref):0;
 check("reference_paste",pasted&&ref&&obs_sceneitem_get_source(ref)==s&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 auto samePlacement=[&](obs_sceneitem_t*i){
  if(!i)return false;vec2 p{};obs_sceneitem_get_pos(i,&p);obs_sceneitem_crop c{};obs_sceneitem_get_crop(i,&c);
  return obs_sceneitem_get_source(i)==s&&obs_sceneitem_get_id(i)==refId&&obs_sceneitem_locked(i)&&!obs_sceneitem_visible(i)&&
    obs_sceneitem_get_scale_filter(i)==OBS_SCALE_BICUBIC&&p.x==143.f&&p.y==57.f&&c.left==3&&c.top==7&&c.right==11&&c.bottom==13;
 };
 bool undoRef=undo&&undo->isEnabled()&&undo->text().contains("Unscene: paste reference");
 if(undoRef)undo->trigger();QTest::qWait(250);
 check("reference_undo",undoRef&&refId>0&&!obs_scene_find_sceneitem_by_id(qs,refId)&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 bool redoRef=redo&&redo->isEnabled()&&redo->text().contains("Unscene: paste reference");
 if(redoRef)redo->trigger();QTest::qWait(250);
 auto*restored=obs_scene_find_sceneitem_by_id(qs,refId);
 check("reference_redo",redoRef&&samePlacement(restored)&&obs_scene_find_sceneitem_by_id(ps,aid)==a);
 // Intervening placement edits must not be destroyed by stale undo.
 if(restored)obs_sceneitem_set_locked(restored,false);
 if(undoRef&&undo->isEnabled())undo->trigger();QTest::qWait(250);
 restored=obs_scene_find_sceneitem_by_id(qs,refId);
 check("reference_stale_guard",undoRef&&restored&&!obs_sceneitem_locked(restored));
 if(restored)obs_sceneitem_remove(restored);
 QTest::qWait(300);
 bool repasted=rowAction(d,"Inactive fixture","Paste (reference)");
 auto*last=obs_scene_find_source(qs,"Shared fixture");
 auto lastId=last?obs_sceneitem_get_id(last):0;
 obs_sceneitem_remove(a);
 if(undo&&undo->isEnabled()&&undo->text().contains("Unscene: paste reference"))undo->trigger();
 QTest::qWait(250);
 check("reference_anchor_guard",repasted&&last&&obs_scene_find_sceneitem_by_id(qs,lastId)==last&&obs_sceneitem_get_source(last)==s&&!obs_scene_find_sceneitem_by_id(ps,aid));
 // A surviving C++ test reference is not a surviving scene placement.
 QTest::qWait(300);
 auto*lastTrash=button(row(d,"Shared fixture"),"unscene-remove-source");
 if(!lastTrash||!lastTrash->isVisible())clickRow(d,"Shared fixture");
 lastTrash=button(row(d,"Shared fixture"),"unscene-remove-source");
 QString warning;
 const auto oldUndo=undo?undo->text():QString();
 const bool lastRemoved=confirm(lastTrash,true,&warning);
 check("last_placement_no_undo",lastRemoved&&warning.contains("OBS Undo is not available")&&!obs_scene_find_sceneitem_by_id(qs,lastId)&&undo&&undo->text()==oldUndo);
 if(auto*i=obs_scene_find_sceneitem_by_id(qs,lastId))obs_sceneitem_remove(i);
 auto*toggle=d->findChild<QTabBar*>("unscene-view-tabs");
 check("browser_lazy",toggle&&!d->findChild<QFileSystemModel*>());
 if(toggle)toggle->setCurrentIndex(1);QTest::qWait(400);
 auto*tree=d->findChild<QTreeView*>("unscene-file-tree");auto*path=d->findChild<QLineEdit*>("unscene-file-path");auto*model=tree?qobject_cast<QFileSystemModel*>(tree->model()):nullptr;
 check("filesystem_tree",tree&&tree->isVisible()&&model&&model->isReadOnly()&&tree->dragEnabled());
 if(qEnvironmentVariableIsSet("UNSCENE_TEST_COLORWAY")&&!qEnvironmentVariable("UNSCENE_TEST_COLORWAY").isEmpty()){
  bool ok=qApp->styleSheet().contains("colorway-soft-touch-v1");
  blog(LOG_INFO,"TOOLDETAIL theme marker=%d stylesheet len=%lld paths=%s",ok,(long long)qApp->styleSheet().size(),qPrintable(QDir::searchPaths("theme").join(";")));
  for(const auto&id:{"right","folder","screen","trash","plus","up","more"}){bool found=!unscene_dockicons::nativeAction(id,d).pixmap(16,16).isNull();blog(LOG_INFO,"TOOLDETAIL action %s=%d",id,found);ok=ok&&found;}
  auto*add=d->findChild<QPushButton*>("unscene-file-add");
  ok=ok&&add&&!add->icon().pixmap(16,16).isNull();
  check("colorway_actions",ok);
 }

 auto root=qEnvironmentVariable("SELECT_ROOT");QDir(root).mkdir("assets");QFile asset(root+"/assets/test.txt");asset.open(QIODevice::WriteOnly);asset.write("fixture");asset.close();
 if(path){path->setText(root+"/assets");QTest::keyClick(path,Qt::Key_Return);}QTest::qWait(500);
 auto index=model?model->index(asset.fileName()):QModelIndex();
 check("navigate_real_files",model&&path&&model->rootPath()==root+"/assets"&&index.isValid()&&index.parent()==tree->rootIndex());
 bool mime=false;if(index.isValid()){auto*data=model->mimeData({index});mime=data&&data->hasUrls()&&data->urls().first().toLocalFile()==asset.fileName();delete data;}
 check("file_drag_url",mime);
 auto*saved=d->findChild<QToolButton*>("unscene-file-favorites");
 auto savedAction=[&](const QString&action,const QString&target=QString()){
  if(!saved)return false;saved->click();QTest::qWait(75);
  auto*menu=d->findChild<QMenu*>("unscene-file-favorites-menu");if(!menu||!menu->isVisible())return false;
  QAction*found=nullptr;for(auto*a:menu->findChildren<QAction*>())if(a->objectName()==action&&(target.isEmpty()||a->data().toString()==target)&&a->isEnabled()){found=a;break;}
  menu->hide();if(!found)return false;found->trigger();QTest::qWait(100);return true;
 };
 const auto favoritePath=root+"/assets";
 const bool pinned=savedAction("unscene-file-favorite-add");
 check("save_folder_shortcut",pinned);
 if(path){path->setText(root);QTest::keyClick(path,Qt::Key_Return);}QTest::qWait(150);
 check("jump_saved_folder",savedAction("unscene-file-favorite-open",favoritePath)&&model&&model->rootPath()==favoritePath);
 check("remove_folder_shortcut",savedAction("unscene-file-favorite-remove",favoritePath)&&model&&model->rootPath()==favoritePath&&QFileInfo(asset.fileName()).isFile());
 check("removed_folder_shortcut_no_stale_action",!savedAction("unscene-file-favorite-open",favoritePath)&&!savedAction("unscene-file-favorite-remove",favoritePath));
 if(path){path->setText(favoritePath);QTest::keyClick(path,Qt::Key_Return);}QTest::qWait(300);

 QImage image(32,32,QImage::Format_RGB32);image.fill(Qt::red);auto png=root+"/assets/native-image.png";image.save(png);QTest::qWait(500);
 auto fileThumbnail=[&](const QString&file,const QColor&expected){
  for(int retry=0;retry<30;++retry){
   auto i=model->index(file);if(i.isValid()){
    auto icon=qvariant_cast<QIcon>(model->data(i,Qt::DecorationRole));auto pix=icon.pixmap(32,32).toImage();
    if(!pix.isNull()&&pix.pixelColor(pix.width()/2,pix.height()/2)==expected)return true;
   }QTest::qWait(100);
  }return false;
 };
 check("file_image_thumbnail",model&&fileThumbnail(png,Qt::red));
 image.fill(Qt::blue);image.save(png);check("file_thumbnail_refresh",model&&fileThumbnail(png,Qt::blue));
 check("add_compatible_dialog",addFile(d,tree,model,png,"Inactive fixture",false));
 auto*cancelled=obs_get_source_by_name("native-image");check("cancel_add_preserves",!cancelled);if(cancelled)obs_source_release(cancelled);
 check("add_image_to_destination",addFile(d,tree,model,png,"Inactive fixture")&&createdFile(qs,ps,"native-image","image_source","file",png));
 const auto wav=root+"/assets/native-audio.wav";
 QFile audio(wav);audio.open(QIODevice::WriteOnly);QDataStream data(&audio);data.setByteOrder(QDataStream::LittleEndian);data.writeRawData("RIFF",4);data<<quint32(36+9600);data.writeRawData("WAVEfmt ",8);data<<quint32(16)<<quint16(1)<<quint16(1)<<quint32(48000)<<quint32(96000)<<quint16(2)<<quint16(16);data.writeRawData("data",4);data<<quint32(9600);data.writeRawData(QByteArray(9600,0).constData(),9600);audio.close();
 QFile html(root+"/assets/native-html.html");html.open(QIODevice::WriteOnly);html.write("<html><body>Fixture</body></html>");html.close();
 QTest::qWait(600);
 check("add_media_to_destination",addFile(d,tree,model,wav,"Inactive fixture")&&createdFile(qs,ps,"native-audio","ffmpeg_source","local_file",wav,"is_local_file"));
 check("add_text_to_destination",addFile(d,tree,model,asset.fileName(),"Inactive fixture")&&createdFile(qs,ps,"test","text_ft2_source","text_file",asset.fileName(),"from_file"));
 check("add_html_to_destination",addFile(d,tree,model,html.fileName(),"Inactive fixture")&&createdFile(qs,ps,"native-html","browser_source","local_file",html.fileName(),"is_local_file"));
 for(auto*w=d->parentWidget();w;w=w->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(w)){dw->resize(280,620);break;}
 QTest::qWait(250);d->grab().save(root+"/files.png");check("narrow_browser_fits",tree&&tree->width()<=d->width()&&d->width()<=300);

 if(toggle)toggle->setCurrentIndex(0);QTest::qWait(150);auto*current=obs_frontend_get_current_scene();
 check("hide_preserves_program",tree&&!tree->isVisible()&&current==p);obs_source_release(current);
 obs_source_release(s);obs_source_release(p);obs_source_release(q);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(600,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
