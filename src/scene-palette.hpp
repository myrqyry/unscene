#pragma once
#include <QColor>
#include <QPalette>
#include <QtGlobal>
#include <cmath>
#include "shared-color/perceptual-color.hpp"

// Material-inspired tonal roles in OKLab, anchored to the OBS palette.
// This is not Google's HCT/Expressive scheme: keep the chosen scene hue
// recognizable, and preserve the host theme rather than replacing it.
namespace SceneColor {
namespace Math = starter::runtime::color;
using Lab = Math::Lab;
inline Math::Rgb rgb(const QColor&c){
 return {Math::clamp(c.redF()),Math::clamp(c.greenF()),Math::clamp(c.blueF())};
}
inline Lab lab(const QColor&c){return Math::to_lab(rgb(c));}
inline QColor tone(double light,double hue,double chroma){
 // Scene role policy uses radians; shared color operations use degrees.
 const auto mapped=Math::fit({light,chroma,hue*180./Math::pi});
 if(!mapped)return QColor(Qt::black);
 return QColor::fromRgbF(mapped->r,mapped->g,mapped->b);
}
inline double luminance(const QColor&c){return Math::luminance(rgb(c));}
}
inline double surfaceContrast(const QColor&a,const QColor&b){
 return SceneColor::Math::contrast(SceneColor::rgb(a),SceneColor::rgb(b));
}
inline QColor contrastInk(const QColor&surface,const QColor&preferred,double minimum=4.5){
 if(surfaceContrast(surface,preferred)>=minimum)return preferred;
 return surfaceContrast(surface,Qt::white)>surfaceContrast(surface,Qt::black)?QColor(Qt::white):QColor(Qt::black);
}
struct SceneSurfaceRoles {QColor container,header,accent,onContainer,onHeader;};
inline SceneSurfaceRoles sceneSurfaceRoles(const QPalette&palette,const QColor&seed){
 using namespace SceneColor;
 auto base=palette.color(QPalette::Base),fg=palette.color(QPalette::WindowText);
 auto bg=lab(base),key=lab(seed.isValid()?seed:palette.color(QPalette::Highlight));
 bool dark=luminance(base)<.35;
 double c=std::hypot(key.a,key.b),hue=std::atan2(key.b,key.a);
 double containerTone=qBound(.06,bg.l+(dark?.025:-.025),.97);
 double headerTone=qBound(.09,bg.l+(dark?.19:-.19),.96);
 double neutralChroma=qMin(c*.22,.035),headerChroma=qMin(c*.58,.085);
 SceneSurfaceRoles out;
 out.container=tone(containerTone,hue,neutralChroma);
 out.header=tone(headerTone,hue,headerChroma);
 out.onContainer=contrastInk(out.container,fg);
 out.onHeader=contrastInk(out.header,fg);
 out.accent=tone(dark?.76:.44,hue,qMin(c,.16));
 if(surfaceContrast(out.container,out.accent)<3)out.accent=contrastInk(out.container,out.accent,3);
 return out;
}


// Selection is a separate role from the active scene's full accent.
// A child is tinted from its own (possibly custom-striped) surface,
// retaining the enclosing scene's hue instead of becoming a second header.
inline QColor sourceSelectionSurface(const QPalette&palette,const QColor&surface){
 using namespace SceneColor;
 const auto highlight=palette.color(QPalette::Highlight);
 const auto b=lab(surface),h=lab(highlight);
 constexpr double amount=.38;
 const double a=b.a+(h.a-b.a)*amount,bb=b.b+(h.b-b.b)*amount;
 double light=b.l+(h.l-b.l)*amount;
 // Themes with a very muted highlight still need distinct row roles.
 if(std::abs(light-h.l)<.10){
  const double direction=luminance(palette.color(QPalette::Base))<.35?-1.:1.;
  light=qBound(.04,h.l+direction*.115,.98);
  if(std::abs(light-h.l)<.10)light=qBound(.04,h.l-direction*.115,.98);
 }
 return tone(light,std::atan2(bb,a),std::hypot(a,bb));
}
