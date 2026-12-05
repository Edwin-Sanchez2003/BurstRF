#ifndef SPECTROGRAM_ITEM_H
#define SPECTROGRAM_ITEM_H

#include <QQuickPaintedItem>
#include <QImage>
#include <QPainter>
#include <QtQml/qqmlregistration.h>

class SpectrogramItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit SpectrogramItem(QQuickItem *parent = nullptr);

    // Called from QML. Replaces the displayed image and redraws.
    Q_INVOKABLE void setImage(const QImage &img);

    // Called from QML. Removes the image and releases its item size (meant to be called when out-of-frame).
    Q_INVOKABLE void clearImage();

    // Override the existing paint function to paint the image.
    void paint(QPainter* painter) override;

private:
    QImage m_image;
};

#endif // SPECTROGRAM_ITEM_H
