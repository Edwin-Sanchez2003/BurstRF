#include "include/frontend/spectrogram_viewer.h"

#include <QUrl>
#include <QObject>
#include <QLocale>

#include <memory>
#include "sigmf_io/recording.h"
#include "backend/spectrogram_builder.h"


SpectrogramViewer::SpectrogramViewer(QObject* parent)
    : QObject(parent)
{}


// Loads a SigMF Metadata file, given a QUrl.
bool SpectrogramViewer::loadFile(const QUrl &url)
{
    // protects threads from pointer changes during execution.
    //if (m_pending.loadAcquire() > 0) {
    //    qWarning() << "Cannot load a file while spectrogram chunks are being generated.";
    //    return false;
    //}

    // set recording pointer.
    this->m_recording = std::make_shared<sigmf_io::Recording>(url.toLocalFile().toStdString());

    // set spectrogrambuilder.
    this->m_spec_builder.setRecording(this->m_recording);

    // immediately calculate db scale at initial load
    this->m_spec_builder.computeSetDbScale();
    return true;
}


void SpectrogramViewer::clearRecording()
{
    this->m_recording.reset();
    this->m_spec_builder.clearRecording();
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