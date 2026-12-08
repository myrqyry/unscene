#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QDialog>
#include <QToolButton>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QTabBar>
#include <QAction>
#include <QTimer>
#include <QTest>
#include <QHash>
#include <QPixmap>
OBS_DECLARE_MODULE()
static void check(const char*n,bool pass){blog(pass?LOG_INFO:LOG_ERROR,"PICKCHECK %s=%d",n,pass);}
using Request=bool(*)(QWidget*,const QStringList*,QHash<QString,QPixmap>*);
static bool green(const QPixmap &pix){if(pix.isNull())return false;auto im=pix.toImage();auto c=im.pixelColor(im.width()/2,im.height()/2);return qAbs(c.red()-32)<12&&qAbs(c.green()-192)<12&&qAbs(c.blue()-32)<12&&c.alpha()>240;}
static QListWidgetItem* item(QListWidget*list,const QString&name){if(list)for(int i=0;i<list->count();++i)if(list->item(i)->text()==name&&!list->item(i)->isHidden())return list->item(i);return nullptr;}
static QDialog* popup(const QString&title){for(auto*w:QApplication::topLevelWidgets())if(w->isVisible()&&(w->windowTitle()==title||w->objectName()==title))if(auto*d=qobject_cast<QDialog*>(w))return d;return nullptr;}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto*d=m->findChild<QWidget*>("UnsceneContent");
 auto*p=obs_get_source_by_name("Program fixture"),*q=obs_get_source_by_name("Inactive fixture");
 auto*settings=obs_data_create();obs_data_set_int(settings,"color",0xff20c020);obs_data_set_int(settings,"width",320);obs_data_set_int(settings,"height",180);
 auto*s=obs_source_create("color_source","Picker fixture green",settings,nullptr);obs_data_release(settings);
 auto*module=obs_get_module("unscene");auto request=module?reinterpret_cast<Request>(os_dlsym(obs_get_module_lib(module),"unscene_picker_thumbnails_v1")):nullptr;
 check("fixture",d&&p&&q&&s&&request);if(!d||!p||!q||!s||!request){m->close();return;}
 obs_scene_add(obs_scene_from_source(q),s);
 const QString id=QString::fromUtf8(obs_source_get_uuid(s));const QStringList ids{id};
 for(auto*w=d->parentWidget();w;w=w->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(w)){dw->setFloating(true);dw->resize(420,720);dw->move(20,20);dw->show();dw->raise();break;}
 QTest::qWait(400);
 QWidget*row=nullptr;for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()=="Program fixture"&&l->isVisible()){row=l->parentWidget()->parentWidget();break;}
 bool unscenePixels=false,released=false;
 if(row){
  QTest::mouseMove(row,row->rect().center());QTest::qWait(200);
  for(auto*b:row->findChildren<QToolButton*>())if(b->toolTip()=="Add source"&&b->isVisible()){
   QTimer::singleShot(150,qApp,[&]{
    auto*dlg=popup("Add Source");
    if(!dlg)return;
    auto*tabs=dlg->findChild<QTabBar*>("sourceMode");auto*list=dlg->findChild<QListWidget*>("sourceExistingChoices");auto*filter=dlg->findChild<QLineEdit*>("sourceFilter");
    if(tabs&&list&&filter){
     tabs->setCurrentIndex(1);filter->setText("Picker fixture green");
     for(int i=0;i<24&&!unscenePixels;++i){QTest::qWait(250);auto*r=item(list,"Picker fixture green");unscenePixels=r&&green(r->icon().pixmap(64,36));}
     dlg->grab().save(qEnvironmentVariable("SELECT_ROOT")+"/unscene-existing.png");
    }
    dlg->reject();
   });
   b->click();QTest::qWait(500);break;
  }
 }
 check("unscene_actual_pixels",unscenePixels);
 // Hide the dock so its ordinary scene thumbnail pass cannot acquire a
 // new showing reference after the picker has released its own.
 d->window()->hide();
 for(int i=0;i<10;++i){QTest::qWait(150);if(!obs_source_showing(s)){released=true;break;}}
 check("inactive_lease_released",released);
 auto*sourceDock=m->findChild<QDockWidget*>("sourcesDock");if(sourceDock){sourceDock->show();sourceDock->raise();}
 auto*add=m->findChild<QAction*>("actionAddSource");bool amPixels=false,sharedKey=false,finished=false;
 if(add){
  QTimer::singleShot(450,qApp,[&]{
   auto*dlg=popup("OBSBasicSourceSelect");if(!dlg){finished=true;return;}
   auto*tabs=dlg->findChild<QTabBar*>("aftermarket-source-picker-tabs");auto*types=dlg->findChild<QComboBox*>("aftermarket-existing-type");auto*search=dlg->findChild<QLineEdit*>("aftermarket-existing-search");auto*list=dlg->findChild<QListWidget*>("aftermarket-existing-list");
   if(tabs&&types&&search&&list){
    tabs->setCurrentIndex(1);for(int i=0;i<types->count();++i)if(types->itemData(i).toString().startsWith("color_source")){types->setCurrentIndex(i);break;}
    search->setText("Picker fixture green");
    for(int i=0;i<24&&!sharedKey;++i){
     QTest::qWait(200);auto*r=item(list,"Picker fixture green");if(!r){blog(LOG_INFO,"PICKDETAIL missing row count=%d",list->count());continue;}
     QHash<QString,QPixmap> cached;request(list,&ids,&cached);auto pix=cached.value(id);auto shown=r->icon().pixmap(64,36);
     auto im=shown.toImage();auto c=im.isNull()?QColor():im.pixelColor(im.width()/2,im.height()/2);
     amPixels=green(shown);sharedKey=amPixels&&!pix.isNull()&&r->data(Qt::UserRole+3).toLongLong()==pix.cacheKey();
     blog(LOG_INFO,"PICKDETAIL shown=%s cache=%lld row=%lld pixels=%d",qPrintable(c.name(QColor::HexArgb)),(long long)pix.cacheKey(),r->data(Qt::UserRole+3).toLongLong(),amPixels);
    }
    dlg->grab().save(qEnvironmentVariable("SELECT_ROOT")+"/aftermarket-existing.png");
   }
   dlg->reject();finished=true;
  });
  add->trigger();
  for(int i=0;i<40&&!finished;++i)QTest::qWait(200);
 }
 check("aftermarket_actual_pixels",amPixels);check("same_cached_snapshot",sharedKey);
 QTest::qWait(650);auto*live=obs_frontend_get_current_scene();check("program_unchanged",live==p);obs_source_release(live);
 obs_source_release(s);obs_source_release(p);obs_source_release(q);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
