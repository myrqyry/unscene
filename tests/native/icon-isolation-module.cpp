#include "mingcute-icons.hpp"
#ifndef ICON_NAMESPACE
#define ICON_NAMESPACE dockicons
#endif
extern "C" QPixmap probe_icon(const QString&id,const QColor&ink,int side,qreal dpr){return ICON_NAMESPACE::mingcute(id,ink,side,dpr);}
