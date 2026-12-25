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

public:
    QAnnotation(double center_freq, double sample_rate, size_t spec_width, sigmf_io::Annotation a, QObject *parent = nullptr);

    // properties: x, y, width, height -> view's coordinate plane.
    // get/set/changed
    qreal x() const;
    qreal y() const;
    qreal width() const;
    qreal height() const;

    void setX(qreal x);
    void setY(qreal y);
    void setWidth(qreal width);
    void setHeight(qreal height);

    // get/set core:label field.
    QString label() const;
    void setLabel(QString label);

public:
    // Data
    sigmf_io::Annotation ann;
    const double center_frequency_hz;
    const double sample_rate_sps;
    const size_t spectrogram_width;

signals:
};

#endif // ANNOTATION_H
