#include <obs-module.h>
#include <obs-frontend-api.h>
#include <graphics/vec2.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QDialog>
#include <QMenu>
#include <QToolButton>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QTimer>
#include <QTest>
#include <cmath>
#include <memory>
OBS_DECLARE_MODULE()
using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
using Canvas=std::unique_ptr<obs_canvas_t,decltype(&obs_canvas_release)>;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"CANVASCHECK %s=%d",name,ok);}
static bool near(float a,float b){return std::abs(a-b)<1.f;}
static void run(){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 Source program(obs_frontend_get_current_scene(),obs_source_release);
 if(qEnvironmentVariableIsSet("CANVAS_REOPEN")){
  Canvas c(obs_get_canvas_by_name("Probe Portrait"),obs_canvas_release);
  Source s(c?obs_canvas_get_source_by_name(c.get(),"Portrait Clone"):nullptr,obs_source_release);
  obs_video_info v{};check("saved_canvas",c&&obs_canvas_get_video_info(c.get(),&v)&&v.base_width==480&&v.base_height==640);
  check("saved_scene",s&&obs_source_is_scene(s.get()));
  Source active(c?obs_canvas_get_channel(c.get(),0):nullptr,obs_source_release);check("saved_active",active&&active.get()==s.get());
  auto *i=s?obs_scene_find_source(obs_scene_from_source(s.get()),"Production panel"):nullptr;
  obs_transform_info info{};if(i)obs_sceneitem_get_info2(i,&info);
  obs_video_info base{};obs_get_video_info(&base);const double k=std::min(480./base.base_width,640./base.base_height);
  check("saved_transform",i&&near(info.pos.x,base.base_width*.25*k+(480-base.base_width*k)/2)&&near(info.pos.y,base.base_height*.25*k+(640-base.base_height*k)/2)&&near(info.scale.x,k));
  check("main_unchanged_after_restart",program&&QString::fromUtf8(obs_source_get_name(program.get()))=="Program fixture");
  QTimer::singleShot(0,main,&QMainWindow::close);return;
 }
 auto *dock=main->findChild<QWidget*>("UnsceneContent");
 if(!dock||!program){check("fixture",false);main->close();return;}
 for(auto *w=dock;w;w=w->parentWidget())if(auto *d=qobject_cast<QDockWidget*>(w)){d->show();break;}
 auto *settings=obs_data_create();obs_data_set_int(settings,"width",200);obs_data_set_int(settings,"height",100);
 Source panel(obs_source_create("color_source_v3","Production panel",settings,nullptr),obs_source_release);obs_data_release(settings);
 obs_video_info base{};obs_get_video_info(&base);
 auto *item=panel?obs_scene_add(obs_scene_from_source(program.get()),panel.get()):nullptr;
 vec2 pos{float(base.base_width)*.25f,float(base.base_height)*.25f};if(item)obs_sceneitem_set_pos(item,&pos);
 check("fixture",item&&base.base_width>0&&base.base_height>0);
 QToolButton *gear=nullptr;for(auto *b:dock->findChildren<QToolButton*>())if(b->accessibleName()=="Dock settings")gear=b;
 if(!gear||!item){check("gear",false);main->close();return;}
 QTest::qWait(500);
 auto *picker=new QTimer(qApp);picker->setInterval(50);
 QObject::connect(picker,&QTimer::timeout,qApp,[picker]{
  auto *menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
  if(!menu)return;
  for(auto *action:menu->actions())if(action->text().startsWith("Production canvases")){
   picker->stop();QTest::mouseClick(menu,Qt::LeftButton,Qt::NoModifier,menu->actionGeometry(action).center());return;
  }
 });
 picker->start();QTimer::singleShot(2500,qApp,[picker]{picker->stop();if(auto *m=QApplication::activePopupWidget())m->close();});
 gear->click();QTest::qWait(750);
 auto *d=dock->findChild<QDialog*>("unscene-production-canvases");
 blog(LOG_INFO,"CANVASDETAIL gear visible=%d dialog=%d",gear->isVisible(),bool(d));check("dialog",d&&d->isVisible());if(!d){main->close();return;}
 auto *name=d->findChild<QLineEdit*>("unscene-canvas-name");
 auto *width=d->findChild<QSpinBox*>("unscene-canvas-width"),*height=d->findChild<QSpinBox*>("unscene-canvas-height");
 auto *create=d->findChild<QPushButton*>("unscene-canvas-create"),*clone=d->findChild<QPushButton*>("unscene-canvas-clone"),*activate=d->findChild<QPushButton*>("unscene-canvas-activate");
 auto *title=d->findChild<QLineEdit*>("unscene-canvas-scene-name");auto *mode=d->findChild<QComboBox*>("unscene-canvas-layout-mode"),*original=d->findChild<QComboBox*>("unscene-canvas-original");
 if(!name||!width||!height||!create||!clone||!activate||!title||!mode||!original){check("controls",false);d->close();main->close();return;}
 check("controls",true);name->setText("Probe Portrait");width->setValue(480);height->setValue(640);create->click();QTest::qWait(250);
 Canvas c(obs_get_canvas_by_name("Probe Portrait"),obs_canvas_release);obs_video_info v{};check("native_canvas_created",c&&obs_canvas_get_video_info(c.get(),&v)&&v.base_width==480&&v.base_height==640);
 original->setCurrentIndex(original->findData(QString::fromUtf8(obs_source_get_uuid(program.get()))));title->setText("Portrait Clone");mode->setCurrentIndex(mode->findData(1));clone->click();QTest::qWait(250);
 Source s(c?obs_canvas_get_source_by_name(c.get(),"Portrait Clone"):nullptr,obs_source_release);
 auto *i=s?obs_scene_find_source(obs_scene_from_source(s.get()),"Production panel"):nullptr;
 check("native_scene_cloned",s&&i&&obs_sceneitem_get_source(i)==panel.get());
 obs_transform_info info{};if(i)obs_sceneitem_get_info2(i,&info);
 const double k=std::min(480./base.base_width,640./base.base_height);
 check("fit_transform",i&&near(info.pos.x,pos.x*k+(480-base.base_width*k)/2)&&near(info.pos.y,pos.y*k+(640-base.base_height*k)/2)&&near(info.scale.x,k));
 activate->click();Source current(c?obs_canvas_get_channel(c.get(),0):nullptr,obs_source_release);check("secondary_active",current&&current.get()==s.get());
 Source now(obs_frontend_get_current_scene(),obs_source_release);check("main_unchanged",now&&now.get()==program.get());
 check("outputs_idle",!obs_frontend_streaming_active()&&!obs_frontend_recording_active());
 d->grab().save(qEnvironmentVariable("CANVAS_ROOT")+"/dialog.png");obs_frontend_save();d->close();QTest::qWait(300);QTimer::singleShot(0,main,&QMainWindow::close);
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(2500,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
