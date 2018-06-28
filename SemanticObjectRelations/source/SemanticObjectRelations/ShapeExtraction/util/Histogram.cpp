#include "Histogram.h"

#include <algorithm>

using namespace semrel;
using std::size_t;

Histogram::Histogram()
{
}

Histogram::Histogram(const std::vector<float>& data, size_t numberOfBins)
{
    min = data.front();
    max = data.front();

    for (float d : data)
    {
        min = std::min(min, d);
        max = std::max(max, d);
    }

    bins.assign(numberOfBins, 0);

    for (float d : data)
    {
        bins[valueToIndex(d)]++;
    }
}

size_t Histogram::valueToIndex(float value) const
{
    // normalized = 0..1
    float normalized = (value - min) / (max - min);
    size_t index = normalized * getNumberOfBins();

    // avoid out-of-bounce errors
    // (if histogram is falsely used, this could lead to peaks at the edges)
    return std::max(size_t(0), std::min(getNumberOfBins() - 1, index));
}

float Histogram::indexToValue(size_t index) const
{
    float normalized = float(index) / getNumberOfBins();
    float value = normalized * (max - min) + min;
    return value;
}

void Histogram::insert(float value)
{
    size_t index = valueToIndex(value);
    bins[index]++;
}

const std::vector<size_t>& Histogram::getBins() const
{
    return bins;
}

size_t Histogram::getNumberOfBins() const
{
    return bins.size();
}

float Histogram::getMinMappedValue() const
{
    return min;
}

float Histogram::getMaxMappedValue() const
{
    return max;
}

std::size_t Histogram::getMinBinIndex() const
{
    return std::distance(bins.begin(), std::min_element(bins.begin(), bins.end()));
}

float Histogram::getMinBinValue() const
{
    return indexToValue(getMaxBinIndex());
}

std::size_t Histogram::getMaxBinIndex() const
{
    return std::distance(bins.begin(), std::max_element(bins.begin(), bins.end()));
}

float Histogram::getMaxBinValue() const
{
    return indexToValue(getMaxBinIndex());
}

void Histogram::applyMedianFilter(size_t size)
{
    std::vector<size_t> newBins(bins.size());
    std::vector<size_t> neighborhood(2 * size + 1);

    for (size_t index = 0; index < bins.size(); index++)
    {
        // handle cases at borders
        size_t beginIndex = std::max(index - size, size_t(0));
        size_t endIndex   = std::min(index + size + 1, bins.size());
        size_t num = endIndex - beginIndex; // common case: num == 2*size+1

        // example: index = 3, size = 2
        // => beginIndex = 3-2 = 1, endIndex = 3+2+1 = 6, num = 6-1 = 5
        // => neighborhood = [1, 6) == [1,5]

        neighborhood.assign(bins.begin() + beginIndex, bins.begin() + endIndex);

        std::sort(neighborhood.begin(), neighborhood.begin() + num);

        newBins[index] = neighborhood[num / 2]; // == median
        // (ignore cases where num is even, this only happens at the borders)
    }

    bins = newBins;
}

float Histogram::popPeak()
{
    size_t peakIndex = getMaxBinIndex();
    float peakValue = indexToValue(peakIndex);

    // remove the peak
    size_t left = peakIndex, right = peakIndex;

    // move left and right while bins are descending
    while (left >= 1 && bins[left - 1] < bins[left])
    {
        ++left;
    }
    while (right < bins.size() - 1 && bins[right + 1] < bins[right])
    {
        ++right;
    }

    // clear bins from left to right
    for (size_t i = left; i <= right; ++i)
    {
        bins[i] = 0;
    }

    return peakValue;
}

namespace semrel
{

    std::ostream& operator<<(std::ostream& os, const Histogram& histo)
    {
        os << "Histogram:\n";
        os << "min:;" << histo.min << ";max:;" << histo.max << ";\n";

        os << "Index:;";
        for (std::size_t index = 0; index < histo.bins.size(); index++)
        {
            os << index << ";";
        }
        os << "\n";
        os << "Values:;";
        for (std::size_t index = 0; index < histo.bins.size(); index++)
        {
            os << histo.indexToValue(index) << ";";
        }
        os << "\n";
        os << "Counts:;";
        for (std::size_t index = 0; index < histo.bins.size(); index++)
        {
            os << histo.bins[index] << ";";
        }
        os << "\n";

        return os;
    }

}
