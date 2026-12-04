# statistics

`statistics` has descriptive statistics, probability distributions, hypothesis tests, confidence intervals, power and sample sizes. The work is done by Fizmo's statistics library, which computes every result with extra precision and rounds it once at the end, so the answers are correct to the last digit of the float type you use.

```walnut
import module.statistics
```

Everything is in the namespace `std::statistics`. Data is passed as a `std::collections::Vector<T>`, and `T` has to be a float type (`float`, `short float`, `double` and so on). Results come back as the same `T`.

## A first example

```walnut
import module.io
import module.statistics

using std::collections::Vector;

function main() -> int {
    Vector<float>: scores(2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0);
    std::io::println(std::statistics::mean(scores), " ", std::statistics::median(scores), " ", std::statistics::population_standard_deviation(scores));

    auto: test = std::statistics::one_mean_t_test(scores, 4.0, std::statistics::Tail::upper);
    std::io::println(test.name, ": p < 0.12? ", test.p_value < 0.12, ", reject at 5%? ", test.reject(0.05));

    std::statistics::Normal<float>: z;
    std::io::println(z.quantile(0.975) > 1.959, " ", z.quantile(0.975) < 1.960);
    return 0;
} end function main
```

This prints `5 4.5 2`, then `One-sample t-test for a mean: p < 0.12? 1, reject at 5%? 0`, then `1 1`.

## How things are named

The names follow one pattern, so they are easy to guess:

- Tests are `<groups>_<parameter>_<distribution>_test`: `one_mean_t_test`, `two_mean_z_test`, `one_proportion_z_test`, `paired_t_test`, `slope_t_test`.
- Intervals are the same with `_interval`: `one_mean_t_interval`, `two_proportion_z_interval`.
- Power is the test's name with `_power`: `one_mean_t_test_power`.
- Sample data goes in as a list of values, or as a [`Sample`](#samples-and-proportions) when you only have the summary numbers. Counts of successes go in as a [`Proportion`](#samples-and-proportions).
- Choices are enums, not `bool` flags: `Tail::lower`, `Tail::upper` or `Tail::two` (the default) for the alternative hypothesis, and `Variances::unequal` (Welch, the default) or `Variances::equal` (pooled) for two-sample t procedures.

## Descriptive statistics

Each takes a `Vector<T>`.

| Function | Gives |
|---|---|
| `sum(data)`, `mean(data)`, `average(data)` | The sum and the arithmetic mean |
| `median(data)`, `mode(data)`, `modes(data)` | The middle value, the most common value, and every most-common value |
| `minimum(data)`, `maximum(data)`, `range(data)` | The extremes and their difference |
| `variance(data)`, `sample_variance(data)`, `population_variance(data)` | The sample variance (divides by n - 1), the same again, and the population variance (divides by n) |
| `standard_deviation(data)`, `sample_standard_deviation(data)`, `population_standard_deviation(data)` | The square roots of those |
| `standard_error(data)` | The standard error of the mean |
| `quantile(data, p)`, `percentile(data, percent)` | The value below which the fraction `p` (0 to 1), or `percent` (0 to 100), of the data lies |
| `quartiles(data)` | A `Quartiles<T>` with `q1`, `median` and `q3`, and `interquartile_range()` |
| `five_number_summary(data)` | A `FiveNumberSummary<T>` with `minimum`, `q1`, `median`, `q3` and `maximum`, and `range()` and `interquartile_range()` |
| `interquartile_range(data)` | `q3 - q1` |
| `outliers(data)`, `outliers(data, fence)` | The values more than `fence` (1.5 if left out) interquartile ranges outside the quartiles |
| `skewness(data)`, `kurtosis(data)`, `excess_kurtosis(data)`, `pearson_kurtosis(data)` | Shape. `kurtosis` and `pearson_kurtosis` are the Pearson kurtosis (3 for a normal distribution); `excess_kurtosis` is that minus 3, so 0 for a normal distribution. Each takes a second argument, `false`, for the population form |
| `geometric_mean(data)`, `harmonic_mean(data)`, `root_mean_square(data)` | The other means |
| `weighted_mean(data, weights)` | The mean with each value counted by its weight |
| `mean_absolute_deviation(data)`, `median_absolute_deviation(data)` | The average distance from the mean, and the median distance from the median |
| `coefficient_of_variation(data)` | The standard deviation divided by the mean |
| `sum_of_squares(data)` | The sum of the squares of the values |
| `covariance(x, y)`, `correlation(x, y)` | The sample covariance (add `false` for the population form) and Pearson's correlation |
| `z_score(x, mean, sd)`, `z_scores(data)` | One standardized value, or every value of the data standardized |
| `linear_regression(x, y)` | A `LinearRegression<T>`: `slope`, `intercept`, `r`, `r_squared`, `residual_standard_error`, `slope_standard_error`, `intercept_standard_error` and `size`, with `predict(x)` and `residual(x, y)` |

A function that needs more data than it was given, such as `variance` of one value, throws a `std::errors::statistics_error` that says how many values it needs.

## Distributions

Each distribution is a class template over the float type: `Normal<float>`, `Binomial<short float>` and so on.

| Continuous | Made with |
|---|---|
| `Normal<T>` | `()` for the standard normal, or `(mean, standard_deviation)` |
| `StudentT<T>` | `(degrees_of_freedom)` |
| `ChiSquared<T>` | `(degrees_of_freedom)` |
| `FisherF<T>` | `(numerator_df, denominator_df)` |
| `Exponential<T>` | `(rate)` |
| `Uniform<T>` | `()` for 0 to 1, or `(low, high)` |
| `Gamma<T>` | `(shape, scale)` |
| `Beta<T>` | `(alpha, beta)` |
| `NoncentralT<T>` | `(degrees_of_freedom, noncentrality)` |

| Discrete | Made with |
|---|---|
| `Binomial<T>` | `(trials, probability)` |
| `Geometric<T>` | `(probability)` |
| `Poisson<T>` | `(rate)` |
| `Hypergeometric<T>` | `(population, successes, draws)` |
| `NegativeBinomial<T>` | `(successes, probability)` |

Every distribution has `mean()`, `variance()`, `standard_deviation()`, `median()`, `quantile(p)` (the value with probability `p` below it), `upper_quantile(p)` (the value with probability `p` above it) and `is_valid()`.

Continuous distributions also have `pdf(x)`, `log_pdf(x)`, `cdf(x)` (the probability of a value at most `x`), `survival(x)` (the probability of a value above `x`), `below(x)` and `above(x)` (the same two), `between(low, high)`, `outside(low, high)` and `inverse_cdf(p)`. `Normal` adds `z_score(x)` and `value_at(z)`.

Discrete distributions take whole numbers instead: `pmf(k)`, `log_pmf(k)`, `cdf(k)`, `survival(k)`, `between(low, high)` and `outside(low, high)`, and the readable forms `exactly(k)`, `at_most(k)`, `less_than(k)`, `at_least(k)` and `greater_than(k)`.

```walnut
import module.io
import module.statistics

function main() -> int {
    std::statistics::Binomial<float>: coin(10, 0.5);
    std::io::println(coin.exactly(5), " ", coin.at_most(5), " ", coin.mean());
    return 0;
} end function main
```

This prints `0.24609375 0.623046875 5`.

## Samples and proportions

A `Sample<T>` holds what the tests need to know about one sample. Made from data, it keeps exact sums, so it is as precise as passing the data itself.

| Written | Gives |
|---|---|
| `sample_of(data)`, `Sample<T>::of(data)` | A sample from a list of values |
| `sample_summary(mean, sd, size)`, `Sample<T>::from_summary(mean, sd, size)` | A sample known only by its summary numbers |
| `differences_of(before, after)`, `Sample<T>::differences(before, after)` | The paired differences, for paired procedures |
| `s.with_population(n)` | The same sample, drawn from a population of `n`; the tests then check the 10% condition |

A `Sample` has `size()`, `mean()`, `standard_deviation()`, `standard_error()`, `degrees_of_freedom()`, `population()` and `has_population()`.

A `Proportion` is a count of successes: `Proportion(successes, size)`, or `Proportion(successes, size, population)`. It has `failures()`, `value()` and `with_population(n)`.

## Tests

Each test gives a `TestResult<T>`:

| Field or method | Holds |
|---|---|
| `name` | The test's name, such as `"Two-sample t-test for means"` |
| `statistic`, `p_value`, `degrees_of_freedom` | The results (`degrees_of_freedom` is NaN for z tests) |
| `estimate`, `null_value`, `standard_error` | The observed value, the hypothesized one, and the standard error |
| `tail` | The `Tail` that was tested |
| `conditions` | A `Vector<Condition>`; each `Condition` has `name`, `met` and `detail` |
| `reject(alpha)`, `fail_to_reject(alpha)` | Whether `p_value < alpha` |
| `conditions_met()` | Whether every condition holds |
| `to_string()` | A one-line summary |

| Test | Arguments |
|---|---|
| `one_mean_t_test` | `(data or sample, null_mean, tail)` |
| `one_mean_z_test` | `(data or sample, sigma, null_mean, tail)` |
| `two_mean_t_test` | `(a, b, null_difference = 0, tail, variances)` |
| `two_mean_z_test` | `(a, sigma_a, b, sigma_b, null_difference = 0, tail)` |
| `paired_t_test` | `(before, after, null_difference = 0, tail)`, or `(differences, null_difference, tail)` with a `Sample` |
| `one_proportion_z_test` | `(proportion, null_proportion, tail)` |
| `two_proportion_z_test` | `(a, b, tail)`, with two `Proportion`s |
| `chi_squared_goodness_of_fit_test` | `(observed, expected, kind)`. `kind` is `Expected::infer` (the default: proportions when the expected values add up to 1), `Expected::counts` or `Expected::proportions` |
| `chi_squared_independence_test`, `chi_squared_homogeneity_test` | `(table)`, a `Vector<Vector<T>>` of counts |
| `slope_t_test` | `(x, y, null_slope = 0, tail)` |

`tail` can always be left out, for a two-sided test. The proportion tests use `float` unless you name the type: `one_proportion_z_test<short float>(p, 0.5)`.

```walnut
import module.io
import module.statistics

using std::collections::Vector;
using std::statistics::Variances;
using std::statistics::Tail;

function main() -> int {
    Vector<float>: before(1.0, 3.0, 4.0, 4.0, 6.0, 5.0, 8.0, 7.0);
    Vector<float>: after(2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0);
    auto: welch = std::statistics::two_mean_t_test(before, after);
    auto: pooled = std::statistics::two_mean_t_test(before, after, 0.0, Tail::two, Variances::equal);
    auto: paired = std::statistics::paired_t_test(before, after);
    std::io::println(welch.name, " | ", pooled.name, " | ", paired.name);
    auto: p = std::statistics::one_proportion_z_test(std::statistics::Proportion(45, 100), 0.5);
    std::io::println(p.p_value < 0.32, " ", p.conditions_met());
    return 0;
} end function main
```

This prints `Two-sample t-test for means (Welch) | Two-sample pooled t-test for means | Paired t-test`, then `1 1`.

## Confidence intervals

Each interval gives a `ConfidenceInterval<T>` with `name`, `estimate`, `critical_value`, `standard_error`, `margin_of_error`, `lower`, `upper`, `confidence`, `degrees_of_freedom` and `conditions`, and the methods `contains(value)`, `width()`, `conditions_met()` and `to_string()`.

| Interval | Arguments |
|---|---|
| `one_mean_t_interval` | `(data or sample, confidence)` |
| `one_mean_z_interval` | `(data or sample, sigma, confidence)` |
| `two_mean_t_interval` | `(a, b, confidence, variances)` |
| `two_mean_z_interval` | `(a, sigma_a, b, sigma_b, confidence)` |
| `paired_t_interval` | `(before, after, confidence)`, or `(differences, confidence)` |
| `one_proportion_z_interval` | `(proportion, confidence)` |
| `two_proportion_z_interval` | `(a, b, confidence)` |
| `variance_interval` | `(data or sample, confidence)` |
| `slope_t_interval` | `(x, y, confidence)` |

`confidence` is a fraction, such as `0.95`.

```walnut
import module.io
import module.statistics

function main() -> int {
    auto: ci = std::statistics::one_mean_t_interval(std::statistics::sample_summary(5.0, 2.0, 30), 0.95);
    std::io::println(ci.lower > 4.25, " ", ci.upper < 5.75, " ", ci.contains(5.0));
    return 0;
} end function main
```

This prints `1 1 1`.

## Critical values, power and sample size

| Function | Gives |
|---|---|
| `critical_z(alpha, tail)`, `critical_t(alpha, df, tail)` | The z or t value that cuts off `alpha` |
| `critical_chi_squared(alpha, df)`, `critical_f(alpha, d1, d2)` | The upper-tail critical values |
| `z_star(confidence)`, `t_star(confidence, df)` | The critical values for an interval |
| `z_statistic(estimate, null_value, standard_error)`, `t_statistic(data or sample, null_mean)` | The test statistics on their own |
| `welch_degrees_of_freedom(a, b)` | The Welch–Satterthwaite degrees of freedom |
| `one_mean_z_test_power(null_mean, true_mean, sigma, size, alpha, tail)` | The power of the test |
| `one_mean_t_test_power(null_mean, true_mean, sd, size, alpha, tail)`, `paired_t_test_power(...)` | The same for t tests |
| `two_mean_z_test_power(null_difference, true_difference, sigma_a, size_a, sigma_b, size_b, alpha, tail)` | |
| `two_mean_t_test_power(null_difference, true_difference, sd_a, size_a, sd_b, size_b, alpha, tail, variances)` | |
| `one_proportion_z_test_power(null_p, true_p, size, alpha, tail)`, `two_proportion_z_test_power(p_a, p_b, size_a, size_b, alpha, tail)` | |
| `sample_size_for_mean(margin, sigma, confidence)` | The smallest sample with that margin of error |
| `sample_size_for_proportion(margin, confidence, p_guess = 0.5)` | The same for a proportion |

## Probability helpers

`probability_of_all(probabilities)` and `probability_of_any(probabilities)` combine independent events. `probability_of_union(a, b, both)`, `conditional_probability(both, given)`, `bayes(likelihood, prior, evidence)` and `complement(p)` are the textbook rules.

## Reference

Every public name in `statistics`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::statistics_error` (class)

Thrown for data that's too small or empty, mismatched lengths, a probability outside 0 to 1, or parameters that don't make a distribution.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `statistics_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::statistics`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `Real<T>` (concept) | | `bool` | True for the built-in float types |
| `sum<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sum |
| `mean<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The arithmetic mean |
| `average<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The same as `mean` |
| `median<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The middle value, or the mean of the two middle values |
| `mode<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The most common value |
| `minimum<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The smallest value |
| `maximum<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The largest value |
| `range<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The largest minus the smallest |
| `variance<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sample variance, dividing by n − 1 |
| `sample_variance<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sample variance, dividing by n − 1 |
| `population_variance<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The population variance, dividing by n |
| `standard_deviation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sample standard deviation |
| `sample_standard_deviation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sample standard deviation |
| `population_standard_deviation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The population standard deviation |
| `standard_error<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The standard error of the mean |
| `interquartile_range<T>` | `(const std::collections::Vector<T>&: data)` | `T` | `q3 - q1` |
| `geometric_mean<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The nth root of the product |
| `harmonic_mean<T>` | `(const std::collections::Vector<T>&: data)` | `T` | n over the sum of the reciprocals |
| `mean_absolute_deviation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The average distance from the mean |
| `median_absolute_deviation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The median distance from the median |
| `coefficient_of_variation<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The standard deviation divided by the mean |
| `sum_of_squares<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The sum of the squares of the values |
| `root_mean_square<T>` | `(const std::collections::Vector<T>&: data)` | `T` | The square root of the mean of the squares |
| `modes<T>` | `(const std::collections::Vector<T>&: data)` | `std::collections::Vector<T>` | Every most-common value |
| `quantile<T>` | `(const std::collections::Vector<T>&: data, const T&: p)` | `T` | The value below which the fraction `p` (0 to 1) of the data lies |
| `percentile<T>` | `(const std::collections::Vector<T>&: data, const T&: percent)` | `T` | The value below which `percent` (0 to 100) of the data lies |
| `quartiles<T>` | `(const std::collections::Vector<T>&: data)` | `Quartiles<T>` | The first quartile, median and third quartile |
| `five_number_summary<T>` | `(const std::collections::Vector<T>&: data)` | `FiveNumberSummary<T>` | The minimum, quartiles, median and maximum |
| `outliers<T>` | `(const std::collections::Vector<T>&: data, const T&: fence = static_cast<T>(1.5))` | `std::collections::Vector<T>` | The values more than `fence` interquartile ranges outside the quartiles |
| `skewness<T>` | `(const std::collections::Vector<T>&: data, bool: sample = true)` | `T` | How lopsided the data is; sample-adjusted unless `sample` is false |
| `kurtosis<T>` | `(const std::collections::Vector<T>&: data, bool: sample = true)` | `T` | The Pearson kurtosis, 3 for a normal distribution |
| `excess_kurtosis<T>` | `(const std::collections::Vector<T>&: data, bool: sample = true)` | `T` | The kurtosis minus 3, so 0 for a normal distribution |
| `pearson_kurtosis<T>` | `(const std::collections::Vector<T>&: data, bool: sample = true)` | `T` | The same as `kurtosis` |
| `covariance<T>` | `(const std::collections::Vector<T>&: x, const std::collections::Vector<T>&: y, bool: sample = true)` | `T` | The sample covariance, or the population form with `false` |
| `correlation<T>` | `(const std::collections::Vector<T>&: x, const std::collections::Vector<T>&: y)` | `T` | Pearson's correlation coefficient, −1 to 1 |
| `z_score<T>` | `(const T&: x, const T&: mean, const T&: standard_deviation)` | `T` | How many standard deviations `x` is from the mean |
| `z_scores<T>` | `(const std::collections::Vector<T>&: data, bool: sample = true)` | `std::collections::Vector<T>` | Every value standardized |
| `weighted_mean<T>` | `(const std::collections::Vector<T>&: data, const std::collections::Vector<T>&: weights)` | `T` | The mean with each value counted by its weight |
| `linear_regression<T>` | `(const std::collections::Vector<T>&: x, const std::collections::Vector<T>&: y)` | `LinearRegression<T>` | The least-squares line through the points, with its fit statistics |
| `sample_of<T>` | `(const std::collections::Vector<T>&: data)` | `Sample<T>` | A `Sample` from a list of values |
| `sample_summary<T>` | `(const T&: mean, const T&: standard_deviation, unsigned long int: size)` | `Sample<T>` | A `Sample` known only by its mean, standard deviation and size |
| `differences_of<T>` | `(const std::collections::Vector<T>&: before, const std::collections::Vector<T>&: after)` | `Sample<T>` | The paired differences `after - before`, as a `Sample` |
| `one_mean_t_test<T>` | `(const Sample<T>&: sample, const T&: null_mean, Tail: tail = Tail::two)`<br>`(const std::collections::Vector<T>&: data, const T&: null_mean, Tail: tail = Tail::two)` | `TestResult<T>` | A one-sample t-test of the mean against `null_mean` |
| `one_mean_z_test<T>` | `(const Sample<T>&: sample, const T&: sigma, const T&: null_mean, Tail: tail = Tail::two)`<br>`(const std::collections::Vector<T>&: data, const T&: sigma, const T&: null_mean, Tail: tail = Tail::two)` | `TestResult<T>` | A one-sample z-test of the mean, with the population's `sigma` known |
| `two_mean_t_test<T>` | `(const Sample<T>&: a, const Sample<T>&: b, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two, Variances: variances = Variances::unequal)`<br>`(const std::collections::Vector<T>&: a, const std::collections::Vector<T>&: b, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two, Variances: variances = Variances::unequal)` | `TestResult<T>` | A two-sample t-test of the difference in means, Welch's by default |
| `two_mean_z_test<T>` | `(const Sample<T>&: a, const T&: sigma_a, const Sample<T>&: b, const T&: sigma_b, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two)`<br>`(const std::collections::Vector<T>&: a, const T&: sigma_a, const std::collections::Vector<T>&: b, const T&: sigma_b, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two)` | `TestResult<T>` | A two-sample z-test with both `sigma`s known |
| `paired_t_test<T>` | `(const Sample<T>&: differences, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two)`<br>`(const std::collections::Vector<T>&: before, const std::collections::Vector<T>&: after, const T&: null_difference = static_cast<T>(0), Tail: tail = Tail::two)` | `TestResult<T>` | A paired t-test on before and after values, or on their differences |
| `one_proportion_z_test<T>` | `(const Proportion&: p, const T&: null_proportion, Tail: tail = Tail::two)` | `TestResult<T>` | A z-test of one proportion against `null_proportion` |
| `two_proportion_z_test<T>` | `(const Proportion&: a, const Proportion&: b, Tail: tail = Tail::two)` | `TestResult<T>` | A z-test of the difference between two proportions |
| `chi_squared_goodness_of_fit_test<T>` | `(const std::collections::Vector<T>&: observed, const std::collections::Vector<T>&: expected, Expected: kind = Expected::infer)` | `TestResult<T>` | A test of whether observed counts fit expected counts or proportions |
| `chi_squared_independence_test<T>` | `(const std::collections::Vector<std::collections::Vector<T>>&: table)` | `TestResult<T>` | A test of whether the rows and columns of a table of counts are independent |
| `chi_squared_homogeneity_test<T>` | `(const std::collections::Vector<std::collections::Vector<T>>&: table)` | `TestResult<T>` | A test of whether the rows of a table of counts come from the same distribution |
| `slope_t_test<T>` | `(const std::collections::Vector<T>&: x, const std::collections::Vector<T>&: y, const T&: null_slope = static_cast<T>(0), Tail: tail = Tail::two)` | `TestResult<T>` | A t-test of a regression line's slope against `null_slope` |
| `one_mean_t_interval<T>` | `(const Sample<T>&: sample, const T&: confidence)`<br>`(const std::collections::Vector<T>&: data, const T&: confidence)` | `ConfidenceInterval<T>` | A t confidence interval for a mean |
| `one_mean_z_interval<T>` | `(const Sample<T>&: sample, const T&: sigma, const T&: confidence)`<br>`(const std::collections::Vector<T>&: data, const T&: sigma, const T&: confidence)` | `ConfidenceInterval<T>` | A z confidence interval for a mean, with `sigma` known |
| `two_mean_t_interval<T>` | `(const Sample<T>&: a, const Sample<T>&: b, const T&: confidence, Variances: variances = Variances::unequal)`<br>`(const std::collections::Vector<T>&: a, const std::collections::Vector<T>&: b, const T&: confidence, Variances: variances = Variances::unequal)` | `ConfidenceInterval<T>` | A t confidence interval for the difference of two means |
| `two_mean_z_interval<T>` | `(const Sample<T>&: a, const T&: sigma_a, const Sample<T>&: b, const T&: sigma_b, const T&: confidence)`<br>`(const std::collections::Vector<T>&: a, const T&: sigma_a, const std::collections::Vector<T>&: b, const T&: sigma_b, const T&: confidence)` | `ConfidenceInterval<T>` | A z confidence interval for the difference of two means |
| `paired_t_interval<T>` | `(const Sample<T>&: differences, const T&: confidence)`<br>`(const std::collections::Vector<T>&: before, const std::collections::Vector<T>&: after, const T&: confidence)` | `ConfidenceInterval<T>` | A t confidence interval for the mean of paired differences |
| `variance_interval<T>` | `(const Sample<T>&: sample, const T&: confidence)`<br>`(const std::collections::Vector<T>&: data, const T&: confidence)` | `ConfidenceInterval<T>` | A chi-squared confidence interval for the variance |
| `slope_t_interval<T>` | `(const std::collections::Vector<T>&: x, const std::collections::Vector<T>&: y, const T&: confidence)` | `ConfidenceInterval<T>` | A t confidence interval for a regression line's slope |
| `one_proportion_z_interval<T>` | `(const Proportion&: p, const T&: confidence)` | `ConfidenceInterval<T>` | A z confidence interval for a proportion |
| `two_proportion_z_interval<T>` | `(const Proportion&: a, const Proportion&: b, const T&: confidence)` | `ConfidenceInterval<T>` | A z confidence interval for the difference of two proportions |
| `critical_z<T>` | `(const T&: alpha, Tail: tail = Tail::two)` | `T` | The z value that cuts off `alpha` |
| `critical_t<T>` | `(const T&: alpha, const T&: degrees_of_freedom, Tail: tail = Tail::two)` | `T` | The t value that cuts off `alpha` |
| `critical_chi_squared<T>` | `(const T&: alpha, const T&: degrees_of_freedom)` | `T` | The upper-tail chi-squared critical value |
| `critical_f<T>` | `(const T&: alpha, const T&: numerator_df, const T&: denominator_df)` | `T` | The upper-tail F critical value |
| `z_star<T>` | `(const T&: confidence)` | `T` | The z critical value for a confidence level |
| `t_star<T>` | `(const T&: confidence, const T&: degrees_of_freedom)` | `T` | The t critical value for a confidence level |
| `z_statistic<T>` | `(const T&: estimate, const T&: null_value, const T&: standard_error)` | `T` | `(estimate - null_value) / standard_error` |
| `t_statistic<T>` | `(const Sample<T>&: sample, const T&: null_mean)`<br>`(const std::collections::Vector<T>&: data, const T&: null_mean)` | `T` | The one-sample t statistic |
| `welch_degrees_of_freedom<T>` | `(const Sample<T>&: a, const Sample<T>&: b)`<br>`(const std::collections::Vector<T>&: a, const std::collections::Vector<T>&: b)` | `T` | The Welch–Satterthwaite degrees of freedom |
| `one_mean_z_test_power<T>` | `(const T&: null_mean, const T&: true_mean, const T&: sigma, unsigned long int: size, const T&: alpha, Tail: tail = Tail::two)` | `T` | The chance a one-mean z-test rejects when the true mean is `true_mean` |
| `one_mean_t_test_power<T>` | `(const T&: null_mean, const T&: true_mean, const T&: standard_deviation, unsigned long int: size, const T&: alpha, Tail: tail = Tail::two)` | `T` | The power of a one-mean t-test |
| `paired_t_test_power<T>` | `(const T&: null_difference, const T&: true_difference, const T&: standard_deviation, unsigned long int: size, const T&: alpha, Tail: tail = Tail::two)` | `T` | The power of a paired t-test |
| `two_mean_z_test_power<T>` | `(const T&: null_difference, const T&: true_difference, const T&: sigma_a, unsigned long int: size_a, const T&: sigma_b, unsigned long int: size_b, const T&: alpha, Tail: tail = Tail::two)` | `T` | The power of a two-mean z-test |
| `two_mean_t_test_power<T>` | `(const T&: null_difference, const T&: true_difference, const T&: sd_a, unsigned long int: size_a, const T&: sd_b, unsigned long int: size_b, const T&: alpha, Tail: tail = Tail::two, Variances: variances = Variances::unequal)` | `T` | The power of a two-mean t-test |
| `one_proportion_z_test_power<T>` | `(const T&: null_proportion, const T&: true_proportion, unsigned long int: size, const T&: alpha, Tail: tail = Tail::two)` | `T` | The power of a one-proportion z-test |
| `two_proportion_z_test_power<T>` | `(const T&: p_a, const T&: p_b, unsigned long int: size_a, unsigned long int: size_b, const T&: alpha, Tail: tail = Tail::two)` | `T` | The power of a two-proportion z-test |
| `sample_size_for_mean<T>` | `(const T&: margin, const T&: sigma, const T&: confidence)` | `unsigned long int` | The smallest sample that gives that margin of error for a mean |
| `sample_size_for_proportion<T>` | `(const T&: margin, const T&: confidence, const T&: p_guess = static_cast<T>(0.5))` | `unsigned long int` | The smallest sample that gives that margin of error for a proportion |
| `probability_of_all<T>` | `(const std::collections::Vector<T>&: probabilities)` | `T` | The chance every one of several independent events happens |
| `probability_of_any<T>` | `(const std::collections::Vector<T>&: probabilities)` | `T` | The chance at least one of them happens |
| `probability_of_union<T>` | `(const T&: a, const T&: b, const T&: both)` | `T` | P(A or B), from P(A), P(B) and P(A and B) |
| `conditional_probability<T>` | `(const T&: both, const T&: given)` | `T` | P(A given B), from P(A and B) and P(B) |
| `bayes<T>` | `(const T&: likelihood, const T&: prior, const T&: evidence)` | `T` | P(A given B) by Bayes' theorem |
| `complement<T>` | `(const T&: p)` | `T` | 1 − `p` |

#### `Tail` (enum)

Which side a test looks at: `lower`, `upper` or `two` (both) Values: `lower`, `upper`, `two`.

#### `Variances` (enum)

Whether a two-sample test pools the variances (`equal`) or uses Welch's method (`unequal`, the default) Values: `unequal`, `equal`.

#### `Expected` (enum)

How a goodness-of-fit test reads its expected values: `infer`, `counts` or `proportions` Values: `infer`, `counts`, `proportions`.

### `std::statistics::Sample<T>` (class)

Summary numbers of a sample, made from data or from its mean, standard deviation and size.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `of` (static) | `(const std::collections::Vector<T>&: data)` | `Sample` | A sample from a list of values |
| `from_summary` (static) | `(const T&: mean, const T&: standard_deviation, unsigned long int: size)` | `Sample` | A sample from its mean, standard deviation and size |
| `differences` (static) | `(const std::collections::Vector<T>&: before, const std::collections::Vector<T>&: after)` | `Sample` | The paired differences `after - before` |
| `with_population` | `(unsigned long int: population)` | `Sample` | The same sample, drawn from a population of that size, so tests check the 10% condition |
| `size` | `()` | `unsigned long int` | How many values |
| `population` | `()` | `unsigned long int` | The population size, if one was given |
| `degrees_of_freedom` | `()` | `unsigned long int` | `size() - 1` |
| `has_population` | `()` | `bool` | Whether a population size was given |
| `mean` | `()` | `T` | The sample mean |
| `standard_deviation` | `()` | `T` | The sample standard deviation |
| `standard_error` | `()` | `T` | The standard error of the mean |

### `std::statistics::Normal<T>` (class)

The normal distribution, standard by default.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Normal(...)` | `()`<br>`(const T&: mean, const T&: standard_deviation)` | — | The standard normal, or one with that mean and standard deviation |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pdf` | `(const T&: x)` | `T` | The density at `x` |
| `log_pdf` | `(const T&: x)` | `T` | The log of the density at `x` |
| `cdf` | `(const T&: x)` | `T` | P(X ≤ x) |
| `survival` | `(const T&: x)` | `T` | P(X > x) |
| `between` | `(const T&: low, const T&: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(const T&: low, const T&: high)` | `T` | P(X < low or X > high) |
| `below` | `(const T&: x)` | `T` | P(X < x) |
| `above` | `(const T&: x)` | `T` | P(X > x) |
| `inverse_cdf` | `(const T&: p)` | `T` | The same as `quantile` |
| `z_score` | `(const T&: x)` | `T` | How many standard deviations `x` is from the mean |
| `value_at` | `(const T&: z)` | `T` | The value `z` standard deviations from the mean |

### `std::statistics`: 8 types with the same members

Continuous distributions, each a template on a float type `T`.

| Type | Made with | What it is |
|---|---|---|
| `StudentT<T>` | `(const T&: degrees_of_freedom)` | Student's t distribution |
| `ChiSquared<T>` | `(const T&: degrees_of_freedom)` | The chi-squared distribution |
| `FisherF<T>` | `(const T&: numerator_df, const T&: denominator_df)` | The F distribution |
| `Exponential<T>` | `(const T&: rate)` | The time between events at a constant `rate` |
| `Uniform<T>` | `()`<br>`(const T&: low, const T&: high)` | Every value from `low` to `high` equally likely, 0 to 1 by default |
| `Gamma<T>` | `(const T&: shape, const T&: scale)` | The gamma distribution with a shape and scale |
| `Beta<T>` | `(const T&: alpha, const T&: beta)` | The beta distribution on 0 to 1 |
| `NoncentralT<T>` | `(const T&: degrees_of_freedom, const T&: noncentrality)` | The noncentral t distribution, for the power of t-tests |

Each of them has:

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pdf` | `(const T&: x)` | `T` | The density at `x` |
| `log_pdf` | `(const T&: x)` | `T` | The log of the density at `x` |
| `cdf` | `(const T&: x)` | `T` | P(X ≤ x) |
| `survival` | `(const T&: x)` | `T` | P(X > x) |
| `between` | `(const T&: low, const T&: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(const T&: low, const T&: high)` | `T` | P(X < low or X > high) |
| `below` | `(const T&: x)` | `T` | P(X < x) |
| `above` | `(const T&: x)` | `T` | P(X > x) |
| `inverse_cdf` | `(const T&: p)` | `T` | The same as `quantile` |

### `std::statistics::Binomial<T>` (class)

The number of successes in `trials` independent tries.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Binomial(...)` | `(unsigned long int: trials, const T&: probability)` | — | `trials` tries each succeeding with `probability` |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pmf` | `(unsigned long int: k)` | `T` | P(X = k) |
| `log_pmf` | `(unsigned long int: k)` | `T` | The log of P(X = k) |
| `cdf` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `survival` | `(unsigned long int: k)` | `T` | P(X > k) |
| `between` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(X < low or X > high) |
| `exactly` | `(unsigned long int: k)` | `T` | P(X = k) |
| `at_most` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `less_than` | `(unsigned long int: k)` | `T` | P(X < k) |
| `at_least` | `(unsigned long int: k)` | `T` | P(X ≥ k) |
| `greater_than` | `(unsigned long int: k)` | `T` | P(X > k) |

### `std::statistics::Geometric<T>` (class)

The number of failures before the first success.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Geometric(...)` | `(const T&: probability)` | — | Each try succeeding with `probability` |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pmf` | `(unsigned long int: k)` | `T` | P(X = k) |
| `log_pmf` | `(unsigned long int: k)` | `T` | The log of P(X = k) |
| `cdf` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `survival` | `(unsigned long int: k)` | `T` | P(X > k) |
| `between` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(X < low or X > high) |
| `exactly` | `(unsigned long int: k)` | `T` | P(X = k) |
| `at_most` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `less_than` | `(unsigned long int: k)` | `T` | P(X < k) |
| `at_least` | `(unsigned long int: k)` | `T` | P(X ≥ k) |
| `greater_than` | `(unsigned long int: k)` | `T` | P(X > k) |

### `std::statistics::Poisson<T>` (class)

The number of events in an interval at an average `rate`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Poisson(...)` | `(const T&: rate)` | — | An average of `rate` events |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pmf` | `(unsigned long int: k)` | `T` | P(X = k) |
| `log_pmf` | `(unsigned long int: k)` | `T` | The log of P(X = k) |
| `cdf` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `survival` | `(unsigned long int: k)` | `T` | P(X > k) |
| `between` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(X < low or X > high) |
| `exactly` | `(unsigned long int: k)` | `T` | P(X = k) |
| `at_most` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `less_than` | `(unsigned long int: k)` | `T` | P(X < k) |
| `at_least` | `(unsigned long int: k)` | `T` | P(X ≥ k) |
| `greater_than` | `(unsigned long int: k)` | `T` | P(X > k) |

### `std::statistics::Hypergeometric<T>` (class)

The number of successes in `draws` draws without replacement.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Hypergeometric(...)` | `(unsigned long int: population, unsigned long int: successes, unsigned long int: draws)` | — | `draws` draws from a `population` holding `successes` successes |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pmf` | `(unsigned long int: k)` | `T` | P(X = k) |
| `log_pmf` | `(unsigned long int: k)` | `T` | The log of P(X = k) |
| `cdf` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `survival` | `(unsigned long int: k)` | `T` | P(X > k) |
| `between` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(X < low or X > high) |
| `exactly` | `(unsigned long int: k)` | `T` | P(X = k) |
| `at_most` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `less_than` | `(unsigned long int: k)` | `T` | P(X < k) |
| `at_least` | `(unsigned long int: k)` | `T` | P(X ≥ k) |
| `greater_than` | `(unsigned long int: k)` | `T` | P(X > k) |

### `std::statistics::NegativeBinomial<T>` (class)

The number of failures before `successes` successes.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `NegativeBinomial(...)` | `(const T&: successes, const T&: probability)` | — | Stopping after `successes` successes, each try succeeding with `probability` |
| `mean` | `()` | `T` | The distribution's mean |
| `variance` | `()` | `T` | The variance |
| `standard_deviation` | `()` | `T` | The standard deviation |
| `median` | `()` | `T` | The median |
| `quantile` | `(const T&: p)` | `T` | The value with probability `p` below it |
| `upper_quantile` | `(const T&: p)` | `T` | The value with probability `p` above it |
| `is_valid` | `()` | `bool` | Whether the parameters make a real distribution |
| `pmf` | `(unsigned long int: k)` | `T` | P(X = k) |
| `log_pmf` | `(unsigned long int: k)` | `T` | The log of P(X = k) |
| `cdf` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `survival` | `(unsigned long int: k)` | `T` | P(X > k) |
| `between` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(low ≤ X ≤ high) |
| `outside` | `(unsigned long int: low, unsigned long int: high)` | `T` | P(X < low or X > high) |
| `exactly` | `(unsigned long int: k)` | `T` | P(X = k) |
| `at_most` | `(unsigned long int: k)` | `T` | P(X ≤ k) |
| `less_than` | `(unsigned long int: k)` | `T` | P(X < k) |
| `at_least` | `(unsigned long int: k)` | `T` | P(X ≥ k) |
| `greater_than` | `(unsigned long int: k)` | `T` | P(X > k) |

### `std::statistics::Condition` (struct)

One condition a test or interval relies on, such as a large enough sample.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | What the condition is |
| `met` (field) | | `bool` | Whether it holds |
| `detail` (field) | | `string` | The numbers behind it |

### `std::statistics::Quartiles<T>` (struct)

The first quartile, median and third quartile.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `q1` (field) | | `T` | The first quartile |
| `median` (field) | | `T` | The median |
| `q3` (field) | | `T` | The third quartile |
| `interquartile_range` | `()` | `T` | `q3 - q1` |

### `std::statistics::FiveNumberSummary<T>` (struct)

The minimum, first quartile, median, third quartile and maximum.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `minimum` (field) | | `T` | The smallest value |
| `q1` (field) | | `T` | The first quartile |
| `median` (field) | | `T` | The median |
| `q3` (field) | | `T` | The third quartile |
| `maximum` (field) | | `T` | The largest value |
| `range` | `()` | `T` | `maximum - minimum` |
| `interquartile_range` | `()` | `T` | `q3 - q1` |

### `std::statistics::LinearRegression<T>` (struct)

A least-squares line with its fit statistics.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `slope` (field) | | `T` | The slope |
| `intercept` (field) | | `T` | Where the line crosses x = 0 |
| `r` (field) | | `T` | The correlation coefficient |
| `r_squared` (field) | | `T` | The share of the variation the line explains |
| `residual_standard_error` (field) | | `T` | The typical size of a residual |
| `slope_standard_error` (field) | | `T` | The standard error of the slope |
| `intercept_standard_error` (field) | | `T` | The standard error of the intercept |
| `size` (field) | | `unsigned long int` | How many points |
| `predict` | `(const T&: x)` | `T` | The line's value at `x` |
| `residual` | `(const T&: x, const T&: y)` | `T` | `y` minus the line's value at `x` |

### `std::statistics::TestResult<T>` (struct)

What a hypothesis test gives: the statistic, p-value and the conditions it relies on.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The test's name, such as `"Two-sample t-test for means"` |
| `statistic` (field) | | `T` | The test statistic |
| `p_value` (field) | | `T` | The p-value |
| `degrees_of_freedom` (field) | | `T` | The degrees of freedom, NaN for z-tests |
| `estimate` (field) | | `T` | The observed value |
| `null_value` (field) | | `T` | The hypothesized value |
| `standard_error` (field) | | `T` | The standard error |
| `tail` (field) | | `Tail` | Which side was tested |
| `conditions` (field) | | `std::collections::Vector<Condition>` | The conditions the test relies on |
| `reject` | `(const T&: alpha)` | `bool` | Whether `p_value < alpha` |
| `fail_to_reject` | `(const T&: alpha)` | `bool` | Whether `p_value >= alpha` |
| `conditions_met` | `()` | `bool` | Whether every condition holds |
| `to_string` | `()` | `string` | A one-line summary |

### `std::statistics::ConfidenceInterval<T>` (struct)

What a confidence interval gives: the bounds, margin of error and conditions.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The interval's name |
| `estimate` (field) | | `T` | The point estimate in the middle |
| `critical_value` (field) | | `T` | The z or t value used |
| `standard_error` (field) | | `T` | The standard error |
| `margin_of_error` (field) | | `T` | `critical_value * standard_error` |
| `lower` (field) | | `T` | The lower bound |
| `upper` (field) | | `T` | The upper bound |
| `confidence` (field) | | `T` | The confidence level, such as 0.95 |
| `degrees_of_freedom` (field) | | `T` | The degrees of freedom, NaN for z-intervals |
| `conditions` (field) | | `std::collections::Vector<Condition>` | The conditions the interval relies on |
| `contains` | `(const T&: value)` | `bool` | Whether `value` is between the bounds |
| `width` | `()` | `T` | `upper - lower` |
| `conditions_met` | `()` | `bool` | Whether every condition holds |
| `to_string` | `()` | `string` | A one-line summary |

### `std::statistics::Proportion` (struct)

A count of successes in a sample, optionally from a known population.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `successes` (field) | | `unsigned long int` | How many successes |
| `size` (field) | | `unsigned long int` | The sample size |
| `population` (field) | | `unsigned long int` | The population size, or 0 if not given |
| `Proportion(...)` | `()`<br>`(unsigned long int: success_count, unsigned long int: sample_size)`<br>`(unsigned long int: success_count, unsigned long int: sample_size, unsigned long int: population_size)` | — | An empty proportion, or `success_count` successes in `sample_size` |
| `with_population` | `(unsigned long int: population_size)` | `Proportion` | The same proportion, drawn from a population of that size |
| `failures` | `()` | `unsigned long int` | `size - successes` |
| `value<T>` | `()` | `T` | `successes / size` |
