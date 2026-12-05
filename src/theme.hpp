#pragma once
#include <QToolButton>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>
#include <QHash>
#include <QStyleOptionToolButton>
#include <QPalette>
#include <QVariantAnimation>
#include <QEnterEvent>
#include <QPixmapCache>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QLayout>
#include "appearance.hpp"
#include "theme-action-icon.hpp"
#include "scene-palette.hpp"

inline QPixmap glyphPixmap(const QString &id,const QColor&color,int size,qreal dpr=1){
 return unscene_dockicons::mingcute(id,color,size,dpr);
}
inline bool hasVisiblePixels(const QImage&image){
 if(image.isNull())return false;
 if(!image.hasAlphaChannel())return true;
 for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)if(qAlpha(image.pixel(x,y))>8)return true;
 return false;
}
inline QColor mixColor(const QColor&a,const QColor&b,qreal t){
 return QColor::fromRgbF(a.redF()*(1-t)+b.redF()*t,a.greenF()*(1-t)+b.greenF()*t,a.blueF()*(1-t)+b.blueF()*t);
}
// Use the same resolved-QSS capability marker as Aftermarket.
inline bool unsceneSoftTouch(){
 static QString previous;static bool enabled=false;
 if(!qApp)return false;
 const auto current=qApp->styleSheet();
 if(current!=previous){previous=current;enabled=current.contains(QStringLiteral("/* colorway-soft-touch-v1:"));}
 return enabled;
}
// Match Colorway's quiet centre and short-axis shoulders, preserving
// the row's custom hue and the ink contrast at every gradient stop.
inline void paintTonalMaterial(QPainter &p,const QPainterPath &shape,const QColor &face,
                               const QColor &ink,bool recessed,qreal amount=1){
 const bool dark=SceneColor::luminance(face)<.35;
 auto fit=[&](QColor target,qreal strength){
  for(int i=0;i<10;++i){
   auto candidate=mixColor(face,target,strength*amount);
   if(surfaceContrast(candidate,ink)>=4.5)return candidate;
   strength*=.5;
  }
  return face;
 };
 const auto high=fit(Qt::white,dark?.14:.24),low=fit(Qt::black,dark?.25:.16);
 QLinearGradient bevel(0,0,0,1);bevel.setCoordinateMode(QGradient::ObjectBoundingMode);
 const qreal shoulder=qMin(recessed?.24:.15,6./qMax(1.,shape.boundingRect().height()));
 bevel.setColorAt(0,recessed?low:high);bevel.setColorAt(shoulder,face);
 bevel.setColorAt(1-shoulder,face);bevel.setColorAt(1,recessed?high:low);
 p.fillPath(shape,bevel);
}
inline int themeSpacing(const QWidget*w,Qt::Orientation orientation){
 const int value=w->style()->pixelMetric(orientation==Qt::Horizontal?QStyle::PM_LayoutHorizontalSpacing:QStyle::PM_LayoutVerticalSpacing,nullptr,w);
 return qBound(1,value<0?3:value,16);
}
inline QSize nativeItemSize(const QWidget*w,const QSize&content){
 QStyleOptionViewItem opt;opt.initFrom(w);opt.features=QStyleOptionViewItem::HasDisplay;
 opt.text="M";opt.font=w->font();opt.fontMetrics=w->fontMetrics();
 return w->style()->sizeFromContents(QStyle::CT_ItemViewItem,&opt,content,w).expandedTo(content);
}
class GlyphButton:public QToolButton{
 QString glyph;
 QIcon nativeGlyph;QPixmap nativeIndicatorGlyph;QString resolvedGlyph;int resolvedSize=0;qreal resolvedDpr=0;
 QColor tonalSurface,tonalInk;
 QVariantAnimation hoverMotion,angleMotion,alphaMotion;
 qreal hover=0,angle=0,alpha=1;
 int duration=0;
 bool actionWanted=true,circular=false,indicatorOnly=false;
 void animate(QVariantAnimation&a,qreal from,qreal to){
  a.stop();a.setStartValue(from);a.setEndValue(to);a.setDuration(qMax(1,duration));a.start();
 }
public:
 explicit GlyphButton(QString id,QWidget*parent=nullptr):QToolButton(parent),glyph(std::move(id)){
  setAutoRaise(true);setCursor(Qt::PointingHandCursor);setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);setAttribute(Qt::WA_Hover);
  setToolButtonStyle(Qt::ToolButtonIconOnly);
  // A nonempty icon allows QToolButton to calculate its native content size.
  setIcon(QIcon(glyphPixmap(glyph,palette().color(QPalette::ButtonText),16)));
  for(auto*a:{&hoverMotion,&angleMotion,&alphaMotion})a->setEasingCurve(QEasingCurve::OutCubic);
  connect(&hoverMotion,&QVariantAnimation::valueChanged,this,[this](auto v){hover=v.toReal();update();});
  connect(&angleMotion,&QVariantAnimation::valueChanged,this,[this](auto v){angle=v.toReal();update();});
  connect(&alphaMotion,&QVariantAnimation::valueChanged,this,[this](auto v){alpha=v.toReal();update();});
  connect(&alphaMotion,&QVariantAnimation::finished,this,[this]{if(!actionWanted)hide();});
 }
 void setMotionDuration(int ms){duration=ms;if(!ms){hoverMotion.stop();angleMotion.stop();alphaMotion.stop();hover=underMouse()?1:0;angle=angleMotion.endValue().isValid()?angleMotion.endValue().toReal():angle;alpha=actionWanted?1:0;if(property("always").isValid()){setVisible(actionWanted);setAttribute(Qt::WA_TransparentForMouseEvents,!actionWanted);}update();}}
 void setAngle(qreal to){if(angle==to&&!angleMotion.state())return;if(!duration||!isVisible()){angleMotion.stop();angle=to;angleMotion.setEndValue(to);update();}else if(!angleMotion.state()||angleMotion.endValue().toReal()!=to)animate(angleMotion,angle,to);}
 void revealAction(bool showAction){
  actionWanted=showAction;
  if(!duration||!parentWidget()||!parentWidget()->isVisible()){alphaMotion.stop();alpha=showAction?1:0;setVisible(showAction);setAttribute(Qt::WA_TransparentForMouseEvents,!showAction);update();return;}
  setAttribute(Qt::WA_TransparentForMouseEvents,!showAction);
  if(showAction&&isHidden()){alpha=0;show();}
  if(!showAction&&isHidden())return;
  if(alpha==qreal(showAction)){alphaMotion.stop();if(!showAction)hide();return;}
  animate(alphaMotion,alpha,showAction?1:0);
 }
 void spin(){if(!duration)return;angleMotion.stop();angle=0;animate(angleMotion,0,360);}
 void setTonalColors(const QColor&surface,const QColor&ink){
  if(tonalSurface==surface&&tonalInk==ink)return;
  tonalSurface=surface;tonalInk=ink;update();
 }
 void setIndicatorOnly(bool value){
  indicatorOnly=value;
  setCursor(value?Qt::ArrowCursor:Qt::PointingHandCursor);
  setFocusPolicy(value?Qt::NoFocus:Qt::StrongFocus);
  update();
 }
 void setCircular(bool value){if(circular!=value){circular=value;updateGeometry();update();}}
 void setGlyph(const QString&id){if(glyph!=id){glyph=id;resolvedGlyph.clear();update();}}
 QSize themedIconSize()const{
  int side=style()->pixelMetric(QStyle::PM_ToolBarIconSize,nullptr,this);
  if(side<=0)side=style()->pixelMetric(QStyle::PM_ButtonIconSize,nullptr,this);
  return QSize(qBound(8,side,64),qBound(8,side,64));
 }
 QSize sizeHint()const override{
  const_cast<GlyphButton*>(this)->ensurePolished();
  QStyleOptionToolButton opt;initStyleOption(&opt);opt.iconSize=themedIconSize();
  auto size=style()->sizeFromContents(QStyle::CT_ToolButton,&opt,opt.iconSize,this).expandedTo(opt.iconSize);
  if(circular){int side=qMax(size.width(),size.height());return {side,side};}return size;
 }
 QSize minimumSizeHint()const override{return sizeHint();}
protected:
 bool hitButton(const QPoint&p)const override{return !indicatorOnly&&QToolButton::hitButton(p);}
 void changeEvent(QEvent*e)override{QToolButton::changeEvent(e);if(e->type()==QEvent::StyleChange||e->type()==QEvent::FontChange||e->type()==QEvent::PaletteChange){resolvedGlyph.clear();updateGeometry();update();}}
 void enterEvent(QEnterEvent*e)override{if(duration)animate(hoverMotion,hover,1);else{hover=1;update();}QToolButton::enterEvent(e);}
 void leaveEvent(QEvent*e)override{if(duration)animate(hoverMotion,hover,0);else{hover=0;update();}QToolButton::leaveEvent(e);}
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setOpacity(alpha);
  if(circular&&!tonalSurface.isValid()){QPainterPath clip;const qreal side=qMin(width(),height());clip.addEllipse(QRectF((width()-side)/2,(height()-side)/2,side,side));p.setClipPath(clip);}
  QStyleOptionToolButton opt;initStyleOption(&opt);opt.iconSize=themedIconSize();
  QColor fg=palette().color(isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::ButtonText);
  const bool tonal=tonalSurface.isValid()&&tonalInk.isValid();
  if(tonal){
   const bool live=glyph=="live";
   const auto baseInk=contrastInk(tonalSurface,tonalInk,3);
   const auto fill=live?mixColor(tonalSurface,baseInk,.76):tonalSurface;
   fg=contrastInk(fill,live?tonalSurface:baseInk,unsceneSoftTouch()?4.5:3);
   const qreal side=qMin(width(),height());
   const qreal inset=qMin(2.0,side*.08);
   QRectF shape=QRectF(rect()).adjusted(inset,inset,-inset,-inset);
   if(circular)shape=QRectF((width()-side)/2+inset,(height()-side)/2+inset,side-2*inset,side-2*inset);
   const qreal radius=circular?shape.height()/2:qMin(shape.height()/2,6.0);
   const bool soft=unsceneSoftTouch();
   QPainterPath face;face.addRoundedRect(shape,radius,radius);
   if(live){
    if(soft)paintTonalMaterial(p,face,fill,fg,false);
    else p.fillPath(face,fill);
   }
   if(!indicatorOnly){
    auto state=fg;state.setAlphaF(isDown()?.18:.12*hover);
    if(state.alpha()>0){
     if(soft){
      const auto active=mixColor(fill,fg,state.alphaF());
      fg=contrastInk(active,fg,4.5);
      paintTonalMaterial(p,face,active,fg,isDown(),isDown()?1.:hover);
     }else p.fillPath(face,state);
    }
    if(hasFocus()&&focusPolicy()!=Qt::NoFocus){QPen pen(fg);pen.setWidthF(1);p.setPen(pen);p.setBrush(Qt::NoBrush);p.drawRoundedRect(shape.adjusted(.5,.5,-.5,-.5),radius,radius);}
   }
   if(!isEnabled())p.setOpacity(alpha*.55);
  }
  const int size=opt.iconSize.width();
  const auto dpr=devicePixelRatioF();
  if(resolvedGlyph!=glyph||resolvedSize!=size||resolvedDpr!=dpr){
   resolvedGlyph=glyph;resolvedSize=size;resolvedDpr=dpr;
   nativeGlyph=unscene_dockicons::nativeAction(glyph,this);
   nativeIndicatorGlyph=nativeGlyph.isNull()?unscene_dockicons::nativeIndicator(glyph,this,size,dpr):QPixmap{};
  }
  auto pix=nativeGlyph.isNull()?nativeIndicatorGlyph:nativeGlyph.pixmap(QSize(size,size),dpr);
  if(pix.isNull())pix=glyphPixmap(glyph,fg,size,dpr);
  else if(tonal)pix=unscene_dockicons::tint(pix,fg);
  if(qAbs(angle)>0.01&&qAbs(angle-360)>0.01){
   QPixmap rotated(pix.size());rotated.setDevicePixelRatio(pix.devicePixelRatio());rotated.fill(Qt::transparent);
   QPainter painter(&rotated);painter.setRenderHint(QPainter::SmoothPixmapTransform);painter.translate(size/2.0,size/2.0);painter.rotate(angle);painter.drawPixmap(QPointF(-size/2.0,-size/2.0),pix);painter.end();pix=rotated;
  }
  if(tonal){p.drawPixmap(QPointF((width()-size)/2.0,(height()-size)/2.0),pix);return;}
  opt.icon=QIcon(pix);opt.icon.addPixmap(pix,QIcon::Disabled);
  if(indicatorOnly){
   opt.state&=~(QStyle::State_MouseOver|QStyle::State_Sunken|QStyle::State_HasFocus);
   style()->drawComplexControl(QStyle::CC_ToolButton,&opt,&p,this);return;
  }
  // Delegate the complete button surface and glyph placement to the active style.
  // Blend only the hover layer; press/focus feedback stays immediate.
  if(!isDown()&&!hasFocus()&&hover>0&&hover<1){
   auto base=opt;base.state&=~QStyle::State_MouseOver;
   style()->drawComplexControl(QStyle::CC_ToolButton,&base,&p,this);
   p.setOpacity(alpha*hover);opt.state|=QStyle::State_MouseOver;
  }else if(!isDown()&&!hasFocus()){if(hover>0)opt.state|=QStyle::State_MouseOver;else opt.state&=~QStyle::State_MouseOver;}
  style()->drawComplexControl(QStyle::CC_ToolButton,&opt,&p,this);
 }
};
