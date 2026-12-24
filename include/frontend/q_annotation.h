#ifndef ANNOTATION_H
#define ANNOTATION_H

#include <QObject>
#include "sigmf_io/annotation.h"

class Annotation : public QObject
{
    Q_OBJECT
public:
    Annotation(QObject *parent = nullptr, sigmf_io::Annotation& ann);

private:
    sigmf_io::Annotation& ann;

signals:
};

#endif // ANNOTATION_H
