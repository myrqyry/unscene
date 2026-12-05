#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QTimer>
#include <QTest>
#include <QCursor>
#include <QImage>
OBS_DECLARE_MODULE()
static void check(const char*name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"MATERIALCHECK %s=%d",name,ok);}
static QWidget *row(QWidget *dock,const QString &name){
 for(auto*l:dock->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible())return l->parentWidget()->parentWidget();
 return nullptr;
}
static void run(){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *dock=main->findChild<QWidget*>("UnsceneContent");
 bool soft=qApp->styleSheet().contains("/* colorway-soft-touch-v1:");
 check("actual_theme",soft==(qEnvironmentVariableIntValue("EXPECT_SOFT")!=0));
 auto *scene=obs_frontend_get_current_scene();
 if(!dock||!scene){check("fixture",false);if(scene)obs_source_release(scene);main->close();return;}
 auto *settings=obs_data_create();obs_data_set_int(settings,"width",480);obs_data_set_int(settings,"height",270);
 for(auto name:{"Selected fixture","Other fixture"}){
  auto *source=obs_source_create("color_source",name,settings,nullptr);
  if(source){obs_scene_add(obs_scene_from_source(scene),source);obs_source_release(source);}
 }
 obs_data_release(settings);obs_source_release(scene);
 for(auto*w=dock->parentWidget();w;w=w->parentWidget())if(auto*d=qobject_cast<QDockWidget*>(w)){d->show();d->setFloating(false);break;}
 main->resize(1400,880);QTest::qWait(800);
 auto *selected=row(dock,"Selected fixture");
 if(selected){for(auto*l:selected->findChildren<QLabel*>())if(l->accessibleName()=="Selected fixture"){QTest::mouseClick(l,Qt::LeftButton);break;}}
 QCursor::setPos(main->mapToGlobal(QPoint(main->width()/2,15)));QTest::qWait(500);
 auto *parent=row(dock,"Program fixture"),*child=row(dock,"Selected fixture"),*other=row(dock,"Other fixture"),*inactive=row(dock,"Inactive fixture");
 check("rows",parent&&child&&other&&inactive);
 if(parent&&child&&other&&inactive){
  auto pixel=[](QWidget*w){return w->grab().toImage().pixelColor(w->width()-12,w->height()/2);};
  auto parentFace=pixel(parent),childFace=pixel(child),otherFace=pixel(other),inactiveFace=pixel(inactive);
  check("distinct_roles",parentFace!=childFace&&otherFace!=inactiveFace);
  auto im=inactive->grab().toImage();
  const int x=inactive->width()/2+inactive->width()/4;
  auto top=im.pixelColor(x,3),bottom=im.pixelColor(x,im.height()-4);
  blog(LOG_INFO,"MATERIALDETAIL top=%s bottom=%s",qPrintable(top.name()),qPrintable(bottom.name()));
  check("header_relief",soft?top!=bottom:top==bottom);
 }
 dock->grab().save(qEnvironmentVariable("MATERIAL_ROOT")+"/dock.png");
 main->close();
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3000,qApp,run);}
bool obs_module_load(void){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);}
