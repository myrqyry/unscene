#include "../src/appearance.hpp"
#include "../src/appearance-dialog.hpp"
#include "../src/file-thumbnails.hpp"
#include <QElapsedTimer>
#include <QThread>
#include "../src/row.hpp"
#include <QApplication>
#include <QTemporaryDir>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 QTemporaryDir tmp; CHECK(tmp.isValid());
 const auto path=tmp.filePath("appearance.ini");
 const QString scene="scene-uuid",source="source-uuid";
 QImage original(220,110,QImage::Format_ARGB32);original.fill(QColor("#e14090"));
 CHECK(original.save(tmp.filePath("art.png")));
 Appearance a; a.color=QColor("#32a891");a.mode="custom";a.image=importArtwork(tmp.filePath("art.png"));
 CHECK(!a.image.isEmpty());
 {AppearanceStore store(path);CHECK(store.save(scene,a));Appearance b;b.mode="star";CHECK(store.save(source,b));}
 QFile::remove(tmp.filePath("art.png"));
 AppearanceStore store(path);auto loaded=store.load(scene);
 CHECK(loaded.color==a.color && loaded.mode=="custom" && loaded.image==a.image);
 CHECK(store.load(source).mode=="star");
 CHECK(store.load("missing").mode=="auto");
 Row row("Scene",true,false,0);
 auto p=appearancePixmap(loaded,row.palette(),row.thumb->size());
 CHECK(!p.isNull() && p.width()==48 && p.height()==24);
 CHECK(p.toImage().pixelColor(20,10)==QColor("#e14090"));
 CHECK(!appearancePixmap(store.load(source),row.palette(),QSize(36,22)).isNull());
 CHECK(appearancePixmap(Appearance{},row.palette(),QSize(36,22)).isNull());
 row.setAccent(loaded.color);CHECK(row.accent()==loaded.color);
 bool edited=false;row.onAppearance=[&]{edited=true;};
 row.show();app.processEvents();
 QContextMenuEvent event(QContextMenuEvent::Mouse,QPoint(1,1),QPoint(1,1));
 QApplication::sendEvent(row.name,&event);CHECK(edited);
 CHECK(store.save(scene,Appearance{}));CHECK(store.load(scene).mode=="auto"&&!store.load(scene).color.isValid());
 CHECK(store.load(source).mode=="star");
 CHECK(importArtwork(tmp.filePath("art.png")).isEmpty());
 QImage green(400,200,QImage::Format_ARGB32);green.fill(Qt::green);
 QImage blue(350,175,QImage::Format_ARGB32);blue.fill(Qt::blue);
 CHECK(green.save(tmp.filePath("green.png"))&&blue.save(tmp.filePath("blue.png")));
 AppearanceDialog dialog("Fixture",loaded,nullptr);
 auto wait=[&]{
  QElapsedTimer clock;clock.start();
  while(dialog.artworkPending()&&clock.elapsed()<3000){app.processEvents();QThread::msleep(2);}
  return !dialog.artworkPending();
 };
 CHECK(dialog.requestArtwork(tmp.filePath("green.png")));
 CHECK(dialog.requestArtwork(tmp.filePath("blue.png")));
 CHECK(wait());
 CHECK(QImage::fromData(dialog.value().image).pixelColor(0,0)==QColor(Qt::blue));
 const auto old=dialog.value().image;
 CHECK(dialog.requestArtwork(tmp.filePath("missing.png")));
 CHECK(wait()&&dialog.value().image==old);
 CHECK(dialog.requestArtwork(tmp.filePath("green.png")));
 dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Reset)->click();
 app.processEvents();CHECK(!dialog.artworkPending()&&dialog.value().mode=="auto");
 CHECK(dialog.requestArtwork(tmp.filePath("blue.png")));
 // Destruction joins the CPU-only loader; it must not retain a widget callback.
 const auto imagePath=tmp.filePath("green.png");
 auto thumb=file_thumbnails::decode({imagePath,{},false});
 CHECK(thumb&&!thumb->image.isNull()&&thumb->image.size()==QSize(64,32));
 CHECK(thumb->image.pixelColor(20,10)==QColor(Qt::green));
 auto unchanged=file_thumbnails::decode({imagePath,thumb->actual,true});
 CHECK(unchanged&&unchanged->unchanged&&unchanged->image.isNull());
 QImage oversized(8193,1,QImage::Format_RGB32);oversized.fill(Qt::red);
 CHECK(oversized.save(tmp.filePath("oversized.png")));
 auto rejected=file_thumbnails::decode({tmp.filePath("oversized.png"),{},false});
 CHECK(rejected&&rejected->image.isNull());
 QFile corrupt(tmp.filePath("corrupt.png"));CHECK(corrupt.open(QIODevice::WriteOnly));CHECK(corrupt.write("not an image")==12);corrupt.close();
 auto invalid=file_thumbnails::decode({corrupt.fileName(),{},false});CHECK(invalid&&invalid->image.isNull());

 return 0;
}
