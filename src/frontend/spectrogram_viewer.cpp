#include "include/frontend/spectrogram_viewer.h"

#include <QUrl>
#include <QObject>
#include <QLocale>
#include <QDebug>

#include <memory>
#include "sigmf_io/recording.h"
#include "backend/spectrogram_builder.h"


SpectrogramViewer::SpectrogramViewer(QObject* parent)
    : QObject(parent)
{
    // Build worker thread to construct chunks when requested, away from the GUI thread.
    qRegisterMetaType<size_t>("size_t");   // lets queued connections carry size_t
    qRegisterMetaType<int64_t>("int64_t");   // lets queued connections carry size_t
    m_worker.moveToThread(&m_thread);

    // Runs on the worker thread. Qt queues each request to it from the GUI thread.
    // TODO: make a queue for chunks, so that when a user scrolls far beyond the currently viewed
    // chunk, the requested chunk is canceled (otherwise a quick scroll make a lot of chunks to display
    // but the user doesn't actually see them as they've already scrolled past...)
    connect(this, &SpectrogramViewer::requestChunk, &m_worker, [this](int64_t chunk_index) {
        //QElapsedTimer timer;
        //timer.start();
        QImage img = this->m_spec_builder.generateSpectrogramChunk(chunk_index);

        //qDebug() << "Chunk" << chunk_index << "finished in" << timer.elapsed() << "ms"
        //         << "| pending after:" << m_pending.loadAcquire() - 1;

        emit chunkReady(chunk_index, img);
        m_pending.deref();   // always runs, even after an exception
    });

    m_thread.start();
}

SpectrogramViewer::~SpectrogramViewer()
{
    m_thread.quit();
    m_thread.wait();   // lets any in-progress chunk finish before members are destroyed
}



// Loads a SigMF Metadata file, given a QUrl.
bool SpectrogramViewer::loadFile(const QUrl &url)
{
    // protects threads from pointer changes during execution.
    if (m_pending.loadAcquire() > 0) {
        qWarning() << "Cannot load a file while spectrogram chunks are being generated.";
        return false;
    }

    // set recording pointer.
    this->m_recording = std::make_shared<sigmf_io::Recording>(url.toLocalFile().toStdString());

    // set spectrogrambuilder.
    this->m_spec_builder.setRecording(this->m_recording);

    // immediately calculate db scale at initial load
    this->m_spec_builder.computeSetDbScale();

    // tell the GUI that values have been changed.
    emit chunkCountChanged();
    emit rowCountChanged();
    emit chunkWidthChanged();
    emit chunkHeightChanged();
    emit currentFileDescriptorChanged();
    return true;
}


void SpectrogramViewer::clearRecording()
{
    this->m_recording.reset();
    this->m_spec_builder.clearRecording();

    // tell GUI that recording has been cleared.
    emit chunkCountChanged();
    emit rowCountChanged();
    emit chunkWidthChanged();
    emit chunkHeightChanged();
    emit currentFileDescriptorChanged();
}


// QML-callable function to get the current recording's file anme.
QString SpectrogramViewer::currentFileDescriptor() const
{
    // empty string if there's no recording.
    if (!this->m_recording) return QString::fromStdString("");

    // build file descriptor using file path, channel, size, and chunk count
    std::string file_descriptor = this->m_recording->meta_path();
    file_descriptor += " | Channel: 1";
    file_descriptor += " | Samples: " + QLocale("en_US").toString(this->m_recording->size(1)).toStdString();
    file_descriptor += " | Chunk Count: " + std::to_string(this->chunkCount());
    return QString::fromStdString(file_descriptor);
}


// Identifies which chunks to load & initiates load requests to worker thread.
void SpectrogramViewer::handleGenerateView(qreal contentY, qreal flickableHeight)
{
    // convert chunk height and count to qreal values.
    // exit early if the values are ever outside a valid range.
    const qreal chunkH = static_cast<qreal>(m_spec_builder.params().spectrogram_chunk_height());
    const qreal count = static_cast<qreal>(m_spec_builder.chunkCount());
    const qreal buffer = flickableHeight * this->BUFFER_RATIO;
    if (chunkH <= 0 || count <= 0 || flickableHeight <= 0) return;

    // find the index of the first & last chunks within the current viewing range.
    const int64_t first = std::max(0, static_cast<int>(std::floor((contentY - buffer) / chunkH)));
    const int64_t last = std::min(static_cast<int>(count) - 1,
                              static_cast<int>(std::floor((contentY + flickableHeight + buffer) / chunkH)));

    // for each chunk within the [first, last] range, issue a requestChunk(index) command.
    for(int64_t i = first; i <= last; i++)
        emit requestChunk(i);

}