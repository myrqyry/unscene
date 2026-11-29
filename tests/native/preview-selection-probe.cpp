#include <obs-module.h>
#include <obs-frontend-api.h>
#include <graphics/vec2.h>
#include <QApplication>
#include <QMainWindow>
#include <QMenuBar>
#include <QDockWidget>
#include <QLabel>
#include <QListView>
#include <QTimer>
#include <QTest>
#include <QScreen>
#include <QGuiApplication>
#include <QImage>
#include <QCursor>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SELECTCHECK %s=%d",n,ok);}
static QMainWindow *mainWindow(){return static_cast<QMainWindow*>(obs_frontend_get_main_window());}
static QWidget *dock(){return mainWindow()->findChild<QWidget*>("UnsceneContent");}
static QLabel *rowLabel(const QString&name){
 if(auto*d=dock())for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible())return l;
 return nullptr;
}
static QImage previewShot(){
 auto*w=mainWindow()->findChild<QWidget*>("preview");return w&&w->screen()?w->screen()->grabWindow(w->winId()).toImage():QImage{};
}
static int changedPixels(const QImage&a,const QImage&b){
 if(a.isNull()||a.size()!=b.size())return -1;
 int count=0;for(int y=0;y<a.height();++y)for(int x=0;x<a.width();++x)if(a.pixel(x,y)!=b.pixel(x,y))++count;return count;
}
static bool hover(const QString&name){
 auto*l=rowLabel(name);if(!l)return false;
 QCursor::setPos(l->mapToGlobal(l->rect().center()));QTest::qWait(350);return true;
}
static void leaveHover(){
 auto*w=mainWindow()->menuBar();QCursor::setPos(w->mapToGlobal(w->rect().center()));QTest::qWait(350);
}
static bool click(const QString&name){
 if(auto*d=dock())for(auto*l:d->findChildren<QLabel*>())if(l->accessibleName()==name&&l->isVisible()){
  QTest::mouseClick(l,Qt::LeftButton);QTest::qWait(250);return true;
 }
 return false;
}
static bool current(obs_source_t*expected,bool preview=false){
 auto*s=preview?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene();
 bool same=s==expected;obs_source_release(s);return same;
}
static obs_sceneitem_t* color(obs_scene_t*scene,const char*name,uint32_t color,float x,float y){
 auto*d=obs_data_create();obs_data_set_int(d,"color",color);obs_data_set_int(d,"width",480);obs_data_set_int(d,"height",270);
 auto*s=obs_source_create("color_source",name,d,nullptr);obs_data_release(d);
 if(!s)return nullptr;
 auto*i=obs_scene_add(scene,s);vec2 p{x,y};obs_sceneitem_set_pos(i,&p);obs_source_release(s);return i;
}
static void run(){
 auto*main=mainWindow();auto*d=dock();
 auto*p=obs_get_source_by_name("Program fixture");auto*q=obs_get_source_by_name("Inactive fixture");
 if(!p||!q||!d){check("fixture",false);if(p)obs_source_release(p);if(q)obs_source_release(q);main->close();return;}
 obs_frontend_set_current_scene(p);
 auto*ps=obs_scene_from_source(p);auto*qs=obs_scene_from_source(q);
 auto*a=color(ps,"First panel",0xff90606f,100,100);auto*b=color(ps,"Second panel",0xff786d9e,750,300);
 auto*c=color(qs,"Inactive panel",0xff628f80,100,100);
 auto*g=obs_scene_add_group(ps,"Group fixture");auto*child=color(ps,"Grouped panel",0xff9a825e,350,450);
 if(g&&child)obs_sceneitem_group_add_item(g,child);
 check("fixture",a&&b&&c&&g&&child);
 if(!a||!b||!c||!g||!child){obs_source_release(p);obs_source_release(q);main->close();return;}
 for(auto*parent=d->parentWidget();parent;parent=parent->parentWidget())if(auto*dw=qobject_cast<QDockWidget*>(parent)){dw->show();dw->setFloating(false);break;}
 main->resize(1400,900);QTest::qWait(500);
 obs_sceneitem_select(a,true);obs_sceneitem_select(b,false);obs_sceneitem_select(g,false);obs_sceneitem_select(child,false);obs_sceneitem_select(c,false);
 leaveHover();auto baseline=previewShot();
 bool hovered=hover("Second panel");auto hoverImage=previewShot();
 if(auto*screen=main->screen())screen->grabWindow(main->winId()).save(qEnvironmentVariable("SELECT_ROOT")+"/hover.png");
 const int changed=changedPixels(baseline,hoverImage);
 blog(LOG_INFO,"SELECTDETAIL hover changed pixels=%d",changed);
 check("hover_outline",hovered&&changed>40&&obs_sceneitem_selected(a)&&!obs_sceneitem_selected(b));
 leaveHover();check("hover_clears",changedPixels(baseline,previewShot())==0&&obs_sceneitem_selected(a)&&!obs_sceneitem_selected(b));
 check("select_visible_item",click("Second panel")&&obs_sceneitem_selected(b)&&!obs_sceneitem_selected(a)&&current(p));
 auto*view=main->findChild<QListView*>("sources");bool native=false;
 if(view&&view->selectionModel()){auto rows=view->selectionModel()->selectedRows();native=rows.size()==1&&rows.first().data(Qt::AccessibleTextRole).toString()=="Second panel";}
 check("native_sources_selection",native);
 if(auto*screen=main->screen())screen->grabWindow(main->winId()).save(qEnvironmentVariable("SELECT_ROOT")+"/selected.png");
 check("deselect_same_item",click("Second panel")&&!obs_sceneitem_selected(b));
 check("group_selection",click("Group fixture")&&obs_sceneitem_selected(g)&&click("Grouped panel")&&obs_sceneitem_selected(child)&&!obs_sceneitem_selected(g));
 check("inactive_isolated",click("Inactive fixture")&&click("Inactive panel")&&!obs_sceneitem_selected(c)&&obs_sceneitem_selected(child)&&current(p));
 if(auto*sourceDock=main->findChild<QDockWidget*>("sourcesDock"))sourceDock->hide();
 check("native_dock_hidden",click("First panel")&&obs_sceneitem_selected(a)&&!obs_sceneitem_selected(child));
 leaveHover();auto hiddenBaseline=previewShot();
 const bool hiddenHover=hover("Second panel");auto hiddenHoverImage=previewShot();
 check("hover_native_dock_hidden",hiddenHover&&changedPixels(hiddenBaseline,hiddenHoverImage)>40&&obs_sceneitem_selected(a)&&!obs_sceneitem_selected(b));
 leaveHover();
 obs_frontend_set_preview_program_mode(true);obs_frontend_set_current_preview_scene(q);QTest::qWait(500);
 obs_sceneitem_select(c,false);
 // Inactive panel was selected locally; select a program row first to reset that local state.
 click("Second panel");
 check("studio_preview_only",click("Inactive panel")&&obs_sceneitem_selected(c)&&obs_sceneitem_selected(a)&&current(p)&&current(q,true));
 obs_frontend_set_preview_program_mode(false);
 obs_source_release(p);obs_source_release(q);main->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
