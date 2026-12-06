#ifndef SPECTROGRAM_VIEWER_H
#define SPECTROGRAM_VIEWER_H

#include <QUrl>
#include <QString>
#include <QObject>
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

class SpectrogramViewer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Properties bind C++ functions to QML elements, allowing them to be updated automatically when a value is changed.
    Q_PROPERTY(int chunkCount READ chunkCount NOTIFY layoutChanged)
    Q_PROPERTY(int chunkWidth READ chunkWidth NOTIFY layoutChanged)
    Q_PROPERTY(int chunkHeight READ chunkHeight NOTIFY layoutChanged)
    Q_PROPERTY(int rowCount READ rowCount NOTIFY layoutChanged)

    Q_PROPERTY(QString currentFileDescriptor READ currentFileDescriptor NOTIFY currentFileDescriptorChanged)
public:
    explicit SpectrogramViewer(QObject* parent = nullptr);

    // Loads a SigMF Metadata file, given a QUrl.
    Q_INVOKABLE bool loadFile(const QUrl &url);

    // QML-callable function to get the current recording's file name & other details.
    QString currentFileDescriptor() const;

    // Clear the SigMF Recording
    void clearRecording();

    // properties
    int chunkCount() const { return static_cast<int>(m_spec_builder.chunkCount()); }
    int chunkWidth() const { return static_cast<int>(m_spec_builder.params().spectrogram_chunk_width()); }
    int chunkHeight() const { return static_cast<int>(m_spec_builder.params().spectrogram_chunk_height()); }
    int rowCount() const { return static_cast<int>(m_spec_builder.rowCount()); }

private:
    void initSize(); // sets the UI components' width & height based on the spectrogram builder's params & the recording.

private:
    // BurstRF-specific components
    std::shared_ptr<sigmf_io::Recording> m_recording;
    burstrf::SpectrogramBuilder m_spec_builder;

signals:
    // Core Logic Signals - initiate data loading interactions with the UI and other components.
    void layoutChanged();
    void currentFileDescriptorChanged();
};

#endif // SPECTROGRAM_VIEWER_H
