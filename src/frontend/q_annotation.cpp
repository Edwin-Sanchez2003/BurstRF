#include "frontend/q_annotation.h"

#include <sigmf_io/annotation.h>

QAnnotation::QAnnotation(sigmf_io::Annotation a, QObject *parent)
    : QObject{parent}, ann{a}
{}
