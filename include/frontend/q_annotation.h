#ifndef ANNOTATION_H
#define ANNOTATION_H

#include <QObject>

#include <sigmf_io/annotation.h>

class QAnnotation : public QObject
{
    Q_OBJECT
public:
    QAnnotation(sigmf_io::Annotation a, QObject *parent = nullptr);


public:
    // Data
    sigmf_io::Annotation ann;

signals:
};

#endif // ANNOTATION_H
