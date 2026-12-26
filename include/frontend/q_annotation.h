#ifndef ANNOTATION_H
#define ANNOTATION_H

#include <QObject>
#include <QString>
#include <cstdint>

#include <sigmf_io/annotation.h>

/*
 * NOTE: Currently assumes spectrogram width on screen is equivalent to spectrogram bin count (spectrogram_width).
 * NOTE: There's an opportunity here for conciseness to get forward & backward functions to convert between the
 *       screen domain & spectrum domain.
 */

class QAnnotation : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int id READ id NOTIFY idChanged)
    Q_PROPERTY(qreal x READ x WRITE setX NOTIFY xChanged)
    Q_PROPERTY(qreal y READ x WRITE setX NOTIFY yChanged)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY widthChanged)
    Q_PROPERTY(qreal height READ height WRITE setHeight NOTIFY heightChanged)
    Q_PROPERTY(QString label READ label WRITE setLabel NOTIFY labelChanged)
public:
    QAnnotation(int id, double center_freq, double sample_rate, size_t spec_width, sigmf_io::Annotation a, QObject *parent = nullptr);

    // properties: label, x, y, width, height -> view's coordinate plane.
    // get/set/changed
    int id() const;
    qreal x() const;
    qreal y() const;
    qreal width() const;
    qreal height() const;
    QString label() const;

    void setX(qreal x);
    void setY(qreal y);
    void setWidth(qreal width);
    void setHeight(qreal height);
    void setLabel(QString label);

public:
    // Data
    sigmf_io::Annotation ann;
    const int id_;
    const double center_frequency_hz;
    const double sample_rate_sps;
    const size_t spectrogram_width;

signals:
    void idChanged();
    void xChanged();
    void yChanged();
    void widthChanged();
    void heightChanged();
    void labelChanged();
};

#endif // ANNOTATION_H
