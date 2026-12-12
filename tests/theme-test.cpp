#include "../src/theme.hpp"
#include "../src/plugin-theme-icons.hpp"
#include "../src/row.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 // Native icon shape takes precedence over the bundled Mingcute shape.
 QTemporaryDir icons;CHECK(icons.isValid());
 QPixmap marker(16,16);marker.fill(Qt::transparent);
 {QPainter painter(&marker);painter.fillRect(3,3,10,10,Qt::red);}
 CHECK(marker.save(icons.filePath("marker.png")));
 QWidget iconHost;
 const QString css=QString(".icon-plus {qproperty-icon: url(%1); }").arg(icons.filePath("marker.png"));
 iconHost.setStyleSheet(css);
 auto nativeIcon=unscene_dockicons::nativeAction("plus",&iconHost);
 CHECK(!nativeIcon.isNull());
 CHECK(nativeIcon.pixmap(16,16).toImage().pixelColor(8,8)==QColor(Qt::red));
 CHECK(unscene_dockicons::nativeAction("transition-in",&iconHost).isNull());
 iconHost.setStyleSheet({});
 CHECK(unscene_dockicons::nativeAction("plus",&iconHost).isNull());
 CHECK(hasVisiblePixels(glyphPixmap("plus",Qt::white,16).toImage()));
 CHECK(hasVisiblePixels(glyphPixmap("transition-in",Qt::white,16).toImage()));
 // Use the active Colorway asset for navigation, not a bundled glyph or
 // an installed-but-inactive theme. Missing files must fall back safely.
 const auto oldPaths=QDir::searchPaths("theme");
 QDir::setSearchPaths("theme",{icons.path()});
 for(const auto &entry:QList<QPair<QString,QString>>{
   {"right","mingcute/normal/chevron-right.svg"},
   {"screen","mingcute/normal/display.svg"},
   {"folder","plugins/normal/source-group.svg"}}){
  const auto relative="icons/colorway/"+entry.second;
  CHECK(QDir().mkpath(QFileInfo(icons.filePath(relative)).absolutePath()));
  QFile file(icons.filePath(relative));CHECK(file.open(QIODevice::WriteOnly));
  file.write("<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16' viewBox='0 0 16 16'><rect x='3' y='3' width='10' height='10' fill='red'/></svg>");file.close();
  CHECK(unscene_dockicons::nativeAction(entry.first,&iconHost).isNull());
  app.setStyleSheet("QLabel#unused {image: url(theme:icons/colorway/active-theme-marker.svg);}");
  auto icon=unscene_dockicons::nativeAction(entry.first,&iconHost);
  CHECK(!icon.isNull()&&icon.pixmap(16,16).toImage().pixelColor(8,8)==QColor(Qt::red));
  CHECK(QFile::remove(icons.filePath(relative)));
  CHECK(unscene_dockicons::nativeAction(entry.first,&iconHost).isNull());
  app.setStyleSheet({});
 }
 // Actual shared registry wrapper retains versioned-source preference.
 const QString registryRoot="icons/colorway/plugins/";
 for(const auto &sub:{QString("normal"),QString("selected")}){
  CHECK(QDir().mkpath(icons.filePath(registryRoot+sub)));
  for(const auto &name:{QString("base"),QString("versioned")}){
   QFile svg(icons.filePath(registryRoot+sub+"/"+name+".svg"));
   CHECK(svg.open(QIODevice::WriteOnly));
   svg.write("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'><rect width='16' height='16' fill='white'/></svg>");
  }
 }
 {
  QFile bindings(icons.filePath(registryRoot+"bindings.json"));
  CHECK(bindings.open(QIODevice::WriteOnly));
  bindings.write(R"({"version":1,"sources":{"base":"base","base_v2":"versioned","base_v3":"missing"},"filters":{},"docks":{}})");
 }
 {
  unscene::PluginThemeIcons registry;
  auto base=registry.source("base");
  CHECK(base.valid());
  CHECK(registry.source("base","base_v2").light.endsWith("versioned.svg"));
  CHECK(registry.source("base","base_v3")==base);
  auto pix=base.tinted(QColor("#33ff77"),QSize(16,16),2);
  CHECK(pix.size()==QSize(32,32)&&pix.devicePixelRatio()==2);
  CHECK(pix.toImage().pixelColor(16,16)==QColor("#33ff77"));
 }
 QDir::setSearchPaths("theme",oldPaths);

 QPalette p; p.setColor(QPalette::WindowText,QColor("#ff33aa"));p.setColor(QPalette::Highlight,QColor("#224466"));p.setColor(QPalette::HighlightedText,QColor("#ffffff"));
 auto a=glyphPixmap("eye",p.color(QPalette::WindowText),16).toImage();
 auto b=glyphPixmap("eye-off",p.color(QPalette::WindowText),16).toImage();
 CHECK(a!=b);
 QImage empty(8,8,QImage::Format_RGBA8888);empty.fill(Qt::transparent);CHECK(!hasVisiblePixels(empty));empty.setPixelColor(3,2,Qt::white);CHECK(hasVisiblePixels(empty));
 auto c=glyphPixmap("eye",QColor("#33ff77"),16).toImage();CHECK(a!=c);
 CHECK(!glyphPixmap("lock",Qt::white,16).isNull());
 CHECK(!glyphPixmap("unlock",Qt::white,16).isNull());
 Row r("Long name which should elide at narrow sizes",true,false,0);
 r.setPalette(p);r.setSelected(true);r.setDisclosure(true,false);r.resize(180,32);
 r.addHover("Activate","arrow-right",[]{});
 r.show();app.processEvents();
 CHECK(r.name->text().contains(QChar(0x2026)));
 CHECK(r.name->toolTip()=="Long name which should elide at narrow sizes");
 CHECK(r.name->palette().color(QPalette::WindowText)==p.color(QPalette::HighlightedText));
 r.setSelected(false);CHECK(r.name->palette().color(QPalette::WindowText)==sceneSurfaceRoles(p,{}).onHeader);
 CHECK(r.hoverButtons.first()->accessibleName()=="Activate");
 // A stylesheet geometry change must affect real widget dimensions and paint.
 QWidget host;auto*layout=new QVBoxLayout(&host);auto*button=new GlyphButton("eye",&host);
 layout->addWidget(button);host.show();app.processEvents();
 host.setStyleSheet("QToolButton { icon-size: 12px; padding: 2px; border: 1px solid #2468ac; border-radius: 0px; background: #123456; }");
 app.processEvents();const auto small=button->sizeHint();
 CHECK(button->themedIconSize()==QSize(12,12));
 CHECK(button->grab().toImage().pixelColor(3,3)==QColor("#123456"));
 host.setStyleSheet("QToolButton { icon-size: 24px; padding: 9px; border: 3px solid #2468ac; border-radius: 0px; background: #123456; }");
 app.processEvents();CHECK(button->themedIconSize()==QSize(24,24));
 CHECK(button->sizeHint().width()>small.width()+10);
 CHECK(button->sizeHint().height()>small.height()+10);
 CHECK(button->width()>=button->sizeHint().width());
 const auto square=button->grab().toImage();
 host.setStyleSheet("QToolButton { icon-size: 24px; padding: 9px; border: 3px solid #2468ac; border-radius: 18px; background: #123456; }");
 app.processEvents();
 CHECK(button->grab().toImage().pixelColor(1,1)!=square.pixelColor(1,1));
 QListView native;native.setStyleSheet("QListView::item { padding: 9px; min-height: 55px; border: 2px solid transparent; }");
 Row styled("Source",false,false,1);styled.setNativeList(&native);styled.show();app.processEvents();
 CHECK(styled.sizeHint().height()>=55);
 // Match the shared SDR gamut mapper (Colorway bdb6445 reference).
 CHECK(SceneColor::tone(.72,15*3.14159265358979323846/180.,.4).name()==QStringLiteral("#ff6e80"));
 CHECK(SceneColor::tone(.72,60*3.14159265358979323846/180.,.4).name()==QStringLiteral("#ef8600"));
 CHECK(SceneColor::tone(.72,130*3.14159265358979323846/180.,.4).name()==QStringLiteral("#7bbb00"));
 CHECK(SceneColor::tone(.72,195*3.14159265358979323846/180.,.4).name()==QStringLiteral("#00bcbc"));
 CHECK(SceneColor::tone(.72,260*3.14159265358979323846/180.,.4).name()==QStringLiteral("#6da4ff"));
 CHECK(SceneColor::tone(.72,320*3.14159265358979323846/180.,.4).name()==QStringLiteral("#e365ff"));
 // Seed-derived tonal roles must adapt to both theme modes.
 for(auto base:{QColor("#20242a"),QColor("#f3ebe2")}){
  QPalette palette;palette.setColor(QPalette::Base,base);palette.setColor(QPalette::WindowText,base.lightness()<128?QColor("#e1dce8"):QColor("#57506e"));
  for(auto seed:{QColor("#ff0044"),QColor("#00ff44"),QColor("#0055ff"),QColor("#ffffff"),QColor("#000000")}){
   auto roles=sceneSurfaceRoles(palette,seed);
   CHECK(roles.container!=roles.header);
   CHECK(surfaceContrast(roles.container,roles.onContainer)>=4.5);
   CHECK(surfaceContrast(roles.header,roles.onHeader)>=4.5);
   CHECK(surfaceContrast(roles.container,roles.accent)>=3.0);
   CHECK(SceneColor::luminance(base)<.35?SceneColor::lab(roles.container).l>SceneColor::lab(base).l:SceneColor::lab(roles.container).l<SceneColor::lab(base).l);
  }
 }
 // Scene headers must be perceptually distinct from their child bands.
 // Check rendered pixels at the same point on each row, not just tokens.
 for(const auto base:{QColor("#302b3d"),QColor("#f3ebe2")}){
  QPalette themed;
  themed.setColor(QPalette::Base,base);
  themed.setColor(QPalette::AlternateBase,base.lightness()<128?QColor("#3a3449"):QColor("#e6ddd4"));
  themed.setColor(QPalette::Highlight,base.lightness()<128?QColor("#bd95f2"):QColor("#68469c"));
  themed.setColor(QPalette::WindowText,base.lightness()<128?QColor("#ece7f6"):QColor("#332b39"));
  themed.setColor(QPalette::HighlightedText,base.lightness()<128?QColor("#292137"):QColor("#ffffff"));
  Row parent("Active scene",true,true,0), child("Selected source",false,true,1),
      sibling("Unselected scene",true,false,0), ordinary("Source",false,false,1);
  parent.setCardHeader(true);
  child.setBranchColor({},false,false);ordinary.setBranchColor({},false,true);
  unscene::RowStripes stripes;stripes.sources=true;
  ordinary.setStripe(stripes,true,true);
  for(auto*r:{&parent,&child,&sibling,&ordinary}){
   r->setPalette(themed);r->resize(280,44);r->show();app.processEvents();
   QEvent leave(QEvent::Leave);QApplication::sendEvent(r,&leave);
  }
  parent.setSelected(true);child.setSelected(true);
  app.processEvents();
  auto sample=[](Row &row){return row.grab().toImage().pixelColor(260,22);};
  const auto parentFace=sample(parent),childFace=sample(child),headerFace=sample(sibling),bandFace=sample(ordinary);
  QEvent leave(QEvent::Leave);
  auto flatParent=parent.grab().toImage(),flatChild=child.grab().toImage(),flatOrdinary=ordinary.grab().toImage(),flatSibling=sibling.grab().toImage();
  app.setStyleSheet("/* colorway-soft-touch-v1: shared Neumorphic material */");app.processEvents();
  for(auto*r:{&parent,&child,&ordinary,&sibling})QApplication::sendEvent(r,&leave);
  auto raised=sibling.grab().toImage(),recessed=child.grab().toImage();
  CHECK(raised!=flatSibling&&recessed!=flatChild&&parent.grab().toImage()!=flatParent);
  CHECK(ordinary.grab().toImage()==flatOrdinary);
  CHECK(sample(parent)==parentFace&&sample(child)==childFace&&sample(sibling)==headerFace);
  CHECK(SceneColor::luminance(raised.pixelColor(240,4))>SceneColor::luminance(raised.pixelColor(240,raised.height()-5)));
  CHECK(SceneColor::luminance(recessed.pixelColor(240,4))<SceneColor::luminance(recessed.pixelColor(240,recessed.height()-5)));
  app.setStyleSheet({});app.processEvents();
  for(auto*r:{&parent,&child,&ordinary,&sibling})QApplication::sendEvent(r,&leave);
  CHECK(sibling.grab().toImage()==flatSibling&&child.grab().toImage()==flatChild);

  CHECK(parentFace==themed.color(QPalette::Highlight));
  CHECK(std::abs(SceneColor::lab(parentFace).l-SceneColor::lab(childFace).l)>=.10);
  CHECK(std::abs(SceneColor::lab(headerFace).l-SceneColor::lab(bandFace).l)>=.09);
  CHECK(surfaceContrast(childFace,child.inkColor())>=4.5);
  CHECK(surfaceContrast(parentFace,parent.inkColor())>=4.5);
  CHECK(surfaceContrast(headerFace,sibling.inkColor())>=4.5);
  CHECK(surfaceContrast(bandFace,ordinary.inkColor())>=4.5);
  CHECK(childFace!=bandFace);
  QWidget sampleHost;auto*layout=new QVBoxLayout(&sampleHost);layout->setSpacing(0);layout->setContentsMargins(0,0,0,0);
  for(auto*r:{&parent,&child,&ordinary,&sibling})layout->addWidget(r);
  sampleHost.resize(280,180);sampleHost.show();app.processEvents();
  if(qEnvironmentVariableIsSet("UNSCENE_HIERARCHY_SCREENSHOTS"))sampleHost.grab().save(qEnvironmentVariable("UNSCENE_HIERARCHY_SCREENSHOTS")+(base.lightness()<128?"/dark.png":"/light.png"));
  for(auto*r:{&parent,&child,&ordinary,&sibling}){layout->removeWidget(r);r->setParent(nullptr);}
 }
 // Theme-default scenes must use the native accent and track theme changes.
 QPalette defaultTheme;
 defaultTheme.setColor(QPalette::Base,QColor("#242424"));
 defaultTheme.setColor(QPalette::WindowText,QColor("#e5e5e5"));
 defaultTheme.setColor(QPalette::Highlight,QColor("#da5291"));
 auto pink=sceneSurfaceRoles(defaultTheme,{});
 CHECK(pink.container==sceneSurfaceRoles(defaultTheme,defaultTheme.color(QPalette::Highlight)).container);
 Row defaultHeader("Theme scene",true,false,0);
 defaultHeader.setPalette(defaultTheme);defaultHeader.resize(260,40);defaultHeader.show();app.processEvents();
 QEvent leave(QEvent::Leave);QApplication::sendEvent(&defaultHeader,&leave); CHECK(defaultHeader.grab().toImage().pixelColor(12,20).rgb()==pink.header.rgb());
 defaultTheme.setColor(QPalette::Highlight,QColor("#43bda9"));
 auto teal=sceneSurfaceRoles(defaultTheme,{});
 CHECK(teal.container!=pink.container&&teal.header!=pink.header);
 defaultHeader.setPalette(defaultTheme);app.processEvents();
 CHECK(defaultHeader.grab().toImage().pixelColor(12,20).rgb()==teal.header.rgb());
 CHECK(!defaultHeader.accent().isValid());
 Row defaultChild("Child",false,false,1);defaultChild.setBranchColor({},true,true);
 defaultChild.setPalette(defaultTheme);defaultChild.resize(260,40);defaultChild.show();app.processEvents();
 QApplication::sendEvent(&defaultChild,&leave);
 CHECK(defaultChild.grab().toImage().pixelColor(12,20).rgb()==teal.container.rgb());
 defaultChild.setPalette(p);app.processEvents();
 CHECK(defaultChild.grab().toImage().pixelColor(12,20).rgb()==sceneSurfaceRoles(p,{}).container.rgb());
 const QColor custom("#cc9955");
 defaultHeader.setAccent(custom);app.processEvents();
 auto before=sceneSurfaceRoles(defaultTheme,custom).header;
 defaultTheme.setColor(QPalette::Highlight,QColor("#5599ff"));defaultHeader.setPalette(defaultTheme);app.processEvents();
 CHECK(defaultHeader.grab().toImage().pixelColor(12,20).rgb()==before.rgb());
 // Branch surfaces inherit their owning scene, not the source UUID.
 QWidget canvas;canvas.setStyleSheet("QWidget#branchFixture {background:#20242a;}");canvas.setObjectName("branchFixture");
 Row branch("Child",false,false,1,&canvas);branch.setPalette(p);branch.setBranchColor(QColor("#e05050"),true,true);
 branch.resize(260,44);canvas.resize(260,44);canvas.show();app.processEvents();
 auto red=canvas.grab().toImage();
 CHECK(red.pixelColor(12,22).red()>red.pixelColor(12,22).blue());
 CHECK(red.pixelColor(0,0)!=red.pixelColor(12,22));
 branch.setBranchColor(QColor("#5080e0"),true,true);app.processEvents();
 auto blue=canvas.grab().toImage();CHECK(blue.pixelColor(12,22).blue()>blue.pixelColor(12,22).red());
 branch.setBranchColor({},true,true);app.processEvents();CHECK(canvas.grab().toImage().pixelColor(12,22)!=blue.pixelColor(12,22));
 host.setStyleSheet("QToolButton { icon-size: 24px; padding: 9px; border: 3px solid #2468ac; border-radius: 0px; background: #123456; }");
 app.processEvents();auto squareBefore=button->grab().toImage();
 button->setCircular(true);app.processEvents();CHECK(button->sizeHint().width()==button->sizeHint().height());
 auto circular=button->grab().toImage();
 CHECK(circular.pixelColor(1,1)!=squareBefore.pixelColor(1,1));
 // Row controls use the owning surface, not the global gray button fill.
 QWidget tonalHost;tonalHost.setStyleSheet("QWidget#tonalHost {background:#512d45;} QToolButton {background:#777777; padding:5px;}");
 tonalHost.setObjectName("tonalHost");auto*tonalLayout=new QHBoxLayout(&tonalHost);
 auto*chevron=new GlyphButton("right",&tonalHost);chevron->setCircular(true);tonalLayout->addWidget(chevron);
 chevron->setTonalColors(QColor("#512d45"),QColor("#f9d9ed"));
 tonalHost.show();app.processEvents();QApplication::sendEvent(chevron,&leave);
 const auto rest=tonalHost.grab().toImage();const QPoint sample=chevron->pos()+QPoint(chevron->width()/2,3);
 CHECK(rest.pixelColor(sample)==QColor("#512d45"));
 QEnterEvent enter(QPointF(10,10),QPointF(10,10),QPointF(10,10));QApplication::sendEvent(chevron,&enter);
 CHECK(tonalHost.grab().toImage().pixelColor(sample)!=rest.pixelColor(sample));
 QApplication::sendEvent(chevron,&leave);
 auto*live=new GlyphButton("live",&tonalHost);live->setCircular(true);live->setTonalColors(QColor("#512d45"),QColor("#f9d9ed"));tonalLayout->addWidget(live);
 app.processEvents();QApplication::sendEvent(live,&leave);
 CHECK(tonalHost.grab().toImage().pixelColor(live->pos()+QPoint(live->width()/2,3))!=QColor("#512d45"));
 // A plain row may inherit WindowText for a different surface. Hover
 // overlays must also preserve text contrast on the actual painted face.
 QWidget contrastHost;contrastHost.setObjectName("contrastHost");
 contrastHost.setStyleSheet("QWidget#contrastHost { background:#242424; }");
 QPalette edge;edge.setColor(QPalette::Base,QColor("#242424"));
 edge.setColor(QPalette::WindowText,QColor("#242424"));
 edge.setColor(QPalette::Highlight,QColor("#eeeeee"));
 Row low("Plain source",false,false,0,&contrastHost);
 low.setPalette(edge);low.resize(280,44);contrastHost.resize(280,44);
 contrastHost.show();app.processEvents();
 QApplication::sendEvent(&low,&leave);
 CHECK(surfaceContrast(low.inkColor(),QColor("#242424"))>=4.5);
 edge.setColor(QPalette::WindowText,QColor("#909090"));
 low.setPalette(edge);app.processEvents();
 QApplication::sendEvent(&low,&leave);
 CHECK(surfaceContrast(low.inkColor(),QColor("#242424"))>=4.5);
 QApplication::sendEvent(&low,&enter);app.processEvents();
 auto hoverFace=contrastHost.grab().toImage().pixelColor(260,22);
 CHECK(hoverFace!=QColor("#242424"));
 CHECK(surfaceContrast(low.name->palette().color(QPalette::WindowText),hoverFace)>=4.5);
 QApplication::sendEvent(&low,&leave);
 CHECK(surfaceContrast(low.name->palette().color(QPalette::WindowText),QColor("#242424"))>=4.5);
 return 0;
}
