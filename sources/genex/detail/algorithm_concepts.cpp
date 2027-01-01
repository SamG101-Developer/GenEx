export module genex.detail.algorithm_concepts;
import genex.concepts;
import genex.detail.predicate_iters;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  export template <typename I, typename S, typename Pred, typename Proj>
  concept quantifiable_iters =
    genex::detail::predicate_iters<I, S, Pred, Proj>;

  export template <typename Rng, typename Pred, typename Proj>
  concept quantifiable_range =
    input_range<Rng> and
    quantifiable_iters<iterator_t<Rng>, sentinel_t<Rng>, Pred, Proj>;

  export template <typename I, typename S, typename E, typename Proj>
  concept findable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_equivalence_relation<
      operations::eq, projected<I, Proj>, std::remove_cvref_t<E> const*>;

  export template <typename I, typename S, typename Pred, typename Proj>
  concept findable_if_iters =
    genex::detail::predicate_iters<I, S, Pred, Proj>;

  /// Two ranges whose elements can be compared to each other for equality.
  export template <
    typename I1, typename S1, typename I2, typename S2,
    typename Comp, typename Proj1, typename Proj2>
  concept matchable_iters =
    std::input_iterator<I1> and
    std::input_iterator<I2> and
    std::sentinel_for<S1, I1> and
    std::sentinel_for<S2, I2> and
    indirect_equivalence_relation<
      Comp, projected<I1, Proj1>, projected<I2, Proj2>>;

  export template <
    typename Rng1, typename Rng2, typename Comp, typename Proj1, typename Proj2>
  concept matchable_range =
    input_range<Rng1> and
    input_range<Rng2> and
    matchable_iters<
      iterator_t<Rng1>, sentinel_t<Rng1>, iterator_t<Rng2>, sentinel_t<Rng2>,
      Comp, Proj1, Proj2>;
}
