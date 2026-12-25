#include "frontend/q_annotation.h"

#include <optional>

#include <sigmf_io/annotation.h>


QAnnotation::QAnnotation(double center_freq, double sample_rate, size_t spec_width, sigmf_io::Annotation a, QObject *parent)
    : center_frequency_hz{center_freq}, sample_rate_sps{sample_rate}, spectrogram_width{spec_width}, ann{a}, QObject{parent}
{}


qreal QAnnotation::x() const
{
    // translate annotations's frequency_lower_edge to x coordinate (pixels).
    std::optional<double> freq_lower_edge = this->ann.freq_lower_edge();

    // if a value exists, convert it to a horizontal pixel value.
    if(freq_lower_edge.has_value())
    {
        // converts hz -> horizontal pixel coordinate (x value).
        // offset by bottom edge of capture span, then divide by the sample rate to convert
        double capture_lower_edge_hz = this->center_frequency_hz - (this->sample_rate_sps / 2);
        return qreal{((freq_lower_edge.value() - capture_lower_edge_hz) / this->sample_rate_sps) * this->spectrogram_width};
    }

    // if a value doesn't exist, just use the left-most pixel value on the screen (0.0).
    return qreal{0.0};
}


qreal QAnnotation::y() const
{
    // translate annotation's sample_start to y coordinate (pixels).
    std::optional<int64_t> sample_start = this->ann.sample_start();

    // if a value exists, convert to a vertical pixel value along the height of the spectrogram.
    if(sample_start.has_value())
    {
        double d_sample_start = static_cast<double>(sample_start.value());
        double d_spec_width = static_cast<double>(this->spectrogram_width);
        return qreal{d_sample_start / d_spec_width};
    }

    // if a value doesn't exist, just use the top-most pixel value on the screen (0.0).
    return qreal{0.0};
}


qreal QAnnotation::width() const
{
    // translate annotation's freq start & stop to the annotation's width (pixels).
    std::optional<double> freq_lower_edge = this->ann.freq_lower_edge();
    std::optional<double> freq_upper_edge = this->ann.freq_upper_edge();
    if(freq_lower_edge.has_value() && freq_upper_edge.has_value())
    {
        // convert annotation width -> annotation width
        double capture_lower_edge_hz = this->center_frequency_hz - (this->sample_rate_sps / 2);
        double lower_frac = (freq_lower_edge.value() - capture_lower_edge_hz) / this->sample_rate_sps;
        double upper_frac = (freq_upper_edge.value() - capture_lower_edge_hz) / this->sample_rate_sps;
        return qreal{(upper_frac - lower_frac) * this->spectrogram_width};
    }

    // if either upper or lower edge doesn't exist, return the full width of the spectrogram.
    return qreal{static_cast<double>(this->spectrogram_width)};
}


qreal QAnnotation::height() const
{
    // translate annotation's sample_count to annotation's height (pixels).
    std::optional<int64_t> sample_count = this->ann.sample_count();

    // return a value if sample_count exists.
    if(sample_count.has_value())
        return qreal{static_cast<double>(sample_count.value()) / this->spectrogram_width};

    // if sample_count doesn't exist, return 1.0.
    return qreal{1.0};
}


void QAnnotation::setX()
{

}


void QAnnotation::setY()
{

}


void QAnnotation::setWidth()
{

}


void QAnnotation::setHeight()
{

}
