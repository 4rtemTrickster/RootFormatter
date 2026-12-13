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

/// Набор байтовых диапазонов с отсортированными границами:
/// подсчёт вложенности и проверка закрытия диапазона за O(log n).
/// Запросы count_containing/count_covering/ends_at требуют finalize();
/// contains_start_in до finalize() работает линейным поиском.
class SpanSet final
{
public:
    /// Пустые диапазоны не добавляются: они не несут позиций и ломают подсчёт.
    /// После finalize() границы уже отсортированы, и добавление сделало бы их
    /// несогласованными: это ошибка использования, а не тихий неверный ответ.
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

    /// Идемпотентен: повторный вызов не дублирует границы.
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

    /// Сколько диапазонов содержат position строго внутри (start < position < end).
    [[nodiscard]]
    int count_containing(const uint32_t position) const
    {
        // {start < position} минус {end <= position}: end > start всегда,
        // поэтому второе множество вложено в первое.
        const auto starts_before     = boost::range::lower_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_before) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    [[nodiscard]]
    bool ends_at(const uint32_t position) const
    {
        return boost::range::binary_search(m_ends, position);
    }

    /// Как count_containing, но включает диапазон, начинающийся ровно в position.
    [[nodiscard]]
    int count_covering(const uint32_t position) const
    {
        const auto starts_not_after  = boost::range::upper_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_not_after) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    /// Есть ли среди диапазонов начинающийся строго внутри (begin, end).
    /// До finalize() границы не отсортированы: используется линейный поиск.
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

    [[nodiscard]]
    const std::vector<ByteSpan>& spans() const noexcept { return m_spans; }

private:
    std::vector<ByteSpan> m_spans;
    std::vector<uint32_t> m_starts;
    std::vector<uint32_t> m_ends;
    bool m_finalized = false;
};

}  // namespace TS
