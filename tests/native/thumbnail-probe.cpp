#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QTimer>
#include <QTest>
#include <QToolButton>
#include <QScrollArea>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"THUMBCHECK %s=%d",n,ok);}
static QLabel *label(QWidget*d,const QString&name){for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible())return l;return nullptr;}
static bool colored(QWidget*d,const QString&name,QColor expected){
 auto*l=label(d,name);if(!l)return false;
 for(auto*art:l->parentWidget()->findChildren<QLabel*>())if(art!=l&&!art->pixmap().isNull()){
  auto im=art->pixmap().toImage();auto c=im.pixelColor(im.width()/2,im.height()/2);
  if(qAbs(c.red()-expected.red())<12&&qAbs(c.green()-expected.green())<12&&qAbs(c.blue()-expected.blue())<12&&c.alpha()>240)return true;
 }
 return false;
}
static obs_source_t *add(obs_source_t*scene,const char*name,uint32_t color){auto*s=obs_data_create();obs_data_set_int(s,"color",color);obs_video_info vi{};obs_get_video_info(&vi);obs_data_set_int(s,"width",vi.base_width);obs_data_set_int(s,"height",vi.base_height);auto*input=obs_source_create("color_source",name,s,nullptr);obs_data_release(s);if(input)obs_scene_add(obs_scene_from_source(scene),input);return input;}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto*d=m->findChild<QWidget*>("UnsceneContent");auto*p=obs_get_source_by_name("Program fixture"),*q=obs_get_source_by_name("Inactive fixture");if(!d||!p||!q){check("fixture",false);m->close();return;}
 auto*a=add(p,"Red panel",0xff2020d0),*b=add(q,"Green panel",0xff20c020);check("fixture",a&&b);
 for(auto*w=d->parentWidget();w;w=w->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(w)){dw->setFloating(true);dw->resize(420,720);dw->move(40,40);dw->show();dw->raise();break;}
 m->resize(1400,900);QTest::qWait(500);
 for(auto*button:d->findChildren<QToolButton*>())if(button->toolTip().startsWith("Refresh snapshots")){button->click();break;}
 if(auto*l=label(d,"Inactive fixture"))QTest::mouseClick(l,Qt::LeftButton);
 for(auto*scroll:d->findChildren<QScrollArea*>())blog(LOG_INFO,"THUMBDETAIL viewport %dx%d",scroll->viewport()->width(),scroll->viewport()->height());
 bool active=false,inactive=false,source=false;for(int i=0;i<50;++i){QTest::qWait(250);active|=colored(d,"Program fixture",QColor(208,32,32));inactive|=colored(d,"Inactive fixture",QColor(32,192,32));source|=colored(d,"Green panel",QColor(32,192,32));if(active&&inactive&&source)break;}
 for(const auto&name:{QString("Program fixture"),QString("Inactive fixture"),QString("Green panel")}){auto*l=label(d,name);if(!l){blog(LOG_INFO,"THUMBDETAIL %s missing",qPrintable(name));continue;}for(auto*art:l->parentWidget()->findChildren<QLabel*>())if(art!=l&&!art->pixmap().isNull()){auto im=art->pixmap().toImage();blog(LOG_INFO,"THUMBDETAIL %s %dx%d center=%s",qPrintable(name),im.width(),im.height(),qPrintable(im.pixelColor(im.width()/2,im.height()/2).name(QColor::HexArgb)));}}
 d->grab().save(qEnvironmentVariable("SELECT_ROOT")+"/thumbnails.png");
 check("program_pixels",active);check("inactive_scene_pixels",inactive);check("inactive_source_pixels",source);
 d->hide();QTest::qWait(1000);auto*current=obs_frontend_get_current_scene();check("program_unchanged",current==p);check("showing_released",!obs_source_showing(q)&&!obs_source_showing(b));obs_source_release(current);
 d->show();obs_source_release(a);obs_source_release(b);obs_source_release(p);obs_source_release(q);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(500,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
