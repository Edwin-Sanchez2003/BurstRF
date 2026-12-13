#ifndef SPECTROGRAM_VIEWER_H
#define SPECTROGRAM_VIEWER_H

#include <QUrl>
#include <QString>
#include <QObject>
#include <QThread>
#include <QImage>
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
    Q_PROPERTY(size_t chunkCount READ chunkCount NOTIFY chunkCountChanged)
    Q_PROPERTY(size_t rowCount READ rowCount NOTIFY rowCountChanged)
    Q_PROPERTY(size_t chunkWidth READ chunkWidth NOTIFY chunkWidthChanged)
    Q_PROPERTY(size_t chunkHeight READ chunkHeight NOTIFY chunkHeightChanged)
    Q_PROPERTY(QString currentFileDescriptor READ currentFileDescriptor NOTIFY currentFileDescriptorChanged)
public:
    explicit SpectrogramViewer(QObject* parent = nullptr);
    ~SpectrogramViewer() override;

    // Loads a SigMF Metadata file, given a QUrl.
    Q_INVOKABLE bool loadFile(const QUrl &url);

    // Identifies which chunks to load & initiates load requests to worker thread.
    Q_INVOKABLE void handleGenerateView(qreal contentY, qreal flickableHeight);

    // Reset the current view
    Q_INVOKABLE void resetCurrentView() { this->current_chunks.clear(); }

    // QML-callable function to get the current recording's file name & other details.
    QString currentFileDescriptor() const;

    // Clear the SigMF Recording
    void clearRecording();

    // properties
    size_t chunkCount() const { return m_spec_builder.chunkCount(); }
    size_t chunkWidth() const { return m_spec_builder.params().spectrogram_chunk_width(); }
    size_t chunkHeight() const { return m_spec_builder.params().spectrogram_chunk_height(); }
    size_t rowCount() const { return m_spec_builder.rowCount(); }

private:
    // BurstRF-specific components
    std::shared_ptr<sigmf_io::Recording> m_recording;
    burstrf::SpectrogramBuilder m_spec_builder;

    // tracks the currently displayed chunks as indices.
    std::set<size_t> current_chunks;

    // used to pad the loadable range by a factor of the viewable range of the spectrogram view in the GUI.
    static constexpr qreal BUFFER_RATIO = 0.5;

    // used to convert the current contentY of the view & the height of the spectrogram to a set of chunks to render.
    std::set<size_t> viewToChunks(qreal contentY, qreal flickableHeight) const;

    // Threading variables
    QThread m_thread;
    QObject m_worker;

signals:
    // Core Logic Signals - initiate data loading interactions with the UI and other components.
    void chunkCountChanged();
    void rowCountChanged();
    void chunkWidthChanged();
    void chunkHeightChanged();
    void currentFileDescriptorChanged();

    void requestChunk(size_t chunk_index);
    void chunkReady(size_t chunk_index, const QImage &img);
    void clearChunk(size_t chunk_index);
};

#endif // SPECTROGRAM_VIEWER_H
