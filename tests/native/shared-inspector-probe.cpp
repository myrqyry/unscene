#include <obs-module.h>
#include <obs-frontend-api.h>
#include <graphics/vec2.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QToolButton>
#include <QPushButton>
#include <QMessageBox>
#include <QDoubleSpinBox>
#include <QAction>
#include <QTest>
#include <QTimer>
#include <cmath>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"INSPECTCHECK %s=%d",n,ok);}
static bool position(obs_sceneitem_t*i,float x){vec2 p{};if(!i)return false;obs_sceneitem_get_pos(i,&p);return std::abs(p.x-x)<.01;}
static bool current(obs_source_t*s){auto*c=obs_frontend_get_current_scene();bool same=c==s;obs_source_release(c);return same;}
static QLabel* row(QWidget*d,const QString&name){for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible())return l;return nullptr;}
static QPushButton* button(QWidget*d,const QString&text){for(auto*b:d->findChildren<QPushButton*>())if(b->text()==text&&b->isVisible())return b;return nullptr;}
static bool click(QWidget*d,const QString&name){auto*l=row(d,name);if(!l)return false;QTest::mouseClick(l,Qt::LeftButton);QTest::qWait(350);return true;}
static bool history(QMainWindow*m,bool undo){auto*a=m->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");if(!a||!a->isEnabled())return false;a->trigger();return true;}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m->findChild<QWidget*>("UnsceneContent");
 auto*program=obs_get_source_by_name("Program fixture");auto*inactive=obs_get_source_by_name("Inactive fixture");
 if(!d||!program||!inactive){check("fixture",false);m->close();return;}
 obs_frontend_set_current_scene(program);
 auto*settings=obs_data_create();obs_data_set_int(settings,"width",320);obs_data_set_int(settings,"height",180);
 auto*source=obs_source_create("color_source_v3","Inspector fixture",settings,nullptr);obs_data_release(settings);
 auto*i=source?obs_scene_add(obs_scene_from_source(inactive),source):nullptr;
 if(!i){check("fixture",false);m->close();return;}
 vec2 p{123,45};obs_sceneitem_set_pos(i,&p);
 for(auto*w=d->parentWidget();w;w=w->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(w)){dw->show();dw->raise();break;}
 m->resize(1400,900);QTest::qWait(750);
 if(!row(d,"Inspector fixture"))click(d,"Inactive fixture");
 check("fixture",click(d,"Inspector fixture")&&current(program));
 bool opened=false;
 for(auto*b:d->findChildren<QToolButton*>())if(b->isVisible()&&b->accessibleName()=="Transform inspector"){b->click();opened=true;break;}
 QTest::qWait(600);
 auto*x=d->findChild<QDoubleSpinBox*>("positionX");auto*apply=button(d,"Apply");auto*discard=button(d,"Discard");
 check("inline_editor",opened&&x&&x->isVisible()&&x->value()==123&&apply&&discard);
 if(x&&apply&&discard){
  x->setValue(240);
  check("draft_not_live",position(i,123)&&apply->isEnabled());
  apply->click();QTest::qWait(250);
  check("apply_inactive",position(i,240)&&current(program));
  check("undo",history(m,true)&&position(i,123)&&current(program));
  check("redo",history(m,false)&&position(i,240)&&current(program));
  QTest::qWait(500);
  x->setValue(350);p={500,45};obs_sceneitem_set_pos(i,&p);
  QTimer::singleShot(200,qApp,[]{if(auto*box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))box->accept();});apply->click();
  check("stale_draft_refused",position(i,500)&&current(program));
  discard->click();QTest::qWait(300);
  check("discard",x->value()==500&&!apply->isEnabled());
  obs_sceneitem_set_locked(i,true);QTest::qWait(500);
  check("locked",!x->isEnabled());
 }
 obs_source_release(source);obs_source_release(program);obs_source_release(inactive);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(2400,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
