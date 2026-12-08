#pragma once
#include <QApplication>
#include <QCheckBox>
#include <QIcon>
#include <QPainter>
#include <QStyleOptionButton>
#include <QToolButton>
#include <QHash>
#include <QPixmap>
#include <QFileInfo>
namespace unscene_dockicons {
inline QIcon nativeAction(const QString &id,QWidget *owner){
 static const QHash<QString,QString> classes={
  {"plus","icon-plus"},{"minus","icon-minus"},{"trash","icon-trash"},
  {"close","icon-close"},{"properties","icon-cogs"},{"settings","icon-gear"},
  {"filters","icon-filter"},{"more","icon-dots-vert"},{"refresh","icon-refresh"},
  {"up","icon-up"},{"down","icon-down"},{"load","icon-revert"},{"save","icon-save"},
  {"pin","icon-pin"},{"media","icon-media-play"}
 };
 const auto cls=classes.value(id);
 if(!cls.isEmpty()){
  // Probe the current style rather than assigning its button-face rules
  // to Unscene's custom tonal row control.
  QToolButton probe(owner);probe.setProperty("class",cls);
  probe.ensurePolished();
  const auto icon=probe.icon();
  if(!icon.isNull()&&!icon.pixmap(16,16).isNull())return icon;
 }
 // These semantic Colorway assets have no action-button QSS class.
 // Only use assets when Colorway is referenced by the active style, not just installed
 // files from an inactive theme. Resolve through OBS's theme search path.
 static const QHash<QString,QString> assets={
  {"right","mingcute/normal/chevron-right.svg"},
  {"screen","mingcute/normal/display.svg"},
  {"folder","plugins/normal/source-group.svg"}
 };
 const auto asset=assets.value(id);
 if(asset.isEmpty())return {};
 const auto relative=QStringLiteral("icons/colorway/")+asset;
 QString css=qApp->styleSheet();
 for(auto*w=owner;w;w=w->parentWidget())css+=w->styleSheet();
 if(!css.contains(QStringLiteral("icons/colorway/")))return {};
 const auto path=QStringLiteral("theme:")+relative;
 if(!QFileInfo(path).isFile())return {};
 QIcon icon(path);
 return icon.pixmap(16,16).isNull()?QIcon{}:icon;
}
inline QPixmap nativeIndicator(const QString &id,QWidget *owner,int size,qreal dpr){
 QString themeId;bool checked=false;
 if(id=="eye"||id=="eye-off"){themeId="visibilityCheckBox";checked=id=="eye-off";}
 else if(id=="lock"||id=="unlock"){themeId="lockCheckBox";checked=id=="lock";}
 else if(id=="mute"||id=="volume"){themeId="muteCheckBox";checked=id=="mute";}
 else return {};
 // Only ask for an indicator when the active theme actually defines that
 // semantic control. A generic native checkbox is not a visibility icon.
 QString css=qApp->styleSheet();
 for(auto *w=owner;w;w=w->parentWidget())css+=w->styleSheet();
 if(!css.contains(themeId))return {};
 QCheckBox probe(owner);probe.setProperty("themeID",themeId);probe.setChecked(checked);
 probe.ensurePolished();
 QStyleOptionButton opt;opt.initFrom(&probe);opt.rect=QRect(0,0,size,size);
 opt.state|=checked?QStyle::State_On:QStyle::State_Off;
 QPixmap pix(qMax(1,qRound(size*dpr)),qMax(1,qRound(size*dpr)));
 pix.setDevicePixelRatio(dpr);pix.fill(Qt::transparent);
 {QPainter p(&pix);probe.style()->drawPrimitive(QStyle::PE_IndicatorCheckBox,&opt,&p,&probe);}
 auto im=pix.toImage();
 // Reject empty or opaque generic checkbox surfaces.
 if(qAlpha(im.pixel(0,0))>8||qAlpha(im.pixel(im.width()-1,im.height()-1))>8)return {};
 bool visible=false;for(int y=0;y<im.height()&&!visible;++y)for(int x=0;x<im.width();++x)if(qAlpha(im.pixel(x,y))>32){visible=true;break;}
 return visible?pix:QPixmap{};
}
inline QPixmap tint(QPixmap pix,const QColor &ink){
 if(pix.isNull())return pix;
 QPainter painter(&pix);painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
 painter.fillRect(QRectF(QPointF(0,0),pix.deviceIndependentSize()),ink);
 return pix;
}
}
