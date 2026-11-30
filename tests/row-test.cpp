#include "../src/row.hpp"
#include "../src/media-health.hpp"
#include <QApplication>
#include "widget-events.hpp"
#include <cassert>
int main(int argc,char**argv) {
 QApplication app(argc,argv);
 int activated=0,expanded=0,properties=0;
 Row scene("Scene",true,false,0);
 scene.addHover("Activate","arrow-right",[&]{++activated;});
 scene.onBody=[&]{++expanded;};
 scene.show(); app.processEvents();
 TestEvents::mouseClick(scene.name,Qt::LeftButton);
 if(expanded!=1 || activated!=0) return 1;
 scene.hoverButtons[0]->click();
 if(activated!=1 || expanded!=1) return 2;
 Row item("Source",false,false,1);
 item.addSecondary("Properties","properties",[&]{++properties;});
 item.onBody=[&]{item.setExpanded(!item.expanded());};
 item.show(); app.processEvents();
 if(item.expanded()) return 3;
 TestEvents::mouseClick(item.name,Qt::LeftButton);
 if(!item.expanded() || item.secondary->isHidden()) return 4;
 item.secondaryButtons[0]->click();
 if(properties!=1 || !item.expanded()) return 5;
 TestEvents::mouseClick(item.name,Qt::LeftButton);
 if(item.expanded())return 6;
 // A cancelled press must not expand a row on its eventual release.
 TestEvents::mousePress(item.name,Qt::LeftButton);
 item.cancelGesture();
 TestEvents::mouseRelease(item.name,Qt::LeftButton);
 if(item.expanded())return 7;
 Row live("Program",true,false,0);
 live.addSceneActivation(true,false,false,[&]{++activated;});
 live.show();app.processEvents();
 QEvent leave(QEvent::Leave);QApplication::sendEvent(&live,&leave);
 auto*indicator=live.hoverButtons.first();
 if(indicator->isHidden()||indicator->accessibleName()!="Live scene")return 8;
 indicator->click();
 if(activated!=1)return 9;
 Row studio("Program",true,false,0);
 studio.addSceneActivation(true,true,false,[&]{++activated;});
 studio.show();app.processEvents();QApplication::sendEvent(&studio,&leave);
 if(studio.hoverButtons.first()->isHidden())return 10;
 studio.hoverButtons.first()->click();if(activated!=2)return 11;
 Row inactive("Other",true,false,0);
 inactive.addSceneActivation(false,false,false,[&]{++activated;});
 inactive.show();app.processEvents();QApplication::sendEvent(&inactive,&leave);
 if(!inactive.hoverButtons.first()->isHidden())return 12;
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
 if(hidden.inkColor()==full||surfaceContrast(hidden.inkColor(),sceneSurfaceRoles(pal,QColor("#e05090")).container)<4.5)return 13;
 if(hidden.thumb->grab().toImage().pixelColor(hidden.thumb->width()/2,hidden.thumb->height()/2)==visibleArt)return 14;
 if(hidden.hoverButtons.first()->isHidden()||!hidden.hoverButtons.first()->isEnabled())return 15;
 hidden.setSelected(true);if(surfaceContrast(hidden.inkColor(),hidden.selectionSurface())<4.5)return 16;
 hidden.setSelected(false);hidden.setSourceVisible(true);app.processEvents();
 if(hidden.inkColor()!=full||hidden.thumb->grab().toImage().pixelColor(hidden.thumb->width()/2,hidden.thumb->height()/2)!=visibleArt)return 17;
 QFont base=app.font();base.setPointSizeF(12);
 auto sceneFont=rowTypography(base,TypographyRole::Scene);
 auto sourceFont=rowTypography(base,TypographyRole::Source);
 auto metaFont=rowTypography(base,TypographyRole::Status);
 auto tabFont=rowTypography(base,TypographyRole::Tab);
 if(sceneFont.weight()<=sourceFont.weight()||sceneFont.pointSizeF()<sourceFont.pointSizeF()*1.14||metaFont.pointSizeF()<10||tabFont.weight()<=sourceFont.weight())return 18;
 base.setPixelSize(16);
 if(rowTypography(base,TypographyRole::Status).pixelSize()<13||rowTypography(base,TypographyRole::Scene).pixelSize()<18)return 19;
 Row sceneTools("Scene tools",true,false,0);
 int shortcut=0,disclosed=0;
 sceneTools.onDisclosure=[&]{++disclosed;};
 sceneTools.addSecondary("Transition in","transition-in",[&]{++shortcut;});
 sceneTools.setExpanded(true);sceneTools.settleMotion();sceneTools.show();app.processEvents();
 if(sceneTools.secondary->isHidden())return 20;
 sceneTools.secondaryButtons.first()->click();if(shortcut!=1)return 21;
 sceneTools.setExpanded(false);sceneTools.settleMotion();if(!sceneTools.secondary->isHidden()&&sceneTools.secondary->isVisible())return 22;
 Row compact("Scene title",true,false,0);
 compact.setPalette(pal);compact.setAutoFillBackground(true);
 compact.setDisclosure(true,false);
 compact.addSceneActivation(true,false,false,[]{});
 compact.addHover("Add source","plus",[]{},true);
 compact.addHover("More actions","more",[]{},true);
 compact.resize(400,compact.sizeHint().height());compact.show();app.processEvents();
 auto *activation=compact.hoverButtons.first();
 if(activation->geometry().right()<=compact.hoverButtons.last()->geometry().right())return 23;
 auto margins=compact.layout()->contentsMargins();
 if(margins.top()>2||margins.bottom()>2||margins.left()>6||margins.right()>6)return 24;
 if(compact.name->fontMetrics().height()>compact.name->height())return 25;
 compact.setSelected(true);app.processEvents();
 auto surface=compact.grab().toImage();
 if(surface.pixelColor(0,0)==surface.pixelColor(surface.width()/2,surface.height()/2))return 26;
 // Entire header (including the outside padding and status) toggles
 // the hierarchy, while buttons remain independent.
 Row header("Card",true,false,0);header.setPalette(pal);
 header.setDisclosure(true,true);header.setStatus("PREVIEW");
 header.addSecondary("In transition","transition-in",[&]{++shortcut;});
 int toggled=0;header.onBody=[&]{++toggled;};header.resize(360,header.sizeHint().height());header.show();app.processEvents();
 TestEvents::mouseClick(&header,Qt::LeftButton);if(toggled!=1)return 27;
 auto*status=header.findChild<QLabel*>("unscene-row-status");
 if(!status||!status->isVisible())return 28;
 TestEvents::mouseClick(status,Qt::LeftButton);if(toggled!=2)return 28;
 header.setExpanded(true);header.settleMotion();app.processEvents();
 TestEvents::mouseClick(header.secondary,Qt::LeftButton);if(toggled!=3)return 29;
 header.secondaryButtons.first()->click();if(toggled!=3||shortcut!=2)return 30;
 header.setNote("Private",[&]{++shortcut;});header.findChild<QToolButton*>("unscene-note")->click();
 if(toggled!=3||shortcut!=3)return 31;
 header.addSceneActivation(true,false,false,[]{});
 app.processEvents();TestEvents::mouseClick(header.hoverButtons.last(),Qt::LeftButton);
 if(toggled!=3)return 34;
 // A drag beginning on the title is still a drag, not a toggle.
 int drops=0;header.onDragMove=[](QPoint){return true;};header.onDrop=[&](QPoint){++drops;};
 TestEvents::mousePress(header.name,Qt::LeftButton);
 auto start=header.name->rect().center(),end=start+QPoint(25,0);
 QMouseEvent move(QEvent::MouseMove,QPointF(end),QPointF(header.name->mapToGlobal(end)),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(header.name,&move);TestEvents::mouseRelease(header.name,Qt::LeftButton);
 if(toggled!=3||drops!=1)return 35;
 // Joined card geometry: the header has square lower corners; the first
 // source has square upper corners, the last source rounds the bottom.
 header.setAutoFillBackground(true);header.setExpanded(false);header.settleMotion();header.resize(360,header.sizeHint().height());
 header.setCardHeader(false);app.processEvents();auto closed=header.grab().toImage();
 header.setCardHeader(true);app.processEvents();auto joined=header.grab().toImage();
 const int x=4,y=joined.height()-2;
 if(closed.pixelColor(x,y)==joined.pixelColor(x,y))return 32;
 Row firstSource("First",false,false,1),lastSource("Last",false,false,1);
 for(auto*r:{&firstSource,&lastSource}){r->setPalette(pal);r->setAutoFillBackground(true);r->resize(360,32);r->show();}
 firstSource.setBranchColor({},false,false);lastSource.setBranchColor({},false,true);app.processEvents();
 const auto firstImage=firstSource.grab().toImage(),lastImage=lastSource.grab().toImage();
 if(firstImage.pixelColor(4,1)!=lastImage.pixelColor(4,1)||firstImage.pixelColor(4,firstImage.height()-1)==lastImage.pixelColor(4,lastImage.height()-1))return 33;
 // Reduce per-level left padding without shrinking artwork or row controls.
 Row level0("Scene",true,false,0),level1("Source",false,false,1),level2("Nested",false,false,2),level3("Deep",false,false,3);
 for(auto*r:{&level0,&level1,&level2,&level3}){r->resize(300,r->sizeHint().height());r->show();}
 app.processEvents();
 const auto left=[](const Row&r){return r.layout()->contentsMargins().left();};
 const int step=left(level2)-left(level1);
 if(left(level0)>4||left(level1)>12||step<5||step>8||left(level3)-left(level2)!=step)return 36;
 if(level1.thumb->width()!=level2.thumb->width()||level1.thumb->height()!=level2.thumb->height())return 37;
 if(level1.name->width()<=level2.name->width()||level1.name->width()<180)return 38;
 // Enlarged scene text is a paint-only change: no extra row space.
 Row title("Gameplay",true,false,0);
 title.setDisclosure(true,false);title.addSceneActivation(true,false,false,[]{});
 title.addHover("Add source","plus",[]{},true);title.addHover("More actions","more",[]{},true);
 title.resize(440,title.sizeHint().height());title.show();app.processEvents();
 const auto oldHeight=title.sizeHint().height(),oldLabelHeight=title.name->height();
 const auto oldArt=title.thumb->geometry(),oldButton=title.hoverButtons.first()->geometry();
 const auto oldFont=title.name->font();
 title.setSceneTitlePresentation(true);app.processEvents();
 if(title.sizeHint().height()!=oldHeight||title.name->height()!=oldLabelHeight||title.thumb->geometry()!=oldArt||title.hoverButtons.first()->geometry()!=oldButton)return 39;
 const auto painted=title.name->displayFont();
 if(painted.pointSizeF()>0?painted.pointSizeF()<=oldFont.pointSizeF():painted.pixelSize()<=oldFont.pixelSize())return 40;
 if(QFontMetrics(painted).height()>title.name->height())return 41;
 if(!(title.name->alignment()&Qt::AlignHCenter))return 42;
 // Center on the header whenever there is room; keep long titles inside
 // the title slot instead of painting over the controls.
 auto textBounds=title.name->displayTextRect();
 if(qAbs(title.name->mapTo(&title,textBounds.center()).x()-title.rect().center().x())>1)return 43;
 title.name->setFullText("Very long scene title that should elide rather than overlap other controls");
 title.resize(240,oldHeight);app.processEvents();
 if(!title.name->rect().contains(title.name->displayTextRect())||!title.name->text().endsWith(QChar(0x2026)))return 44;
 if(item.name->alignment()&Qt::AlignHCenter)return 45;
 // A real scene header must not reserve hidden button/chevron widths.
 Row artFirst("Sight Diffusion Pipeline",true,false,0);
 artFirst.useHoverSceneDisclosure();
 artFirst.setDisclosure(true,false);
 artFirst.setSceneTitlePresentation(true);
 artFirst.addSceneActivation(false,false,false,[]{});
 artFirst.addHover("Add source","plus",[]{});
 artFirst.addHover("More actions","more",[]{});
 artFirst.resize(324,artFirst.sizeHint().height());artFirst.show();app.processEvents();
 auto*chevron=artFirst.findChild<QToolButton*>("unscene-disclosure");
 if(!chevron)return 46;
 QApplication::sendEvent(&artFirst,&leave);app.processEvents();
 if(!chevron->isHidden()||!chevron->testAttribute(Qt::WA_TransparentForMouseEvents))return 47;
 const auto artworkBounds=artFirst.thumb->geometry(),titleBounds=artFirst.name->geometry();
 const int rowHeight=artFirst.sizeHint().height();
 if(artFirst.name->text()!="Sight Diffusion Pipeline"||titleBounds.width()<artFirst.width()-artworkBounds.width()-20)return 53;
 if(artFirst.name->displayFont().weight()<QFont::Bold)return 54;
 QEnterEvent enter(QPointF(2,2),QPointF(2,2),QPointF(artFirst.mapToGlobal(QPoint(2,2))));
 QApplication::sendEvent(&artFirst,&enter);app.processEvents();
 if(chevron->isHidden()||!artFirst.thumb->isHidden()||!artworkBounds.contains(chevron->geometry().center()))return 48;
 if(artFirst.thumb->geometry()!=artworkBounds||artFirst.name->geometry()!=titleBounds||artFirst.sizeHint().height()!=rowHeight)return 49;
 if(!titleBounds.intersects(artFirst.hoverButtons.last()->geometry())||artFirst.name->text()!="Sight Diffusion Pipeline")return 55;
 int bodyClicks=0,disclosureClicks=0;
 artFirst.onBody=[&]{++bodyClicks;};artFirst.onDisclosure=[&]{++disclosureClicks;};
 chevron->click();TestEvents::mouseClick(artFirst.name,Qt::LeftButton);
 if(bodyClicks!=1||disclosureClicks!=1)return 50;
 QApplication::sendEvent(&artFirst,&leave);artFirst.setDisclosure(true,true);app.processEvents();
 if(!chevron->isHidden()||artFirst.thumb->isHidden()||artFirst.name->geometry()!=titleBounds)return 51;
 TestEvents::mouseClick(artFirst.thumb,Qt::LeftButton);if(bodyClicks!=2)return 56;
 Row folder("Folder",true,false,0);folder.setDisclosure(true,false);folder.show();app.processEvents();
 auto*folderChevron=folder.findChild<QToolButton*>("unscene-disclosure");
 QApplication::sendEvent(&folder,&leave);
 if(!folderChevron||folderChevron->isHidden()||folderChevron->geometry().left()>=folder.thumb->geometry().left())return 52;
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
  if(!row.hoverButtons.first()->isHidden())return 57;
  row.setExpanded(true);row.settleMotion();app.processEvents();
  if(row.hoverButtons.first()->isHidden()||row.hoverButtons.first()->testAttribute(Qt::WA_TransparentForMouseEvents))return 58;
  QApplication::sendEvent(&row,&enter);QApplication::sendEvent(&row,&leave);app.processEvents();
  if(row.hoverButtons.first()->isHidden()||row.hoverButtons.first()->testAttribute(Qt::WA_TransparentForMouseEvents))return 59;
  row.addHover("Added while expanded","properties",[]{});
  if(row.hoverButtons.last()->isHidden())return 60;
  row.setExpanded(false);row.settleMotion();app.processEvents();
  if(!row.hoverButtons.first()->isHidden()||!row.hoverButtons.last()->isHidden()||row.hoverButtons[1]->isHidden())return 61;
  QApplication::sendEvent(&row,&enter);row.setExpanded(true);row.setExpanded(false);
  if(row.hoverButtons.first()->isHidden())return 62;
  QApplication::sendEvent(&row,&leave);
  if(!row.hoverButtons.first()->isHidden())return 63;
 }
 if(unscene::mediaHealthDetail("startup_stalled",100)!="Media playback: VOD startup stalled")return 66;
 if(!unscene::mediaHealthDetail("startup_stalled",2001).isEmpty()||
    !unscene::mediaHealthDetail("live_unverified",100).isEmpty()||
    !unscene::mediaHealthDetail("paused",100).isEmpty()||
    !unscene::mediaHealthDetail("error",-1).isEmpty())return 67;
 Row media("Media source",false,false,1);
 media.resize(300,media.sizeHint().height());media.show();app.processEvents();
 auto*badge=media.findChild<QLabel*>("unscene-row-status");
 const auto height=media.sizeHint().height();
 media.setStatus("!", "Media playback: VOD clock stalled");app.processEvents();
 if(!badge||!badge->isVisible()||badge->text()!="!"||
    badge->toolTip()!="Media playback: VOD clock stalled"||
    badge->accessibleName()!=badge->toolTip()||media.sizeHint().height()!=height)return 64;
 media.setStatus("");app.processEvents();
 if(!badge->isHidden()||!badge->toolTip().isEmpty()||media.sizeHint().height()!=height)return 65;
 return 0;
}
