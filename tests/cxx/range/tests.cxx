#include "range.hpp"

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include <cmath>
#include <list>
#include <stdexcept>
#include <vector>

TEST_CASE("initialization") {
    using R = Range<std::uint32_t>;

    // default ctor
    R a;
    REQUIRE(a.size() == 0);
    REQUIRE(a.empty());

    // empty range
    R b(2, 2);
    REQUIRE(b.size() == 0);
    REQUIRE(b.empty());
    REQUIRE(b.unary() == false);

    // unary range
    R c(2);
    REQUIRE(c.size() == 1);
    REQUIRE(c.empty() == false);
    REQUIRE(c.unary() == true);
    REQUIRE(c.start() == 2);
    REQUIRE(c.end() == 3);

    // normal range
    R d(10, 20);
    REQUIRE(d.size() == 10);
    REQUIRE(d.empty() == false);

    // use constructor for invalid range
    REQUIRE_THROWS_AS(R(10, 9), std::invalid_argument);
}

TEST_CASE("comparison") {
    using R = Range<std::uint8_t>;

    R a;
    REQUIRE(a == R(0, 0));

    R b(2, 2);
    REQUIRE(b == R(2, 2));
    REQUIRE_FALSE(b == R(2, 3));
    REQUIRE_FALSE(b == R(3, 3));
    REQUIRE_FALSE(b == R(0, 0));
}

TEST_CASE("disjoint, overlap") {
    using R = Range<std::uint32_t>;

    SUBCASE("empty ranges always disjoint") {
        REQUIRE(R().disjoint(R()));
        REQUIRE(!R().overlaps(R()));

        REQUIRE(R(4, 4).disjoint(R(4, 4)));
        REQUIRE(!R(4, 4).overlaps(R(4, 4)));

        REQUIRE(R(4, 4).disjoint(R(5, 5)));
        REQUIRE(!R(4, 4).overlaps(R(5, 5)));
    }
    SUBCASE("adjacent nonverlapping ranges are disjoint") {
        REQUIRE(R(1, 2).disjoint(R(2, 3)));
        REQUIRE(!R(1, 2).overlaps(R(2, 3)));

        REQUIRE(R(0, 10).disjoint(R(10, 11)));
        REQUIRE(!R(0, 10).overlaps(R(10, 11)));
    }

    SUBCASE("disjoint examples") {
        REQUIRE(R(0, 10).disjoint(R(20, 30)));
        REQUIRE(!R(0, 10).overlaps(R(20, 30)));

        REQUIRE(R(20, 30).disjoint(R(19, 20)));
        REQUIRE(!R(20, 30).overlaps(R(19, 20)));
    }

    SUBCASE("non-disjoint examples") {
        REQUIRE_FALSE(R(0, 10).disjoint(R(9, 10)));
        REQUIRE(R(0, 10).overlaps(R(9, 10)));

        REQUIRE_FALSE(R(0, 10).disjoint(R(9, 11)));
        REQUIRE(R(0, 10).overlaps(R(9, 11)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(4, 6)));
        REQUIRE(R(5, 10).overlaps(R(4, 6)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(5, 6)));
        REQUIRE(R(5, 10).overlaps(R(5, 6)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(5, 10)));
        REQUIRE(R(5, 10).overlaps(R(5, 10)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(4, 11)));
        REQUIRE(R(5, 10).overlaps(R(4, 11)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(5, 11)));
        REQUIRE(R(5, 10).overlaps(R(5, 11)));

        REQUIRE_FALSE(R(5, 10).disjoint(R(4, 9)));
        REQUIRE(R(5, 10).overlaps(R(4, 9)));
    }
}

TEST_CASE("adjacency") {
    using R = Range<std::uint32_t>;
    REQUIRE(R(0, 1).adjacent(R(1, 2)));
    REQUIRE(R(1, 2).adjacent(R(0, 1)));
    REQUIRE(!R(2, 3).adjacent(R(0, 1)));
    REQUIRE(!R(0, 1).adjacent(R(2, 3)));
}

TEST_CASE("containment") {
    using R = Range<std::uint32_t>;
    REQUIRE(R(4, 8).contains(R(4, 8)));
    REQUIRE(R(4, 8).contains(R(5, 7)));
    REQUIRE(R(1, 2).contains(R(1, 2)));
    REQUIRE(!R(4, 8).contains(R(3, 8)));
    REQUIRE(!R(4, 8).contains(R(4, 9)));
    REQUIRE(!R(4, 8).contains(R(3, 9)));
}

TEST_CASE("mergeable") {
    using R = Range<std::uint32_t>;
    REQUIRE(R(4, 8).mergeable(R(4, 8)));
    REQUIRE(R(4, 8).mergeable(R(4, 9)));
    REQUIRE(R(4, 8).mergeable(R(3, 8)));
    REQUIRE(R(4, 8).mergeable(R(5, 7)));
    REQUIRE(R(4, 8).mergeable(R(1, 4)));
    REQUIRE(R(4, 8).mergeable(R(8, 9)));
    REQUIRE(!R(4, 8).mergeable(R(1, 3)));
    REQUIRE(!R(4, 8).mergeable(R(9, 10)));
}

TEST_CASE("merge") {
    using R = Range<std::uint32_t>;
    R a(4, 8);

    // disjoint below
    REQUIRE(a.merge(R(1, 3)) == 0);
    REQUIRE(a == R(4, 8));

    // disjoint above
    REQUIRE(a.merge(R(9, 10)) == 0);
    REQUIRE(a == R(4, 8));

    // adjacent below
    a = R(4, 8);
    auto res = a.merge(R(3, 4));
    REQUIRE(res == 1);
    REQUIRE(a == R(3, 8));

    // overlap below
    a = R(4, 8);
    res = a.merge(R(3, 5));
    REQUIRE(res == 1);
    REQUIRE(a == R(3, 8));

    // identical
    a = R(4, 8);
    res = a.merge(R(4, 8));
    REQUIRE(res == 0);
    REQUIRE(a == R(4, 8));

    // contained
    a = R(4, 8);
    res = a.merge(R(5, 7));
    REQUIRE(res == 0);
    REQUIRE(a == R(4, 8));

    // adjacent above
    a = R(4, 8);
    res = a.merge(R(8, 9));
    REQUIRE(res == 1);
    REQUIRE(a == R(4, 9));

    // overlap above
    a = R(4, 8);
    res = a.merge(R(7, 9));
    REQUIRE(res == 1);
    REQUIRE(a == R(4, 9));

    // enclosing
    a = R(4, 8);
    res = a.merge(R(3, 9));
    REQUIRE(res == 2);
    REQUIRE(a == R(3, 9));
}

TEST_CASE("split") {
    using R = Range<std::uint32_t>;

    SUBCASE("no overlap, not adjacent") {
        R a(10, 20);
        R b(30, 40);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res).empty());
        REQUIRE(std::get<1>(res).empty());
        REQUIRE(std::get<2>(res).empty());
    }
    SUBCASE("no overlap, adjacent") {
        R a(10, 20);
        R b(20, 30);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res).empty());
        REQUIRE(std::get<1>(res).empty());
        REQUIRE(std::get<2>(res).empty());
    }
    SUBCASE("overlap below") {
        R a(10, 20);
        R b(8, 11);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res) == R());
        REQUIRE(std::get<1>(res) == R(10, 11));
        REQUIRE(std::get<2>(res) == R(11, 20));
    }
    SUBCASE("overlap above") {
        R a(10, 20);
        R b(19, 22);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res) == R(10, 19));
        REQUIRE(std::get<1>(res) == R(19, 20));
        REQUIRE(std::get<2>(res) == R());
    }
    SUBCASE("overlap inside") {
        R a(10, 20);
        R b(11, 19);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res) == R(10, 11));
        REQUIRE(std::get<1>(res) == R(11, 19));
        REQUIRE(std::get<2>(res) == R(19, 20));
    }
    SUBCASE("overlap all, exact") {
        R a(10, 20);
        R b(10, 20);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res) == R());
        REQUIRE(std::get<1>(res) == R(10, 20));
        REQUIRE(std::get<2>(res) == R());
    }
    SUBCASE("overlap all, enclosed") {
        R a(10, 20);
        R b(9, 21);
        auto res = a.split(b);
        REQUIRE(std::get<0>(res) == R());
        REQUIRE(std::get<1>(res) == R(10, 20));
        REQUIRE(std::get<2>(res) == R());
    }
}

TEST_CASE("split_at") {
    using R = Range<std::uint32_t>;

    SUBCASE("n >= rangesz") {
        R a(10, 20);
        auto res = a.split_at(11);
        REQUIRE(std::get<0>(res) == R(10, 20));
        REQUIRE(std::get<1>(res).empty());
    }
    SUBCASE("n == rangesz") {
        R a(10, 20);
        auto res = a.split_at(a.size());
        REQUIRE(std::get<0>(res) == R(10, 20));
        REQUIRE(std::get<1>(res).empty());
    }
    SUBCASE("n == 0") {
        R a(10, 20);
        auto res = a.split_at(0);
        REQUIRE(std::get<0>(res).empty());
        REQUIRE(std::get<1>(res) == R(10, 20));
    }
    SUBCASE("n == 1") {
        R a(10, 20);
        auto res = a.split_at(1);
        REQUIRE(std::get<0>(res) == R(10, 11));
        REQUIRE(std::get<1>(res) == R(11, 20));
    }
    SUBCASE("n == 2") {
        R a(10, 20);
        auto res = a.split_at(2);
        REQUIRE(std::get<0>(res) == R(10, 12));
        REQUIRE(std::get<1>(res) == R(12, 20));
    }
    SUBCASE("n == sz-1") {
        R a(10, 20);
        auto res = a.split_at(a.size() - 1);
        REQUIRE(std::get<0>(res) == R(10, 19));
        REQUIRE(std::get<1>(res) == R(19, 20));
    }

    SUBCASE("rangesz==1") {
        R a(10, 11);
        auto res = a.split_at(0);
        REQUIRE(std::get<0>(res).empty());
        REQUIRE(std::get<1>(res) == R(10, 11));
    }
}

TEST_CASE("halve") {
    using R = Range<std::uint32_t>;

    SUBCASE("sz == 0") {
        R a;
        auto res = a.halve();
        REQUIRE(std::get<0>(res).empty());
        REQUIRE(std::get<1>(res).empty());
    }
    SUBCASE("n == 1") {
        R a(10, 11);
        auto res = a.halve();
        REQUIRE(std::get<0>(res) == R(10, 11));
        REQUIRE(std::get<1>(res).empty());
    }
    SUBCASE("n == 2") {
        R a(10, 12);
        auto res = a.halve();
        REQUIRE(std::get<0>(res) == R(10, 11));
        REQUIRE(std::get<1>(res) == R(11, 12));
    }
    SUBCASE("n == 3") {
        R a(10, 13);
        auto res = a.halve();
        REQUIRE(std::get<0>(res) == R(10, 12));
        REQUIRE(std::get<1>(res) == R(12, 13));
    }
    SUBCASE("n == 1000") {
        R a(0, 1000);
        auto res = a.halve();
        REQUIRE(std::get<0>(res) == R(0, 500));
        REQUIRE(std::get<1>(res) == R(500, 1000));
    }
    SUBCASE("n == 1001") {
        R a(0, 1001);
        auto res = a.halve();
        REQUIRE(std::get<0>(res) == R(0, 501));
        REQUIRE(std::get<1>(res) == R(501, 1001));
    }
}

TEST_CASE("divide") {
    using R = Range<std::uint32_t>;
    std::vector<R> rs;
    const auto cb = [&rs](R r) {
        rs.push_back(r);
    };

    SUBCASE("sz == 0") {
        R a;
        rs.clear();
        a.divide(2, cb, true);
        REQUIRE(rs.size() == 0);
    }
    SUBCASE("n == 1") {
        R a(1, 2);
        rs.clear();
        a.divide(2, cb, true);
        REQUIRE(rs.size() == 1);
        REQUIRE(rs[0] == R(1, 2));
    }
    SUBCASE("n == 2") {
        R a(10, 12);
        rs.clear();
        a.divide(1, cb, true);
        REQUIRE(rs.size() == 2);
        REQUIRE(rs[0] == R(10, 11));
        REQUIRE(rs[1] == R(11, 12));
    }
    SUBCASE("n == 2, bunch_tail=true") {
        R a(10, 13);
        rs.clear();
        a.divide(2, cb, true);
        REQUIRE(rs.size() == 1);
        REQUIRE(rs[0] == R(10, 13));
    }
    SUBCASE("n == 2, bunch_tail=false") {
        R a(10, 13);
        rs.clear();
        a.divide(2, cb, false);
        REQUIRE(rs.size() == 2);
        REQUIRE(rs[0] == R(10, 12));
        REQUIRE(rs[1] == R(12, 13));
    }
    SUBCASE("n == 3, bunch_tail=true") {
        R a(10, 20);
        rs.clear();
        a.divide(3, cb, true);
        REQUIRE(rs.size() == 3);
        REQUIRE(rs[0] == R(10, 13));
        REQUIRE(rs[1] == R(13, 16));
        REQUIRE(rs[2] == R(16, 20));
    }
    SUBCASE("n == 3, bunch_tail=false") {
        R a(10, 20);
        rs.clear();
        a.divide(3, cb, false);
        REQUIRE(rs.size() == 4);
        REQUIRE(rs[0] == R(10, 13));
        REQUIRE(rs[1] == R(13, 16));
        REQUIRE(rs[2] == R(16, 19));
        REQUIRE(rs[3] == R(19, 20));
    }
    SUBCASE("n == 1") {
        R a(10, 14);
        rs.clear();
        a.divide(1, cb, false);
        REQUIRE(rs.size() == 4);
        REQUIRE(rs[0] == R(10, 11));
        REQUIRE(rs[1] == R(11, 12));
        REQUIRE(rs[2] == R(12, 13));
        REQUIRE(rs[3] == R(13, 14));
    }
}

TEST_CASE("is_sorted") {
    using R = Range<std::uint32_t>;
    using L = std::vector<R>;

    const auto cb = [](auto it) {
        return *it;
    };

    SUBCASE("empty list") {
        L v;
        REQUIRE(R::is_sorted(v, cb));
    }
    SUBCASE("1-elem list") {
        L v {R(10, 12)};
        REQUIRE(R::is_sorted(v, cb));
    }
    SUBCASE("elems in sorted order") {
        L v {
          R(10, 12),
          R(12, 13),
          R(15, 20),
          R(20, 30),
          R(50, 100),
        };
        REQUIRE(R::is_sorted(v, cb));
    }
    SUBCASE("elems in sorted order of start but not endpoint") {
        L v {
          R(10, 12),
          R(10, 11),
          R(12, 13),
          R(15, 20),
          R(16, 19),
          R(17, 18),
        };
        REQUIRE(R::is_sorted(v, cb));
    }
    SUBCASE("elems out of order") {
        L v {
          R(10, 12),
          R(9, 10),
          R(15, 20),
          R(12, 15),
        };
        REQUIRE(!R::is_sorted(v, cb));
    }

    SUBCASE("another other container") {
        using CT = std::list<std::pair<std::string, R>>;

        CT v {
          {"abc", R(10, 20)},
          {"xxx", R(12, 19)},
          {"??",  R(13, 25)},
          {"",    R(30, 50)},
        };

        REQUIRE(R::is_sorted(v, [](auto it) {
            return it->second;
        }));

        v.push_back({"", R(29, 30)});

        REQUIRE(!R::is_sorted(v, [](auto it) {
            return it->second;
        }));
    }
}

TEST_CASE("is_sorted_nonoverlapping") {
    using R = Range<std::uint32_t>;
    using L = std::vector<R>;

    const auto cb = [](auto it) {
        return *it;
    };

    SUBCASE("empty list") {
        L v;
        REQUIRE(R::is_sorted_nonoverlapping(v, cb));
    }
    SUBCASE("1-elem list") {
        L v {R(10, 12)};
        REQUIRE(R::is_sorted_nonoverlapping(v, cb));
    }
    SUBCASE("elems in sorted order, nonverlapping") {
        L v {
          R(10, 12),
          R(12, 13),
          R(15, 20),
        };
        REQUIRE(R::is_sorted_nonoverlapping(v, cb));
    }
    SUBCASE("elems in sorted order, overlapping") {
        L v {
          R(10, 12),
          R(11, 13),
          R(15, 20),
        };
        REQUIRE(!R::is_sorted_nonoverlapping(v, cb));
    }
    SUBCASE("elems in unsorted order, nonoverlapping ") {
        L v {
          R(10, 12),
          R(12, 13),
          R(9, 10),
        };
        REQUIRE(!R::is_sorted_nonoverlapping(v, cb));
    }
    SUBCASE("elems in unsorted order, overlapping ") {
        L v {
          R(10, 12),
          R(12, 13),
          R(11, 13),
        };
        REQUIRE(!R::is_sorted_nonoverlapping(v, cb));
    }
}

int main(int argc, char **argv) {
    doctest::Context ctx;

    ctx.setOption("abort-after",
                  1);  // default - stop after 5 failed asserts

    ctx.applyCommandLine(argc, argv);  // apply command line - argc / argv

    ctx.setOption("no-breaks",
                  true);  // override - don't break in the debugger

    int res = ctx.run();  // run test cases unless with --no-run

    if (ctx.shouldExit())  // query flags (and --exit) rely on this
    {
        return res;  // propagate the result of the tests
    }

    return 0;
}
