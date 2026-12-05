#include "include/frontend/spectrogram_viewer.h"


SpectrogramViewer::SpectrogramViewer(QQuickItem *parent)
    : QQuickItem(parent)
{
    // Flickable fills the viewer. Passing "this" makes it a child item.
    this->m_flickable = new QQuickFlickable(this);

    // Set the scrollable extent. Without this, nothing scrolls.
    this->m_flickable->setClip(true);

    // Column goes inside the flickable's content item, not the flickable itself.
    this->m_column = new QQuickColumn(m_flickable->contentItem());

    // Repeater is a child of the column so its generated items are laid out by it.
    this->m_repeater = new QQuickRepeater(m_column);
}

SpectrogramViewer::~SpectrogramViewer()
{
    // NOTE:
    // m_flickable, m_column, & m_repeater are children or grandchildren of the SpectrogramViewer,
    // and will be destroyed when the SpectrogramViewer is destroyed.
}