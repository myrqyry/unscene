#include "../src/row.hpp"
#include "../src/media-health.hpp"
#include <QApplication>
#include "widget-events.hpp"
#include <cassert>
#include <cstdio>
#include <QDebug>
static int fail(int code,int line){std::fprintf(stderr,"row-test failed at line %d (case %d)\n",line,code);return code;}
int main(int argc,char**argv) {
 QApplication app(argc,argv);
 // Category glyphs follow the row ink through selection, palette and
 // tonal changes. A subsequently supplied thumbnail is never recolored.
 Row category("Native fallback",true,false,0);
 QPalette palette;palette.setColor(QPalette::Base,QColor("#242424"));
 palette.setColor(QPalette::WindowText,QColor("#cfcfcf"));
 palette.setColor(QPalette::Highlight,QColor("#efad70"));
 palette.setColor(QPalette::HighlightedText,QColor("#332211"));
 category.setPalette(palette);
 QPixmap marker(16,16);marker.fill(Qt::transparent);
 {QPainter p(&marker);p.fillRect(3,3,10,10,Qt::blue);}
 // White is a valid first ink, never a sentinel for an unpainted mask.
 SourceArtworkLabel whiteGlyph(&category);
 whiteGlyph.setGlyphPixmap(marker,Qt::white);
 if(whiteGlyph.artworkPixmap().isNull()||whiteGlyph.artworkPixmap().toImage().pixelColor(8,8)!=QColor(Qt::white))return fail(107,__LINE__);
 category.setArtworkGlyph(marker);
 auto correct=[&]{auto image=category.thumb->artworkPixmap().toImage();return !image.isNull()&&image.pixelColor(8,8)==category.inkColor()&&image.pixelColor(0,0).alpha()==0;};
 if(!correct())return fail(100,__LINE__);
 category.setSelected(true);if(!correct())return fail(101,__LINE__);
 category.setSelected(false);category.setAccent(QColor("#ef62bb"));if(!correct())return fail(102,__LINE__);
 palette.setColor(QPalette::Base,QColor("#f5efe8"));palette.setColor(QPalette::WindowText,QColor("#333344"));
 category.setPalette(palette);app.processEvents();if(!correct())return fail(103,__LINE__);
 QPixmap hiDpi(32,32);hiDpi.fill(Qt::transparent);hiDpi.setDevicePixelRatio(2);
 {QPainter p(&hiDpi);p.fillRect(3,3,10,10,Qt::red);}
 category.setArtworkGlyph(hiDpi);
 if(category.thumb->artworkPixmap().devicePixelRatio()!=2||category.thumb->artworkPixmap().toImage().pixelColor(16,16)!=category.inkColor())return fail(105,__LINE__);
 // Verify the rendered label too, not just the retained high-DPI buffer.
 category.show();app.processEvents();
 auto artworkCenter=[&]{const auto image=category.thumb->grab().toImage();return image.pixelColor(image.width()/2,image.height()/2);};
 if(artworkCenter()!=category.inkColor())return fail(108,__LINE__);
 category.thumb->setDimmed(true);app.processEvents();
 if(artworkCenter()==category.inkColor())return fail(109,__LINE__);
 category.thumb->setDimmed(false);app.processEvents();
 if(artworkCenter()!=category.inkColor())return fail(110,__LINE__);
 category.hide();
 category.setArtworkGlyph({});if(!category.thumb->artworkPixmap().isNull())return fail(106,__LINE__);
 QPixmap thumbnail(16,16);thumbnail.fill(Qt::green);category.thumb->setPixmap(thumbnail);
 category.setSelected(true);if(category.thumb->artworkPixmap().toImage().pixelColor(8,8)!=QColor(Qt::green))return fail(104,__LINE__);
 int activated=0,expanded=0,properties=0;
 Row scene("Scene",true,false,0);
 scene.addHover("Activate","arrow-right",[&]{++activated;});
 scene.onBody=[&]{++expanded;};
 scene.show(); app.processEvents();
 TestEvents::mouseClick(scene.name,Qt::LeftButton);
 if(expanded!=1 || activated!=0) return fail(1,__LINE__);
 scene.hoverButtons[0]->click();
 if(activated!=1 || expanded!=1) return fail(2,__LINE__);
 int transitions=0;scene.onDoubleClick=[&]{++transitions;};
 TestEvents::mouseClick(scene.name,Qt::LeftButton);
 TestEvents::mouse(scene.name,QEvent::MouseButtonDblClick,Qt::LeftButton);
 TestEvents::mouseRelease(scene.name,Qt::LeftButton);
 if(transitions!=1||expanded!=2||activated!=1)return fail(93,__LINE__);
 TestEvents::mouse(scene.name,QEvent::MouseButtonDblClick,Qt::RightButton);
 if(transitions!=1)return fail(94,__LINE__);
 Row item("Source",false,false,1);
 item.addSecondary("Properties","properties",[&]{++properties;});
 item.onBody=[&]{item.setExpanded(!item.expanded());};
 item.show(); app.processEvents();
 if(item.expanded()) return fail(3,__LINE__);
 TestEvents::mouseClick(item.name,Qt::LeftButton);
 if(!item.expanded() || item.secondary->isHidden()) return fail(4,__LINE__);
 item.secondaryButtons[0]->click();
 if(properties!=1 || !item.expanded()) return fail(5,__LINE__);
 TestEvents::mouseClick(item.name,Qt::LeftButton);
 if(item.expanded())return fail(6,__LINE__);
 // First release selects; double-click opens exactly once, and the
 // second release must not toggle the selected source back off.
 int openedProperties=0;item.onDoubleClick=[&]{++openedProperties;};
 for(auto *target:{static_cast<QWidget*>(item.name),static_cast<QWidget*>(item.thumb)}){
  item.setExpanded(false);item.settleMotion();app.processEvents();
  TestEvents::mouseClick(target,Qt::LeftButton);
  TestEvents::mouse(target,QEvent::MouseButtonDblClick,Qt::LeftButton);
  TestEvents::mouseRelease(target,Qt::LeftButton);
  if(!item.expanded())return fail(90,__LINE__);
 }
 if(openedProperties!=2)return fail(91,__LINE__);
 TestEvents::mouse(item.name,QEvent::MouseButtonDblClick,Qt::RightButton);
 if(openedProperties!=2)return fail(92,__LINE__);
 item.setExpanded(false);item.settleMotion();
 // A cancelled press must not expand a row on its eventual release.
 TestEvents::mousePress(item.name,Qt::LeftButton);
 item.cancelGesture();
 TestEvents::mouseRelease(item.name,Qt::LeftButton);
 if(item.expanded())return fail(7,__LINE__);
 // A narrow expanded source still exposes every action, including trash.
 Row narrowTools("Narrow source",false,true,2);
 for(int i=0;i<10;++i)narrowTools.addSecondary(QString::number(i),i==9?"trash":"properties",[]{});
 narrowTools.setMotionDuration(0);narrowTools.resize(200,180);narrowTools.show();app.processEvents();
 narrowTools.setExpanded(true);narrowTools.settleMotion();app.processEvents();
 for(auto*b:narrowTools.secondaryButtons)
  if(!narrowTools.secondary->rect().contains(QRect(b->mapTo(narrowTools.secondary,QPoint()),b->size())))return fail(95,__LINE__);
 if(narrowTools.secondaryButtons.last()->geometry().y()<=narrowTools.secondaryButtons.first()->geometry().y())return fail(96,__LINE__);
 Row live("Program",true,false,0);
 live.addSceneActivation(true,false,false,[&]{++activated;});
 live.show();app.processEvents();
 QEvent leave(QEvent::Leave);QApplication::sendEvent(&live,&leave);
 auto*indicator=live.hoverButtons.first();
 if(indicator->isHidden()||indicator->accessibleName()!="Live scene")return fail(8,__LINE__);
 indicator->click();
 if(activated!=1)return fail(9,__LINE__);
 Row studio("Program",true,false,0);
 studio.addSceneActivation(true,true,false,[&]{++activated;});
 studio.show();app.processEvents();QApplication::sendEvent(&studio,&leave);
 if(studio.hoverButtons.first()->isHidden())return fail(10,__LINE__);
 studio.hoverButtons.first()->click();if(activated!=2)return fail(11,__LINE__);
 Row inactive("Other",true,false,0);
 inactive.addSceneActivation(false,false,false,[&]{++activated;});
 inactive.show();app.processEvents();QApplication::sendEvent(&inactive,&leave);
 if(!inactive.hoverButtons.first()->isHidden())return fail(12,__LINE__);
 QPalette pal;pal.setColor(QPalette::Base,QColor("#242424"));pal.setColor(QPalette::WindowText,QColor("#eeeeee"));
 pal.setColor(QPalette::Highlight,QColor("#774466"));pal.setColor(QPalette::HighlightedText,Qt::white);
 Row hidden("Hidden source",false,false,1);hidden.setPalette(pal);
 hidden.setBranchColor(QColor("#e05090"),true,true);
 hidden.addHover("Show source","eye-off",[]{},true);
 QPixmap art(20,20);art.fill(Qt::white);hidden.thumb->setPixmap(art);
 hidden.resize(320,44);hidden.show();app.processEvents();
 QApplication::sendEvent(&hidden,&leave);
 const auto full=hidden.inkColor();const auto visibleArt=hidden.thumb->grab().toImage().pixelColor(hidden.thumb->width()/2,hidden.thumb->height()/2);
 hidden.setSourceVisible(false);app.processEvents();
 if(hidden.inkColor()==full||surfaceContrast(hidden.inkColor(),sceneSurfaceRoles(pal,QColor("#e05090")).container)<4.5)return fail(13,__LINE__);
 if(hidden.thumb->grab().toImage().pixelColor(hidden.thumb->width()/2,hidden.thumb->height()/2)==visibleArt)return fail(14,__LINE__);
 if(hidden.hoverButtons.first()->isHidden()||!hidden.hoverButtons.first()->isEnabled())return fail(15,__LINE__);
 hidden.setSelected(true);if(surfaceContrast(hidden.inkColor(),hidden.selectionSurface())<4.5)return fail(16,__LINE__);
 hidden.setSelected(false);hidden.setSourceVisible(true);app.processEvents();
 if(hidden.inkColor()!=full||hidden.thumb->grab().toImage().pixelColor(hidden.thumb->width()/2,hidden.thumb->height()/2)!=visibleArt)return fail(17,__LINE__);
 QFont base=app.font();base.setPointSizeF(12);
 auto sceneFont=rowTypography(base,TypographyRole::Scene);
 auto sourceFont=rowTypography(base,TypographyRole::Source);
 auto metaFont=rowTypography(base,TypographyRole::Status);
 auto tabFont=rowTypography(base,TypographyRole::Tab);
 if(sceneFont.weight()<=sourceFont.weight()||sceneFont.pointSizeF()<sourceFont.pointSizeF()*1.14||metaFont.pointSizeF()<10||tabFont.weight()<=sourceFont.weight())return fail(18,__LINE__);
 base.setPixelSize(16);
 if(rowTypography(base,TypographyRole::Status).pixelSize()<13||rowTypography(base,TypographyRole::Scene).pixelSize()<18)return fail(19,__LINE__);
 Row sceneTools("Scene tools",true,false,0);
 int shortcut=0,disclosed=0;
 sceneTools.onDisclosure=[&]{++disclosed;};
 sceneTools.addSecondary("Transition in","transition-in",[&]{++shortcut;});
 sceneTools.setExpanded(true);sceneTools.settleMotion();sceneTools.show();app.processEvents();
 if(sceneTools.secondary->isHidden())return fail(20,__LINE__);
 sceneTools.secondaryButtons.first()->click();if(shortcut!=1)return fail(21,__LINE__);
 sceneTools.setExpanded(false);sceneTools.settleMotion();if(!sceneTools.secondary->isHidden()&&sceneTools.secondary->isVisible())return fail(22,__LINE__);
 Row compact("Scene title",true,false,0);
 compact.setPalette(pal);compact.setAutoFillBackground(true);
 compact.setDisclosure(true,false);
 compact.addSceneActivation(true,false,false,[]{});
 compact.addHover("Add source","plus",[]{},true);
 compact.addHover("More actions","more",[]{},true);
 compact.resize(400,compact.sizeHint().height());compact.show();app.processEvents();
 auto *activation=compact.hoverButtons.first();
 if(activation->geometry().right()<=compact.hoverButtons.last()->geometry().right())return fail(23,__LINE__);
 auto margins=compact.layout()->contentsMargins();
 if(margins.top()>2||margins.bottom()>2||margins.left()>6||margins.right()>6)return fail(24,__LINE__);
 if(compact.name->fontMetrics().height()>compact.name->height())return fail(25,__LINE__);
 compact.setSelected(true);app.processEvents();
 auto surface=compact.grab().toImage();
 if(surface.pixelColor(0,0)==surface.pixelColor(surface.width()/2,surface.height()/2))return fail(26,__LINE__);
 // Entire header (including the outside padding and status) toggles
 // the hierarchy, while buttons remain independent.
 Row header("Card",true,false,0);header.setPalette(pal);
 header.setDisclosure(true,true);header.setStatus("PREVIEW");
 header.addSecondary("In transition","transition-in",[&]{++shortcut;});
 int toggled=0;header.onBody=[&]{++toggled;};header.resize(360,header.sizeHint().height());header.show();app.processEvents();
 TestEvents::mouseClick(&header,Qt::LeftButton);if(toggled!=1)return fail(27,__LINE__);
 auto*status=header.findChild<QLabel*>("unscene-row-status");
 if(!status||!status->isVisible())return fail(28,__LINE__);
 TestEvents::mouseClick(status,Qt::LeftButton);if(toggled!=2)return fail(28,__LINE__);
 header.setExpanded(true);header.settleMotion();app.processEvents();
 TestEvents::mouseClick(header.secondary,Qt::LeftButton);if(toggled!=3)return fail(29,__LINE__);
 header.secondaryButtons.first()->click();if(toggled!=3||shortcut!=2)return fail(30,__LINE__);
 header.setNote("Private",[&]{++shortcut;});header.findChild<QToolButton*>("unscene-note")->click();
 if(toggled!=3||shortcut!=3)return fail(31,__LINE__);
 header.addSceneActivation(true,false,false,[]{});
 app.processEvents();TestEvents::mouseClick(header.hoverButtons.last(),Qt::LeftButton);
 if(toggled!=3)return fail(34,__LINE__);
 // A drag beginning on the title is still a drag, not a toggle.
 int drops=0;header.onDragMove=[](QPoint){return true;};header.onDrop=[&](QPoint){++drops;};
 TestEvents::mousePress(header.name,Qt::LeftButton);
 auto start=header.name->rect().center(),end=start+QPoint(25,0);
 QMouseEvent move(QEvent::MouseMove,QPointF(end),QPointF(header.name->mapToGlobal(end)),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(header.name,&move);TestEvents::mouseRelease(header.name,Qt::LeftButton);
 if(toggled!=3||drops!=1)return fail(35,__LINE__);
 // Joined card geometry: the header has square lower corners; the first
 // source has square upper corners, the last source rounds the bottom.
 header.setAutoFillBackground(true);header.setExpanded(false);header.settleMotion();header.resize(360,header.sizeHint().height());
 header.setCardHeader(false);app.processEvents();auto closed=header.grab().toImage();
 header.setCardHeader(true);app.processEvents();auto joined=header.grab().toImage();
 const int x=4,y=joined.height()-2;
 if(closed.pixelColor(x,y)==joined.pixelColor(x,y))return fail(32,__LINE__);
 Row firstSource("First",false,false,1),lastSource("Last",false,false,1);
 for(auto*r:{&firstSource,&lastSource}){r->setPalette(pal);r->setAutoFillBackground(true);r->resize(360,32);r->show();}
 firstSource.setBranchColor({},false,false);lastSource.setBranchColor({},false,true);app.processEvents();
 const auto firstImage=firstSource.grab().toImage(),lastImage=lastSource.grab().toImage();
 if(firstImage.pixelColor(4,1)!=lastImage.pixelColor(4,1)||firstImage.pixelColor(4,firstImage.height()-1)==lastImage.pixelColor(4,lastImage.height()-1))return fail(33,__LINE__);
 // Reduce per-level left padding without shrinking artwork or row controls.
 Row level0("Scene",true,false,0),level1("Source",false,false,1),level2("Nested",false,false,2),level3("Deep",false,false,3);
 for(auto*r:{&level0,&level1,&level2,&level3}){r->resize(300,r->sizeHint().height());r->show();}
 app.processEvents();
 const auto left=[](const Row&r){return r.layout()->contentsMargins().left();};
 const int step=left(level2)-left(level1);
 if(left(level0)>4||left(level1)>12||step<5||step>8||left(level3)-left(level2)!=step)return fail(36,__LINE__);
 if(level1.thumb->width()!=level2.thumb->width()||level1.thumb->height()!=level2.thumb->height())return fail(37,__LINE__);
 if(level1.name->width()<=level2.name->width()||level1.name->width()<180)return fail(38,__LINE__);
 // Enlarged scene text is a paint-only change: no extra row space.
 Row title("Gameplay",true,false,0);
 title.setDisclosure(true,false);title.addSceneActivation(true,false,false,[]{});
 title.addHover("Add source","plus",[]{},true);title.addHover("More actions","more",[]{},true);
 title.resize(440,title.sizeHint().height());title.show();app.processEvents();
 const auto oldHeight=title.sizeHint().height(),oldLabelHeight=title.name->height();
 const auto oldArt=title.thumb->geometry(),oldButton=title.hoverButtons.first()->geometry();
 const auto oldFont=title.name->font();
 title.setSceneTitlePresentation(true);app.processEvents();
 if(title.sizeHint().height()!=oldHeight||title.name->height()!=oldLabelHeight||title.thumb->geometry()!=oldArt||title.hoverButtons.first()->geometry()!=oldButton)return fail(39,__LINE__);
 const auto painted=title.name->displayFont();
 if(painted.pointSizeF()>0?painted.pointSizeF()<=oldFont.pointSizeF():painted.pixelSize()<=oldFont.pixelSize())return fail(40,__LINE__);
 if(QFontMetrics(painted).height()>title.name->height())return fail(41,__LINE__);
 if(!(title.name->alignment()&Qt::AlignHCenter))return fail(42,__LINE__);
 // Center on the header whenever there is room; keep long titles inside
 // the title slot instead of painting over the controls.
 auto textBounds=title.name->displayTextRect();
 if(qAbs(title.name->mapTo(&title,textBounds.center()).x()-title.rect().center().x())>1)return fail(43,__LINE__);
 title.name->setFullText("Very long scene title that should elide rather than overlap other controls");
 title.resize(240,oldHeight);app.processEvents();
 if(!title.name->rect().contains(title.name->displayTextRect())||!title.name->text().endsWith(QChar(0x2026)))return fail(44,__LINE__);
 if(item.name->alignment()&Qt::AlignHCenter)return fail(45,__LINE__);
 // A real scene header must not reserve hidden button/chevron widths.
 // A title short enough for the native font must fit at this width;
 // long-title elision is exercised separately above.
 Row artFirst("Scene layout",true,false,0);
 artFirst.useHoverSceneDisclosure();
 artFirst.setDisclosure(true,false);
 artFirst.setSceneTitlePresentation(true);
 artFirst.addSceneActivation(false,false,false,[]{});
 artFirst.addHover("Add source","plus",[]{});
 artFirst.addHover("More actions","more",[]{});
 artFirst.resize(324,artFirst.sizeHint().height());artFirst.show();app.processEvents();
 auto*chevron=artFirst.findChild<QToolButton*>("unscene-disclosure");
 if(!chevron)return fail(46,__LINE__);
 QApplication::sendEvent(&artFirst,&leave);app.processEvents();
 if(!chevron->isHidden()||!chevron->testAttribute(Qt::WA_TransparentForMouseEvents))return fail(47,__LINE__);
 const auto artworkBounds=artFirst.thumb->geometry(),titleBounds=artFirst.name->geometry();
 const int rowHeight=artFirst.sizeHint().height();
 if(artFirst.name->text()!="Scene layout"||titleBounds.width()<artFirst.width()-artworkBounds.width()-20){
  qWarning()<<"hover title"<<artFirst.name->text()<<"label"<<titleBounds<<"art"<<artworkBounds<<"row"<<artFirst.width()<<"advance"<<QFontMetrics(artFirst.name->displayFont()).horizontalAdvance("Scene layout");
  return fail(53,__LINE__);
 }
 if(artFirst.name->displayFont().weight()<QFont::Bold)return fail(54,__LINE__);
 QEnterEvent enter(QPointF(2,2),QPointF(2,2),QPointF(artFirst.mapToGlobal(QPoint(2,2))));
 QApplication::sendEvent(&artFirst,&enter);app.processEvents();
 if(chevron->isHidden()||!artFirst.thumb->isHidden()||!artworkBounds.contains(chevron->geometry().center()))return fail(48,__LINE__);
 if(artFirst.thumb->geometry()!=artworkBounds||artFirst.name->geometry()!=titleBounds||artFirst.sizeHint().height()!=rowHeight)return fail(49,__LINE__);
 if(!titleBounds.intersects(artFirst.hoverButtons.last()->geometry())||artFirst.name->text()!="Scene layout")return fail(55,__LINE__);
 int bodyClicks=0,disclosureClicks=0;
 artFirst.onBody=[&]{++bodyClicks;};artFirst.onDisclosure=[&]{++disclosureClicks;};
 chevron->click();TestEvents::mouseClick(artFirst.name,Qt::LeftButton);
 if(bodyClicks!=1||disclosureClicks!=1)return fail(50,__LINE__);
 QApplication::sendEvent(&artFirst,&leave);artFirst.setDisclosure(true,true);app.processEvents();
 if(!chevron->isHidden()||artFirst.thumb->isHidden()||artFirst.name->geometry()!=titleBounds)return fail(51,__LINE__);
 TestEvents::mouseClick(artFirst.thumb,Qt::LeftButton);if(bodyClicks!=2)return fail(56,__LINE__);
 Row folder("Folder",true,false,0);folder.setDisclosure(true,false);folder.show();app.processEvents();
 auto*folderChevron=folder.findChild<QToolButton*>("unscene-disclosure");
 QApplication::sendEvent(&folder,&leave);
 if(!folderChevron||folderChevron->isHidden()||folderChevron->geometry().left()>=folder.thumb->geometry().left())return fail(52,__LINE__);
 // Expanded rows retain their first-line actions even after the
 // pointer moves into another row; collapsing restores hover-only behavior.
 for(bool sceneRow:{true,false}){
  Row row("Expanded row",sceneRow,false,0);
  if(sceneRow)row.useHoverSceneDisclosure();
  row.addHover("Action","more",[]{});
  row.addHover("Persistent","eye-off",[]{},true);
  row.addSecondary("Secondary","filters",[]{});
  row.resize(300,row.sizeHint().height());row.show();app.processEvents();
  QApplication::sendEvent(&row,&leave);
  if(!row.hoverButtons.first()->isHidden())return fail(57,__LINE__);
  row.setExpanded(true);row.settleMotion();app.processEvents();
  if(row.hoverButtons.first()->isHidden()||row.hoverButtons.first()->testAttribute(Qt::WA_TransparentForMouseEvents))return fail(58,__LINE__);
  QApplication::sendEvent(&row,&enter);QApplication::sendEvent(&row,&leave);app.processEvents();
  if(row.hoverButtons.first()->isHidden()||row.hoverButtons.first()->testAttribute(Qt::WA_TransparentForMouseEvents))return fail(59,__LINE__);
  row.addHover("Added while expanded","properties",[]{});
  if(row.hoverButtons.last()->isHidden())return fail(60,__LINE__);
  row.setExpanded(false);row.settleMotion();app.processEvents();
  if(!row.hoverButtons.first()->isHidden()||!row.hoverButtons.last()->isHidden()||row.hoverButtons[1]->isHidden())return fail(61,__LINE__);
  QApplication::sendEvent(&row,&enter);row.setExpanded(true);row.setExpanded(false);
  if(row.hoverButtons.first()->isHidden())return fail(62,__LINE__);
  QApplication::sendEvent(&row,&leave);
  if(!row.hoverButtons.first()->isHidden())return fail(63,__LINE__);
 }
 if(unscene::mediaHealthDetail("startup_stalled",100)!="Media playback: VOD startup stalled")return fail(66,__LINE__);
 if(!unscene::mediaHealthDetail("startup_stalled",2001).isEmpty()||
    !unscene::mediaHealthDetail("live_unverified",100).isEmpty()||
    !unscene::mediaHealthDetail("paused",100).isEmpty()||
    !unscene::mediaHealthDetail("error",-1).isEmpty())return fail(67,__LINE__);
 Row media("Media source",false,false,1);
 media.resize(300,media.sizeHint().height());media.show();app.processEvents();
 auto*badge=media.findChild<QLabel*>("unscene-row-status");
 const auto height=media.sizeHint().height();
 media.setStatus("!", "Media playback: VOD clock stalled");app.processEvents();
 if(!badge||!badge->isVisible()||badge->text()!="!"||
    badge->toolTip()!="Media playback: VOD clock stalled"||
    badge->accessibleName()!=badge->toolTip()||media.sizeHint().height()!=height)return fail(64,__LINE__);
 media.setStatus("");app.processEvents();
 if(!badge->isHidden()||!badge->toolTip().isEmpty()||media.sizeHint().height()!=height)return fail(65,__LINE__);
 return 0;
}
