#include "frontend/spectrogram_item.h"

#include <QQuickPaintedItem>
#include <QImage>
#include <QPainter>


SpectrogramItem::SpectrogramItem(QQuickItem *parent)
    : QQuickPaintedItem(parent) {}


void SpectrogramItem::setImage(const QImage &img)
{
    m_image = img;
    setImplicitWidth(img.width());
    setImplicitHeight(img.height());
    //setWidth(img.width());
    //setHeight(img.height());
    update();   // schedules a call to paint()
}


void SpectrogramItem::clearImage()
{
    m_image = QImage();
    setImplicitWidth(0);
    setImplicitHeight(0);
    update(); // schedule paint() -> removes image texture
}


void SpectrogramItem::paint(QPainter* painter)
{
    if (m_image.isNull())
        return;
    painter->drawImage(QPointF(0, 0), m_image);   // draws at natural size (starting from Item's top-left corner), no scaling
}