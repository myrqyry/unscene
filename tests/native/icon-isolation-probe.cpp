#include <QApplication>
#include <QPixmap>
#include <QColor>
#include <QLibrary>
#include <iostream>
int main(int argc,char **argv){
 QApplication app(argc,argv);
 QLibrary first(argv[1]),second(argv[2]);
 first.setLoadHints(QLibrary::ExportExternalSymbolsHint);
 second.setLoadHints(QLibrary::ExportExternalSymbolsHint);
 if(!first.load()||!second.load()){std::cerr<<first.errorString().toStdString()<<" "<<second.errorString().toStdString();return 2;}
 using Fn=QPixmap(*)(const QString&,const QColor&,int,qreal);
 auto a=reinterpret_cast<Fn>(first.resolve("probe_icon"));
 auto b=reinterpret_cast<Fn>(second.resolve("probe_icon"));
 if(!a||!b)return 3;
 auto visible=[](const QPixmap &p){auto im=p.toImage();for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x)if(qAlpha(im.pixel(x,y))>80)return true;return false;};
 bool ok=true;
 for(auto *fn:{a,b}){
  bool u=visible(fn("collapse-all",Qt::white,16,1));
  bool m=visible(fn("icon-media-next",Qt::white,16,1));
  std::cout<<"collapse-all="<<u<<" media-next="<<m<<"\n";
  ok&=u!=m;
 }
 const bool distinct=visible(a("collapse-all",Qt::white,16,1))!=visible(b("collapse-all",Qt::white,16,1));
 return ok&&distinct?0:1;
}
