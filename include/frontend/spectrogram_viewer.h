#ifndef SPECTROGRAM_VIEWER_H
#define SPECTROGRAM_VIEWER_H

#include <QtQuick/QQuickItem>
#include <QtQuick/private/qquickflickable_p.h>
#include <QtQuick/private/qquickpositioners_p.h>
#include <QtQuick/private/qquickrepeater_p.h>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <sigmf_io/recording.h>
#include "backend/spectrogram_builder.h"

/*
 * SpectrogramViewer:
 * Manages backend components to display a Spectrogram on the UI. This hides flickable, column, and
 * repeater complexity from the QML interface, allowing the QML frontend code to focus entirely on layout
 * implementation and not spectrogram-related details & resource management.
 *
 *  - Manages coupling to sigmf_io::Recording & calls to SpectrogramBuilder.
 *  - Manages resources related to generating & clearing spectrogram chunks (SpectrogramItem).
 *  - Defers all size & shape work to QML side...
 *      ...except for spectrogram width, which is defined by the SpectrogramBuilder & the Params it is configured to.
 *      NOTE: The spectrogram width is different from the actual Item width! Not necessarily coupled...
 *
 *  TODO:
 *  * Add in Q_PROPERTIES wherever necessary!!!
 *  * Have this manage the multi-threading... for now...
 */

class SpectrogramViewer : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit SpectrogramViewer(QQuickItem *parent = nullptr);
    ~SpectrogramViewer();

private:
    // Qt-Based UI Components
    QQuickFlickable *m_flickable = nullptr;
    QQuickColumn *m_column = nullptr;
    QQuickRepeater *m_repeater = nullptr;

    // BurstRF-specific components
    std::shared_ptr<sigmf_io::Recording> m_recording;
    burstrf::SpectrogramBuilder spectrogram_builder;
signals:
};

#endif // SPECTROGRAM_VIEWER_H
