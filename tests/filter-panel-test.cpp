#include "../src/filter-panel.hpp"
#include <QApplication>
#include <QTemporaryDir>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 QTemporaryDir tmp;CHECK(tmp.isValid());
 QDir root(tmp.path());CHECK(root.mkpath("icons/colorway/plugins/normal")&&root.mkpath("icons/colorway/plugins/selected"));
 auto write=[&](const QString &path,const QByteArray &data){QFile f(root.filePath("icons/colorway/plugins/"+path));return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size();};
 const QByteArray svg="<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16'><rect width='16' height='16' fill='white'/></svg>";
 CHECK(write("normal/fixture.svg",svg)&&write("selected/fixture.svg",svg));
 CHECK(write("bindings.json",R"({"version":1,"sources":{"fixture_source_v2":"fixture"},"docks":{},"filters":{"fixture_filter":"fixture"}})"));
 const auto oldPaths=QDir::searchPaths("theme");QDir::setSearchPaths("theme",{tmp.path()});
 unscene::PluginThemeIcons registry;
 CHECK(registry.source("fixture_source","fixture_source_v2").valid());
 CHECK(!registry.source("fixture_source").valid());
 CHECK(!registry.source("Fixture source").valid());
 CHECK(registry.filter("fixture_filter").valid());
 CHECK(registry.filter("fixture_filter").tinted(Qt::red,QSize(16,16),2).toImage().pixelColor(16,16)==QColor(Qt::red));
 FilterPanel panel;
 QVector<FilterEntry> entries={{"a","Gain","gain",true,true},{"b","Crop","crop",false,false},{"c","Color","color",true,false}};
 entries[0].registeredType="fixture_filter";
 panel.setEntries(entries);auto*list=panel.findChild<QListWidget*>("filterStack");CHECK(list&&list->count()==3);
 CHECK(!list->item(0)->icon().isNull()&&list->item(1)->icon().isNull());
 auto pal=panel.palette();pal.setColor(QPalette::Text,QColor("#dd3366"));panel.setPalette(pal);app.processEvents();
 CHECK(list->item(0)->icon().pixmap(16,16).toImage().pixelColor(8,8)==QColor("#dd3366"));

 QString id,action;panel.onAction=[&](QString a,QString i){action=a;id=i;};
 list->item(0)->setToolTip("updated tooltip");CHECK(action.isEmpty());
 list->item(0)->setText("updated display");CHECK(action.isEmpty());
 list->setCurrentRow(1);list->item(1)->setCheckState(Qt::Checked);CHECK(id=="b"&&action=="enable");
 list->item(1)->setCheckState(Qt::Unchecked);CHECK(id=="b"&&action=="disable");
 action.clear();list->item(1)->setToolTip("new tooltip");CHECK(action.isEmpty());
 panel.setEntries({entries[2],entries[1],entries[0]});CHECK(panel.selectedId()=="b");
 for(auto*b:panel.findChildren<QToolButton*>())if(b->accessibleName()=="Enable filter"){action.clear();b->click();CHECK(action=="enable"&&id=="b");}
 CHECK(list->currentItem()->text().endsWith("(disabled)"));
 auto*edit=panel.findChild<QToolButton*>("filterEdit");auto*more=panel.findChild<QToolButton*>("filterMore");
 CHECK(edit&&more&&more->menu()&&!edit->accessibleName().isEmpty());
 panel.resize(260,180);panel.show();app.processEvents();CHECK(panel.width()==260);
 action.clear();edit->click();CHECK(action=="settings"&&id=="b");
 CHECK(more->menu()->actions().first()->text()=="Rename filter…");
 CHECK(filterCompatible(OBS_SOURCE_VIDEO,OBS_SOURCE_VIDEO));
 CHECK(!filterCompatible(OBS_SOURCE_VIDEO,OBS_SOURCE_AUDIO));
 CHECK(!filterCompatible(OBS_SOURCE_VIDEO,OBS_SOURCE_ASYNC_VIDEO));
 CHECK(filterCompatible(OBS_SOURCE_ASYNC_VIDEO,OBS_SOURCE_ASYNC_VIDEO));
 CHECK(filterCompatible(OBS_SOURCE_AUDIO|OBS_SOURCE_VIDEO,OBS_SOURCE_AUDIO));
 QDir::setSearchPaths("theme",oldPaths);
 return 0;
}
