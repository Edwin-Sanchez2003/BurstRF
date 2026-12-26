#include "include/frontend/spectrogram_viewer.h"

#include <QUrl>
#include <QObject>
#include <QObject>
#include <QThread>
#include <QImage>
#include <QLocale>
#include <QDebug>

#include <set>
#include <vector>
#include <memory>
#include <cstdint>
#include <iterator>
#include <algorithm>
#include <optional>
#include <utility>
#include "sigmf_io/recording.h"
#include "backend/spectrogram_builder.h"


namespace burstrf {

// define the subtraction operator between two sets - `result` is everything in a that is NOT in b.
std::set<size_t> operator-(const std::set<size_t>& a, const std::set<size_t>& b) {
    std::set<size_t> result;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(),
                        std::inserter(result, result.end()));
    return result;
}

} // end burstrf namespace


SpectrogramViewer::SpectrogramViewer(QObject* parent)
    : QObject(parent)
{
    // Build worker thread to construct chunks when requested, away from the GUI thread.
    qRegisterMetaType<size_t>("size_t");   // lets queued connections carry size_t

    // A plain QObject is enough to host the connection on the worker thread.
    this->m_worker.moveToThread(&m_thread);

    // Runs on the worker thread. Qt queues each request to it from the GUI thread.
    // TODO: make a queue for chunks, so that when a user scrolls far beyond the currently viewed
    // chunk, the requested chunk is canceled (otherwise a quick scroll make a lot of chunks to display
    // but the user doesn't actually see them as they've already scrolled past...)

    // GUI -> worker: the receiver context is m_worker, which lives on m_thread,
    // so the lambda runs on the worker thread and the call is queued.
    connect(this, &SpectrogramViewer::requestChunk, &m_worker,
            [this](size_t chunk_index) {
                // Runs on the worker thread.
                const QImage img = m_spec_builder.generateSpectrogramChunk(chunk_index);

                // Worker -> GUI: emitting from here queues delivery to this object's thread.
                emit chunkReady(chunk_index, img);
            });

    m_thread.start();
}

SpectrogramViewer::~SpectrogramViewer()
{
    m_thread.requestInterruption();  // lets long renders bail out early if they check
    m_thread.quit();
    m_thread.wait();
}


// Loads a SigMF Metadata file, given a QUrl.
bool SpectrogramViewer::loadFile(const QUrl &url)
{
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

    // TODO: Move all of this into its own class -> AnnotationHandler?
    // Construct QAnnotations list & notify GUI.
    qDeleteAll(this->q_anns);                           // deletes the old QAnnotation objects (if they exist).
    this->q_anns.clear();                               // clears out the old pointers we just deleted.
    int counter = 0;
    for(const sigmf_io::Annotation& ann : this->m_recording->meta.annotations())
    {
        this->q_anns.push_back(new QAnnotation(
            counter, this->centerFrequencyHz(), this->sampleRateSps(), this->m_spec_builder.params().spectrogram_chunk_width(), ann, this));
        counter++;
    }
    emit annotationsLoaded();

    return true;
}

// Called to save annotation modifications back to disk.
void SpectrogramViewer::save() const
{
    // Clear existing list of annotations from metatdata.
    for(size_t i = 0; i < this->m_recording->meta.annotations().size(); i++)
        this->m_recording->meta.remove_annotation(i);

    // Insert live list of annotations (add_annotation places them in sort-order).
    for (QAnnotation* q_ann : this->q_anns)
        this->m_recording->meta.add_annotation(q_ann->ann);

    // Call save on recording/metadata object.
    this->m_recording->meta.save(this->m_recording->meta_path(), true); // file_path, overwrite=true
}


void SpectrogramViewer::clearRecording()
{

    this->m_recording.reset();
    this->m_spec_builder.clearRecording();

    qDeleteAll(this->q_anns);   // deletes the old QAnnotation objects (if they exist).
    this->q_anns.clear();       // clears out the old pointers we just deleted.

    // tell GUI that recording has been cleared.
    emit chunkCountChanged();
    emit rowCountChanged();
    emit chunkWidthChanged();
    emit chunkHeightChanged();
    emit currentFileDescriptorChanged();
    emit annotationsLoaded();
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

// used by QML SpectrogramItem delegate to get the height of the chunk.
size_t SpectrogramViewer::chunkRows(size_t chunk_index) const
{
    const size_t chunkHeight = m_spec_builder.params().spectrogram_chunk_height();
    const size_t totalRows   = m_spec_builder.rowCount();
    const size_t start       = chunk_index * chunkHeight;

    if (start >= totalRows) return 0;
    return std::min(chunkHeight, totalRows - start);
}


// used to convert the current contentY of the view & the height of the spectrogram to a set of chunks to render.
// contentY: corresponds to the top left corner's y-index value for the flickable's content (ie. how far the user's scrolled down).
// flickableHeight: corresponds to the viewable height of the flickable.
std::set<size_t> SpectrogramViewer::viewToChunks(const qreal contentY, const qreal flickableHeight) const
{
    const qreal chunkHeight = static_cast<qreal>(m_spec_builder.params().spectrogram_chunk_height());
    const size_t chunkCount = m_spec_builder.chunkCount();
    const qreal buffer = flickableHeight * this->BUFFER_RATIO;

    // return the empty set if the chunk count is zero (avoids underflow)
    if (chunkCount == 0) return {};

    const size_t maxIndex = chunkCount - 1;

    // Clamp in floating point before converting, so negative values never reach size_t.
    // clamped to [0, maxIndex]
    const qreal firstF = std::clamp(std::floor((contentY - buffer) / chunkHeight),
                                    qreal{0}, static_cast<qreal>(maxIndex));
    const qreal lastF = std::clamp(std::floor((contentY + flickableHeight + buffer) / chunkHeight),
                                   qreal{0}, static_cast<qreal>(maxIndex));

    // cast to size_t datatype for spectrogrambuilder.
    const size_t first = static_cast<size_t>(firstF);
    const size_t last  = static_cast<size_t>(lastF);

    // build set to represent the current spectrogram flickable state.
    std::set<size_t> chunk_indices;
    for (size_t i = first; i <= last; ++i)
        chunk_indices.insert(i);
    return chunk_indices;
}


// Identifies which chunks to load & initiates load requests to worker thread.
void SpectrogramViewer::handleGenerateView(const qreal contentY, const qreal flickableHeight)
{
    // 1. convert contentY & flickableHeight to a set of chunks.
    std::set<size_t> new_chunks = this->viewToChunks(contentY, flickableHeight);

    // 2. check if that set equals the current set of chunks. If yes, no change - return.
    if (new_chunks == this->current_chunks) return;

    // If no, then:
    // 3. calculate the differences between each set.
    using burstrf::operator-;
    std::set<size_t> current_minus_new = this->current_chunks - new_chunks;
    std::set<size_t> new_minus_current = new_chunks - this->current_chunks;

    // 4. Clear the chunks that are no longer in the set (current_minus_new)
    for(size_t chunk_index : current_minus_new) {
        emit clearChunk(chunk_index);
    }

    // 5. Build the chunks that have been newly added to the set (new_minus_current).
    for(size_t chunk_index : new_minus_current) {
        emit requestChunk(chunk_index);
    }

    // 6. Set the current chunks.
    this->current_chunks = std::move(new_chunks);
}


double SpectrogramViewer::sampleRateSps() const
{
    if(!this->m_recording) return 1.0;
    std::optional<double> sample_rate = this->m_recording->meta.global.sample_rate();
    if(sample_rate.has_value())
        return sample_rate.value();
    return 1.0;
}


double SpectrogramViewer::centerFrequencyHz() const
{
    if(!this->m_recording) return 0.0;
    std::optional<double> center_freq = this->m_recording->meta.capture_at(0).frequency();
    if(center_freq.has_value())
        return center_freq.value();
    return 0.0;
}


double SpectrogramViewer::msPerRow() const
{
    if(!this->m_recording) return 0.0256;
    return static_cast<double>(this->m_spec_builder.params().nperseg()) * 1'000.0 / this->sampleRateSps();
}
