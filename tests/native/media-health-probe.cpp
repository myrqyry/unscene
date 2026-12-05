#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QPointer>
#include <QTimer>
OBS_DECLARE_MODULE()
static obs_source_t *media=nullptr;
static obs_sceneitem_t *item=nullptr;
static QMainWindow *window=nullptr;
static QWidget *dock=nullptr;
static QPointer<QWidget> beforeStop;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"MEDIACHECK %s=%d",key,ok);}
static QWidget *row(){
    if(!dock)return nullptr;
    for(auto*l:dock->findChildren<QLabel*>())
        if(l->accessibleName()=="Health fixture"&&l->isVisible())
            return l->parentWidget()->parentWidget();
    return nullptr;
}
static QLabel *badge(){auto*r=row();return r?r->findChild<QLabel*>("unscene-row-status"):nullptr;}
static bool warning(){auto*b=badge();return b&&b->isVisible()&&b->text()=="!"&&
    b->toolTip()=="Media playback: Playback error"&&b->accessibleName()==b->toolTip();}
static void finish(){
    if(item){obs_sceneitem_remove(item);item=nullptr;}
    if(media){obs_source_remove(media);obs_source_release(media);media=nullptr;}
    window->close();
}
static void probe(){
    window=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    dock=window->findChild<QWidget*>("UnsceneContent");
    if(dock)for(auto*p=dock->parentWidget();p;p=p->parentWidget())
        if(auto*dw=qobject_cast<QDockWidget*>(p)){dw->show();dw->setFloating(false);break;}
    window->resize(1450,820);
    auto *sceneSource=obs_get_source_by_name("Program fixture");
    if(sceneSource)obs_frontend_set_current_scene(sceneSource);
    auto *scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
    auto *settings=obs_data_create();
    obs_data_set_string(settings,"url","https://example.invalid/not-supported");
    media=obs_source_create("streaming_media_youtube","Health fixture",settings,nullptr);
    obs_data_release(settings);
    check("real_source",dock&&scene&&media);
    if(!dock||!scene||!media){if(sceneSource)obs_source_release(sceneSource);finish();return;}
    item=obs_scene_add(scene,media);
    obs_source_release(sceneSource);
    QTimer::singleShot(2000,qApp,[]{
        check("active_warning",obs_source_active(media)&&warning());
        obs_sceneitem_set_visible(item,false);
        QTimer::singleShot(1500,qApp,[]{
            check("hidden_clears",badge()&&badge()->isHidden());
            obs_sceneitem_set_visible(item,true);
            QTimer::singleShot(1500,qApp,[]{
                check("restored_warning",warning());
                beforeStop=row();
                obs_source_media_stop(media);
                QTimer::singleShot(1500,qApp,[]{
                    check("stop_clears",badge()&&badge()->isHidden());
                    check("stable_row",beforeStop&&beforeStop==row());
                    finish();
                });
            });
        });
    });
}
static void event(enum obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,probe);
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
