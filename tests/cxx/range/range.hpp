#pragma once

#include <concepts>
#include <cstdint>
#include <format>
#include <limits>
#include <stdexcept>
#include <type_traits>

template<std::unsigned_integral T>
class Range {
private:
    T m_start = 0;
    T m_end = 0;

public:
    Range() = default;
    Range(const Range &) = default;
    Range(Range &&) = default;
    Range &operator=(const Range &) = default;
    Range &operator=(Range &&) = default;

    // Make a deep copy of this.
    Range clone() const { return Range(m_start, m_end); }

    explicit Range(T start, T end) { set(start, end); }

    explicit Range(T i) { set(i, i + 1); }

    auto start() const { return m_start; }

    auto end() const { return m_end; }

    constexpr std::size_t size() const { return Range::size(m_start, m_end); }

    constexpr bool empty() const { return this->size() == 0; }

    static Range make_empty() { return Range(0, 0); }

    // True if the range has size 1.
    constexpr bool unary() const { return this->size() == 1; }

    std::string str() const {
        // cast u8 to higher type, else it will be printed as a char.
        using print_type = std::conditional_t<
          sizeof(T) == 1 && std::is_integral_v<T>,
          std::conditional_t<std::is_signed_v<T>, std::int32_t, std::uint32_t>,
          T>;

        return std::format("R[{},{})",
                           static_cast<print_type>(m_start),
                           static_cast<print_type>(m_end));
    }

    void dump(std::ostream &o) const {
        // if char sized, the print will be garbage, so cast to
        // wider integral type
        o << str();
    }

    friend std::ostream &operator<<(std::ostream &ostream, const Range &r) {
        r.dump(ostream);
        return ostream;
    }

    bool operator==(const Range &rhs) const {
        return m_start == rhs.m_start && m_end == rhs.m_end;
    }

    // True if there is no overlap between the current range and other.
    // NOTE: while two ranges are _disjoint_, they _could_ still be adjacent
    // and therefore mergeable; consider: [3, 7) and [7, 8).
    // NOTE: empty ranges are always disjoint.
    bool disjoint(const Range &other) const {
        auto max_start = std::max(m_start, other.m_start);
        auto min_end = std::min(m_end, other.m_end);

        // NOTE: >= because the range has an exclusive end;
        // else use > if inclusive.
        return max_start >= min_end;
    }

    // True if other is either fully or partially contained within this.
    bool overlaps(const Range &other) const { return !disjoint(other); }

    // True if x is contained in the current ack range.
    bool contains(T x) const { return x >= m_start && x <= m_end; }

    // True if the given ack range is fully contained
    // within the current ack range.
    bool contains(const Range &other) const {
        return other.m_start >= m_start && other.m_end <= m_end;
    }

    // True if one range starts where another ends.
    bool adjacent(const Range &other) const {
        return m_start == other.m_end || m_end == other.m_start;
    }

    // True if the given point is equal to m_end or to m_start - 1.
    bool adjacent(T point) const { return adjacent(Range(point)); }

    // True if two ranges a and b should be merged into one single range.
    // This is when either of the following cases is true.
    // - a == b
    // - a and b overlap
    // - a and b have an adjacent bound. E.g. [5,7) and [7,9) => [5,9).
    bool mergeable(const Range &other) const {
        return (overlaps(other) || adjacent(other));
    }

    // Merge other into this and return how much larger this has grown.
    // If this and other are disjoint, or if other is completely contained,
    // then 0 is returned and this is left unchanged.
    T merge(const Range &other) {
        if (!mergeable(other)) {
            return 0;
        }

        const auto size_before = size();
        if (other.m_start < m_start) {
            m_start = other.m_start;
        }

        if (other.m_end > m_end) {
            m_end = other.m_end;
        }

        const T increase = size() - size_before;
        return increase;
    }

    // Let a=this, b=other. If a and b are disjoint, return empty ranges.
    //   Else return l, m, r, where:
    //   - m is the overlap of a and b
    //   - l is the part of a preceding the overlap
    //   - r is the part of a following the overlap
    //   l or/and r may be empty.
    std::tuple<Range, Range, Range> split(const Range &other) {
        Range l, m, r;

        if (empty() or other.empty()) {
            return {l, m, r};
        }

        const auto max_start = std::max(m_start, other.m_start);
        const auto min_end = std::min(m_end, other.m_end);

        // disjoint, return empty ranges for all
        if (max_start >= min_end) {
            return {l, r, m};
        }

        if (m_start < max_start) l = Range(m_start, max_start);
        m = Range(max_start, min_end);
        if (min_end < m_end) r = Range(min_end, m_end);

        return {l, m, r};
    }

    // Given an arbitrary Range object, if range.len > N, then
    // return a,b:
    //     - a: a shrunk range of len N
    //     - b: a range containing the excess
    //
    // if n <= range.len, return a copy of this, and an empty range.
    std::pair<Range, Range> split_at(T n) const {
        auto len = size();
        if (len <= n) {
            return {clone(), Range()};
        }

        const auto splitpoint = m_start + n;
        return {Range(m_start, splitpoint), Range(splitpoint, m_end)};
    }

    // Return two ranges, each half the size of the current range
    // (1st half bigger if halves uneven).
    std::pair<Range, Range> halve() const {
        const auto sz = size();

        if (sz == 0) {
            return {make_empty(), make_empty()};
        }

        const auto first_half_size = (sz + 1) / 2;
        const auto mid = m_start + first_half_size;
        return {Range(m_start, mid), Range(mid, m_end)};
    }

    // GENERATE a list of ranges, each of size n, that together add up to
    //  the current range.
    //  If range_size is not a multiple of n, then:
    //   - if bunch_tail=False, the last subdivision will be smaller than
    //   the rest
    //   - if bunch_tail=True, the last subdivision will be greater than
    //   the rest
    // F is called for each subrange.
    template<typename F>
        requires std::invocable<F, Range>
    void divide(T n, F &&f, bool bunch_tail = false) const {
        const auto sz = size();
        const auto num_iters = sz / n;
        const bool perfect_division = num_iters * n == sz;

        if (perfect_division || !bunch_tail || num_iters <= 0) {
            for (T i = m_start; i < m_end; i += n) {
                f(Range(i, std::min(i + n, m_end)));
            }
        }

        else {
            std::uint32_t i = 0;
            T start = m_start;
            for (; start < m_end; start += n, i++) {
                if (i + 1 == num_iters) {
                    f(Range(start, m_end));
                    break;
                } else {
                    f(Range(start, start + n));
                }
            }
        }
    }

    // Given a container of ranges return True if the ranges are in ascending
    // order of r.start for every range in ranges. O(n).
    // Given a container iterator, f must return the range.
    template<typename Container, typename F>
        requires std::is_invocable_r_v<Range, F, typename Container::iterator>
    static bool is_sorted(Container const &ranges, F &&f) {
        constexpr auto min_start = std::numeric_limits<T>::min();
        Range prev(min_start, min_start + 1);

        for (auto it = ranges.begin(); it != ranges.end(); ++it) {
            const Range cur = f(it);
            if (cur.m_start < prev.m_start) {
                return false;
            }
            prev = cur;
        }
        return true;
    }

    // Given a container of ranges return True if the ranges are in ascending
    // order of r.start for every range in ranges, and no ranges overlap.
    // O(n).
    // Given a container iterator, f must return the range.
    template<typename Container, typename F>
        requires std::is_invocable_r_v<Range, F, typename Container::iterator>
    static bool is_sorted_nonoverlapping(Container const &ranges, F &&f) {
        constexpr auto min_start = std::numeric_limits<T>::min();
        Range prev(min_start, min_start + 1);

        bool is_first = true;

        for (auto it = ranges.begin(); it != ranges.end(); ++it) {
            const Range cur = f(it);
            if (cur.m_start < prev.m_start) {
                return false;
            }
            if (!is_first) {
                if (cur.overlaps(prev)) {
                    return false;
                }
            } else {
                is_first = false;
            }
            prev = cur;
        }
        return true;
    }

private:
    static constexpr T size(T start, T high) { return high - start; }

    // Return the size of the range (the sequence number space
    // covered i.e. everything in [start,end))
    static constexpr T size(Range r) { return size(r.m_start, r.m_end); }

    void set(T start, T end) {
        if (start > end) [[unlikely]] {
            throw std::invalid_argument("BUG: Bad range with start > end");
        }

        m_start = start;
        m_end = end;
    }
};
