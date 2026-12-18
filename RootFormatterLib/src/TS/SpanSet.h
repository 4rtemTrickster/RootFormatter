#pragma once

#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <vector>

#include <boost/range/algorithm/binary_search.hpp>
#include <boost/range/algorithm/lower_bound.hpp>
#include <boost/range/algorithm/sort.hpp>
#include <boost/range/algorithm/upper_bound.hpp>

namespace TS
{

struct ByteSpan
{
    uint32_t start = 0;
    uint32_t end   = 0;
};

/**
 * @brief A set of byte spans with sorted boundaries:
 * nesting counts and span-end checks in O(log n).
 * The count_containing/count_covering/ends_at queries require finalize();
 * contains_start_in works by linear search before finalize().
 */
class SpanSet final
{
public:
    /**
     * @brief Adds a byte span. Empty spans are not added:
     * they carry no positions and break counting.
     * After finalize() the boundaries are already sorted, and adding would make them
     * inconsistent: that is a usage error, not a silently wrong answer.
     * @param span The span to add.
     */
    void add(const ByteSpan span)
    {
        if (m_finalized)
        {
            throw std::logic_error("SpanSet::add after finalize");
        }

        if (span.start >= span.end)
        {
            return;
        }

        m_spans.push_back(span);
    }

    /**
     * @brief Idempotent: a repeated call does not duplicate boundaries.
     */
    void finalize()
    {
        m_starts.clear();
        m_ends.clear();
        m_starts.reserve(m_spans.size());
        m_ends.reserve(m_spans.size());

        for (const ByteSpan& span : m_spans)
        {
            m_starts.push_back(span.start);
            m_ends.push_back(span.end);
        }

        boost::range::sort(m_starts);
        boost::range::sort(m_ends);

        m_finalized = true;
    }

    /**
     * @brief How many spans strictly contain position (start < position < end).
     * @param position Position to check.
     * @return Number of spans strictly containing position.
     */
    [[nodiscard]]
    int count_containing(const uint32_t position) const
    {
        // {start < position} minus {end <= position}: end > start always,
        // so the second set is nested in the first.
        const auto starts_before     = boost::range::lower_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_before) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    /**
     * @brief Whether some span ends exactly at position.
     * @param position Position to check.
     * @return true if at least one span ends at position.
     */
    [[nodiscard]]
    bool ends_at(const uint32_t position) const
    {
        return boost::range::binary_search(m_ends, position);
    }

    /**
     * @brief Like count_containing, but includes a span starting exactly at position.
     * @param position Position to check.
     * @return Number of spans covering position (including ones starting at position).
     */
    [[nodiscard]]
    int count_covering(const uint32_t position) const
    {
        const auto starts_not_after  = boost::range::upper_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_not_after) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    /**
     * @brief Whether any span starts strictly inside (begin, end).
     * Before finalize() the boundaries are unsorted: linear search is used.
     * @param begin Interval start (exclusive).
     * @param end Interval end (exclusive).
     * @return true if at least one span starts strictly inside the interval.
     */
    [[nodiscard]]
    bool contains_start_in(const uint32_t begin, const uint32_t end) const
    {
        if (!m_finalized)
        {
            for (const ByteSpan& span : m_spans)
            {
                if (span.start > begin && span.start < end)
                {
                    return true;
                }
            }

            return false;
        }

        const auto it = boost::range::upper_bound(m_starts, begin);
        return it != m_starts.end() && *it < end;
    }

    /**
     * @brief Returns a reference to the vector of all added spans.
     * @return Const reference to the span vector.
     */
    [[nodiscard]]
    const std::vector<ByteSpan>& spans() const noexcept { return m_spans; }

private:
    std::vector<ByteSpan> m_spans;
    std::vector<uint32_t> m_starts;
    std::vector<uint32_t> m_ends;
    bool m_finalized = false;
};

}  // namespace TS
