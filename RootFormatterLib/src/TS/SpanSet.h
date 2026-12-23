#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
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
 * contains_start_in and find_covering also work before finalize() (linear search).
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

        m_sorted_spans = m_spans;
        boost::range::sort(m_sorted_spans, [](const ByteSpan& lhs, const ByteSpan& rhs) { return lhs.start < rhs.start; });

        // Running maximum of the ends: find_covering uses it to stop the
        // backward walk early instead of scanning to the first span.
        m_max_ends.clear();
        m_max_ends.reserve(m_sorted_spans.size());

        uint32_t max_end = 0;
        for (const ByteSpan& span : m_sorted_spans)
        {
            max_end = std::max(max_end, span.end);
            m_max_ends.push_back(max_end);
        }

        m_finalized = true;
    }

    /**
     * @brief The innermost span covering position (start <= position < end), if any.
     * With non-overlapping spans the lookup after finalize() is O(log n);
     * before finalize() a linear search is used, like contains_start_in.
     * @param position Position to check.
     * @return The innermost covering span, if any.
     */
    [[nodiscard]]
    std::optional<ByteSpan> find_covering(const uint32_t position) const
    {
        if (!m_finalized)
        {
            // The innermost covering span: same result as the sorted lookup.
            std::optional<ByteSpan> covering;
            for (const ByteSpan& span : m_spans)
            {
                if (span.start <= position && position < span.end && (!covering || span.start > covering->start))
                {
                    covering = span;
                }
            }

            return covering;
        }

        auto it = boost::range::upper_bound(m_sorted_spans, position,
        [](const uint32_t value, const ByteSpan& span)
        {
            return value < span.start;
        });

        if (it == m_sorted_spans.begin())
        {
            return std::nullopt;
        }

        // Spans before the first one whose prefix maximum end passes position
        // cannot cover it: the walk stops there instead of reaching the first
        // span. For non-overlapping spans this makes the lookup O(log n).
        const auto first_candidate_it = boost::range::lower_bound(m_max_ends, position,
        [](const uint32_t max_end, const uint32_t value)
        {
            return max_end <= value;
        });
        const std::size_t first_candidate = static_cast<std::size_t>(std::distance(m_max_ends.begin(), first_candidate_it));

        // Nested spans may hide the covering one behind a closer start.
        for (std::size_t index = static_cast<std::size_t>(std::distance(m_sorted_spans.begin(), it)); index > first_candidate; --index)
        {
            const ByteSpan& span = m_sorted_spans[index - 1];

            if (position < span.end)
            {
                return span;
            }
        }

        return std::nullopt;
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
    std::vector<ByteSpan> m_sorted_spans;
    std::vector<uint32_t> m_starts;
    std::vector<uint32_t> m_ends;
    std::vector<uint32_t> m_max_ends;
    bool m_finalized = false;
};

}  // namespace TS
