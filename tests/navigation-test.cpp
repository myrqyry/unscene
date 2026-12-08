#include "../src/navigation.hpp"
#include "../src/file-folder-shortcuts.hpp"
#include <QCoreApplication>
#include <QTemporaryDir>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
struct Node{QString key,title;int depth;};
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);
 QVector<Node> nodes={{"a","Gameplay",0},{"a/1","Overlays",1},{"a/1/2","Webcam",2},{"a/3","Game",1},{"b","Chatting",0},{"b/4","Camera",1}};
 auto results=filterHierarchy(nodes,"  WEBcam ");
 CHECK(results.size()==3&&results[0].key=="a"&&results[1].key=="a/1"&&results[2].key=="a/1/2");
 results=filterHierarchy(nodes,"chat");CHECK(results.size()==2&&results[1].key=="b/4");
 CHECK(filterHierarchy(QVector<Node>{{"a","match",0},{"a/1","match",1},{"a/2","other",1}},"match").size()==3);
 CHECK(filterHierarchy(nodes,"missing").isEmpty());CHECK(filterHierarchy(nodes," ").size()==6);
 CHECK(searchTerms("camera  BROWSER","Camera overlay Browser source"));
 CHECK(!searchTerms("camera blur","Camera overlay Browser source"));
 auto typed=filterHierarchyIf(nodes,[](const Node&n){return n.title=="Camera";},false);
 CHECK(typed.size()==2&&typed[0].key=="b"&&typed[1].key=="b/4");
 auto onlyRoot=filterHierarchyIf(nodes,[](const Node&n){return n.key=="a";},false);
 CHECK(onlyRoot.size()==1&&onlyRoot[0].key=="a");
 QTemporaryDir tmp;CHECK(tmp.isValid());
 auto path=tmp.filePath("navigation.ini");
 {NavigationStore store(path);CHECK(!store.opened("A").has_value());CHECK(store.saveOpened("A",{"a","a/1"}));CHECK(store.saveOpened("B",{}));CHECK(store.saveDensity(Density::Large,Density::Compact));}
 NavigationStore store(path);
 CHECK(store.opened("A").value()==QSet<QString>({"a","a/1"}));CHECK(store.opened("B").has_value()&&store.opened("B")->isEmpty());
 CHECK(store.sceneDensity()==Density::Large&&store.sourceDensity()==Density::Compact);
 CHECK(thumbnailSize(Density::Compact,true)==QSize(20,20));CHECK(thumbnailSize(Density::Large,true).width()>thumbnailSize(Density::Normal,true).width());
 CHECK(thumbnailSize(Density::Large,false).width()>thumbnailSize(Density::Normal,false).width());
 CHECK(store.motionDuration()==150);CHECK(store.saveMotion(0));{NavigationStore reloaded(path);CHECK(reloaded.motionDuration()==0);CHECK(reloaded.saveMotion(90));} CHECK(store.motionDuration()==90);
 CHECK(!store.searchAllTabs());
 CHECK(store.hideSingleTab());
 CHECK(!showSceneTabStrip(1,store.hideSingleTab()));
 CHECK(!showSceneTabStrip(0,store.hideSingleTab()));
 CHECK(showSceneTabStrip(2,store.hideSingleTab()));
 CHECK(store.saveHideSingleTab(false));
 {NavigationStore again(path);CHECK(!again.hideSingleTab());CHECK(showSceneTabStrip(1,again.hideSingleTab()));CHECK(again.saveHideSingleTab(true));}
 CHECK(store.hideSingleTab());
 CHECK(store.saveSearchAllTabs(true));
 CHECK(store.saveFavorites("A",{"a","b"}));
 CHECK(store.saveFavorites("B",{"c"}));
 {NavigationStore again(path);CHECK(again.searchAllTabs());CHECK(again.favorites("A")==QSet<QString>({"a","b"}));CHECK(again.favorites("B")==QSet<QString>({"c"}));}
 CHECK(favoriteFirst(QStringList({"c","b","a","d"}),QSet<QString>({"a","c"}))==QStringList({"c","a","b","d"}));
 const auto shortcutsPath=tmp.filePath("file-shortcuts.ini");
 const auto folder=tmp.filePath("assets"),missing=tmp.filePath("unmounted/drive");
 {FileFolderShortcuts shortcuts(shortcutsPath);CHECK(shortcuts.entries().isEmpty());CHECK(!shortcuts.add(""));CHECK(!shortcuts.add("relative"));CHECK(shortcuts.add(folder));CHECK(shortcuts.add(folder+"/."));CHECK(shortcuts.add(missing));CHECK(shortcuts.entries()==QStringList({folder,missing}));}
 {FileFolderShortcuts shortcuts(shortcutsPath);CHECK(shortcuts.entries()==QStringList({folder,missing}));CHECK(shortcuts.remove(missing));CHECK(shortcuts.entries()==QStringList({folder}));}
 {FileFolderShortcuts shortcuts(shortcutsPath);CHECK(shortcuts.entries()==QStringList({folder}));CHECK(shortcuts.remove(folder));CHECK(shortcuts.entries().isEmpty());}
 {FileFolderShortcuts shortcuts(shortcutsPath);for(int i=0;i<64;++i)CHECK(shortcuts.add(tmp.filePath(QString::number(i))));CHECK(!shortcuts.add(missing));CHECK(shortcuts.entries().size()==64);}
 CHECK(!FileFolderShortcuts(QString()).add(folder));
 return 0;
}
