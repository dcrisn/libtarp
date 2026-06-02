#pragma once

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>

extern "C" {
#include <sys/random.h>
}

namespace tarp {
namespace random {

namespace detail {
// Thread-local random engine
inline std::mt19937_64 &get_engine() {
    static thread_local std::mt19937_64 engine {std::random_device {}()};
    return engine;
}
}  // namespace detail

// set the seed used by the thread-local PRNG
inline void set_seed(std::uint64_t seed) {
    detail::get_engine().seed(seed);
}

// Get a random value that can be used for seeding.
inline std::uint64_t get_seed() {
    // Note: mt19937 doesn't expose its seed, so we return a random value
    // that can be used for seeding. For true reproducibility, use set_seed.
    return std::uniform_int_distribution<std::uint64_t> {}(
      detail::get_engine());
}

// Return true or false, with the likelihood of returning
// true being given by the likelihood_of_true fraction.
inline bool toss(float likelihood_of_true = 0.5) {
    const auto P = likelihood_of_true;
    if (P < 0.0 || P > 1.0) {
        throw std::invalid_argument("Probability must be in [0, 1]");
    }

    return std::bernoulli_distribution(P)(detail::get_engine());
}

// Return true or false, always with likelihood 0.5.
// It does not involve floats, so it is faster than toss().
inline bool fairtoss() {
    return std::uniform_int_distribution<int>(0, 1)(detail::get_engine());
}

// Pick from range [min, max].
template<typename T>
T pick(T min, T max) {
    auto &rng = detail::get_engine();
    if constexpr (std::is_integral_v<std::decay_t<T>>) {
        return std::uniform_int_distribution<T> {min, max}(rng);
    } else {
        return std::uniform_real_distribution<T> {min, max}(rng);
    }
}

// Pick a value from a list of values and weights:
// [(v1, w1), (v2, w2), ... (vn, wn)]
template<typename T, typename W = double>
T weighted_pick(std::initializer_list<std::pair<T, W>> values) {
    std::vector<W> cumulative_weights;
    cumulative_weights.reserve(values.size());

    W sum = 0;
    for (const auto &[v, w] : values) {
        if (w < 0) {
            throw std::invalid_argument("Weights must be non-negative");
        }
        sum += w;
        cumulative_weights.push_back(sum);
    }

    if (sum <= 0) {
        throw std::invalid_argument("Total weight must be positive");
    }

    W random_val =
      std::uniform_real_distribution<W> {0, sum}(detail::get_engine());
    auto it = std::lower_bound(
      cumulative_weights.begin(), cumulative_weights.end(), random_val);
    std::size_t index = std::distance(cumulative_weights.begin(), it);

    auto val_it = values.begin();
    std::advance(val_it, index);
    return *val_it;
}

// Pick a value from a vector with an associated
// list of weights:
// v[i1, i2, i3, ..., in]
// w[w1, w2, w3, ..., wn ]
template<typename T, typename W = double>
const T &weighted_pick(const std::vector<T> &values,
                       const std::vector<W> &weights) {
    if (values.size() != weights.size()) {
        throw std::invalid_argument("Values and weights must have same size");
    }
    if (values.empty()) {
        throw std::invalid_argument("Cannot pick from empty vector");
    }

    std::vector<W> cumulative_weights;
    cumulative_weights.reserve(weights.size());
    W sum = 0;
    for (const auto &w : weights) {
        if (w < 0) {
            throw std::invalid_argument("Weights must be non-negative");
        }
        sum += w;
        cumulative_weights.push_back(sum);
    }

    if (sum <= 0) {
        throw std::invalid_argument("Total weight must be positive");
    }

    W random_val =
      std::uniform_real_distribution<W> {0, sum}(detail::get_engine());
    auto it = std::lower_bound(
      cumulative_weights.begin(), cumulative_weights.end(), random_val);
    std::size_t index = std::distance(cumulative_weights.begin(), it);

    return values[index];
}

// Pick from range [min, max] with step.
// The value is picked from [min, ... min+step*n ..., max],
// for n >= 0.
template<typename T>
T pick(T min, T max, T step) {
    static_assert(std::is_integral_v<std::decay_t<T>>,
                  "Step-based pick only works with integers");
    if (step <= 0) throw std::invalid_argument("Step must be positive");
    T nsteps = (max - min) / step;
    double total_weight = 1 /*min*/ + 1 /*max*/ + nsteps;
    T x = pick<T>(0, nsteps);

    return weighted_pick({
      {min, 1 / total_weight     },
      {x,   nsteps / total_weight},
      {max, 1 / total_weight     }
    });
}

// Pick from initializer list
template<typename T>
T pick(std::initializer_list<T> values) {
    if (values.size() == 0) {
        throw std::invalid_argument("Cannot pick from empty list");
    }
    auto it = values.begin();
    std::advance(it, pick<std::size_t>(0, values.size() - 1));
    return *it;
}

// Pick from vector
template<typename T>
const T &pick(const std::vector<T> &values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot pick from empty vector");
    }
    return values[pick<std::size_t>(0, values.size() - 1)];
}

// Pick from vector [mutable]
template<typename T>
T &pick(std::vector<T> &values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot pick from empty vector");
    }
    return values[pick<std::size_t>(0, values.size() - 1)];
}

// Pick from container [mutable]
template<typename Container>
auto &choice(Container &container) {
    if (container.empty()) {
        throw std::invalid_argument("Cannot choose from empty container");
    }
    auto it = container.begin();
    std::advance(it, pick<std::size_t>(0, container.size() - 1));
    return *it;
}

// Pick from container (cons)
template<typename Container>
const auto &choice(const Container &container) {
    if (container.empty()) {
        throw std::invalid_argument("Cannot choose from empty container");
    }
    auto it = container.begin();
    std::advance(it, pick<std::size_t>(0, container.size() - 1));
    return *it;
}

// Pick n random bytes.
inline std::vector<std::uint8_t> bytes(std::size_t n) {
    std::vector<std::uint8_t> result(n);
    for (auto &byte : result) {
        byte = pick<std::uint8_t>(0, 255);
    }
    return result;
}

// Fill existing buffer with n random bytes
inline void fill_bytes(std::uint8_t *buffer, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        buffer[i] = pick<std::uint8_t>(0, 255);
    }
}

template<typename Container>
void shuffle(Container &container) {
    std::shuffle(container.begin(), container.end(), detail::get_engine());
}

// Sample n random elements from values.
template<typename T>
std::vector<T> sample(const std::vector<T> &values, std::size_t n) {
    if (n > values.size()) {
        throw std::invalid_argument("Sample size cannot exceed vector size");
    }

    std::vector<T> result = values;
    shuffle(result);
    result.resize(n);
    return result;
}

// Sample n random indices [0 ... population_size).
inline std::vector<std::size_t> sample_indices(std::size_t population_size,
                                               std::size_t count) {
    if (count > population_size) {
        throw std::invalid_argument(
          "Sample size cannot exceed population size");
    }

    std::vector<std::size_t> indices(population_size);
    std::iota(indices.begin(), indices.end(), 0);
    shuffle(indices);
    indices.resize(count);
    return indices;
}

// Normal/Gaussian distribution
template<typename T = double>
T normal(T mean = 0.0, T stddev = 1.0) {
    return std::normal_distribution<T> {mean, stddev}(detail::get_engine());
}

// Exponential distribution
template<typename T = double>
T exponential(T lambda = 1.0) {
    return std::exponential_distribution<T> {lambda}(detail::get_engine());
}

// Poisson distribution
inline int poisson(double mean) {
    return std::poisson_distribution<int> {mean}(detail::get_engine());
}

// Create a random string using characters from the given alphabet
inline std::string string(std::size_t length, const std::string &alphabet) {
    if (alphabet.empty()) {
        throw std::invalid_argument("Alphabet cannot be empty");
    }

    std::string result;
    result.reserve(length);
    for (std::size_t i = 0; i < length; ++i) {
        result += alphabet[pick<std::size_t>(0, alphabet.size() - 1)];
    }
    return result;
}

// Generate a random hex string of the given length
inline std::string hex_string(std::size_t length, bool include_prefix = false) {
    static const char hex_chars[] = "0123456789abcdef";
    std::string result;
    result.reserve(length);
    for (std::size_t i = 0; i < length; ++i) {
        result += hex_chars[pick<std::size_t>(0, 15)];
    }
    if (include_prefix) {
        result = "0x" + result;
    }
    return result;
}

// Generate a random alphanumeric string of the given length
inline std::string alphanumeric_string(std::size_t length) {
    static const std::string alphabet = "0123456789"
                                        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                        "abcdefghijklmnopqrstuvwxyz";
    return string(length, alphabet);
}

// Generate a random string with no numerals, only letters
inline std::string alpha_string(std::size_t length, bool lowercase = true) {
    static const std::string upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const std::string lower = "abcdefghijklmnopqrstuvwxyz";
    return string(length, lowercase ? lower : upper);
}

// Generate a random numeric string
inline std::string numeric_string(std::size_t length) {
    static const std::string digits = "0123456789";
    return string(length, digits);
}

// --------------------------
// convenience aliases
// --------------------------
//
inline int randint(int min, int max) {
    return pick(min, max);
}

inline std::size_t randsz(std::size_t min, std::size_t max) {
    return pick(min, max);
}

inline double randdbl(double min = 0.0, double max = 1.0) {
    return pick(min, max);
}

inline float randfloat(float min = 0.0f, float max = 1.0f) {
    return pick(min, max);
}

// --------------------------

namespace pgen {
// Interface for a class that returns a probability [0.0 to 1.0]
// that changes in some way any time p(advance=true) is called,
// or returns the last generated probability if p(advance=false)
// is called.
// Example are:
//  - probability that increases or decreases
//    linearly/exponentially/logarithmically
//
// For example, if you want to simulate selection near the beginning
// of a list, then you can start with a probability of 0.7 and use
// some sort of decrasing probability generator.
class probability_generator {
public:
    virtual float p(bool advance = true) = 0;
};

class linear : public probability_generator {
public:
    // pass step_delta > 0 for increase, and step_delta < 0 for decrease.
    linear(float initial_probability, float step_delta, float limit)
        : m_initial_p(initial_probability)
        , m_step_delta(step_delta)
        , m_limit(limit) {
        if (initial_probability < 0) {
            throw std::invalid_argument(
              "initial_probability cannot be negative");
        }
        if (limit < 0) {
            throw std::invalid_argument("limit cannot be negative");
        }
    }

    float p(bool advance = true) override {
        // linear equation: a=bx+c
        // Here:
        //   c=initial_proabability
        //   b=step_delta
        // Hence the probability at step n is 'bn+c', and the
        // step increase is increase_per_step.
        float p = m_initial_p + (m_steps * m_step_delta);
        if (advance) m_steps++;

        auto result = std::clamp(p, 0.0f, 1.0f);

        // increase
        if (m_step_delta > 0) {
            result = std::min<float>(result, m_limit);
        }
        // decrease
        else {
            result = std::max<float>(result, m_limit);
        }

        return result;
    }

    const double m_initial_p = 0.0;
    std::size_t m_steps = 0;
    double m_step_delta = 0.0;
    double m_limit = 0;
};

//
class exponential : public probability_generator {
public:
    // Use base>1 for exponential growth;
    // Use 0 < base < 1 for exponential decay;
    // NOTE: if base==1, then this is always ==initial_proabability.
    exponential(float initial_probability, float base, float limit)
        : m_initial_p(initial_probability), m_base(base), m_limit(limit) {
        if (base <= 0) {
            throw std::invalid_argument("base must be > 0");
        }
        if (limit < 0) {
            throw std::invalid_argument("limit cannot be negative");
        }
    }

    float p(bool advance = true) override {
        // exponential equation: y=a*b^x
        // Here:
        //   a=initial_proabability [initial value]
        //   b=exponent base
        //   x=exponent
        // Hence the probability at step n is 'a*b^n'; that is,
        // the probability increases by (current_probability * base)
        // at each step. The increment itself increases as
        // current_probability increases.
        float p = m_initial_p * std::pow(m_base, m_steps);
        if (advance) m_steps++;
        p = std::clamp<float>(p, 0, 1);

        // increase
        if (m_base > 1) {
            p = std::min<float>(p, m_limit);
        }
        // decrease
        else {
            p = std::max<float>(p, m_limit);
        }

        return p;
    }

    const double m_initial_p = 0.0;
    const float m_base = 0;
    const float m_limit = 0;
    std::size_t m_steps = 0;
};

}  // namespace pgen

// Get a specified number of cryptographically secure
// random bytes.
// For example, by reading from /dev/urandom.
std::vector<std::uint8_t> get_secure_random_bytes(std::size_t n,
                                                  std::string *e);

// Get a cryptographically secure random integral value.
template<typename T>
constexpr inline T get_secure_random_value() {
    static_assert(std::is_integral_v<T>);
    std::uint8_t buff[sizeof(T)];

    // const std::uint32_t flags = GRND_NONBLOCK;
    // Do wait for initialization to reliably get the bytes.
    const std::uint32_t flags = 0;

    ssize_t ret = getrandom(buff, sizeof(T), flags);

    if (ret < 0) {
        throw std::runtime_error("failed to get secure random value of size " +
                                 std::to_string(sizeof(T)) + ": " +
                                 strerror(errno));
    }

    // should never hapen; in particular, calling getrandom()
    // to get fewer than 256 bytes will not be interrupted by signals.
    else if (ret < static_cast<ssize_t>(sizeof(T))) {
        throw std::runtime_error(
          "unexpected partial bytes in get_secure_random_value()");
    }

    static_assert(sizeof(T) < 256,
                  "unexpected size; exceed 256 getrandom() limit");

    T value = 0;
    std::memcpy(&value, buff, sizeof(value));
    return value;
}

}  // namespace random
};  // namespace tarp
