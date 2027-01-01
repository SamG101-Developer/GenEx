export module genex;

// Core modules
export import genex.closure;
export import genex.concepts;
export import genex.hash;
export import genex.meta;
export import genex.pipe;
export import genex.span;
export import genex.subrange;
export import genex.to_container;

// Actions
export import genex.actions.clear;
export import genex.actions.concat;
export import genex.actions.drop;
export import genex.actions.drop_last;
export import genex.actions.drop_while;
export import genex.actions.erase;
export import genex.actions.fill;
export import genex.actions.filter;
export import genex.actions.insert;
export import genex.actions.partition;
export import genex.actions.pop_back;
export import genex.actions.pop_front;
export import genex.actions.push_back;
export import genex.actions.push_front;
export import genex.actions.remove;
export import genex.actions.remove_if;
export import genex.actions.replace;
export import genex.actions.replace_if;
export import genex.actions.reverse;
export import genex.actions.rotate;
export import genex.actions.shuffle;
export import genex.actions.slice;
export import genex.actions.sort;
export import genex.actions.take;
export import genex.actions.take_last;
export import genex.actions.take_while;
export import genex.actions.transform;
export import genex.actions.unique;

// Algorithms
export import genex.algorithms.adjacent_find;
export import genex.algorithms.all_of;
export import genex.algorithms.any_of;
export import genex.algorithms.binary_search;
export import genex.algorithms.contains;
export import genex.algorithms.contains_if;
export import genex.algorithms.count;
export import genex.algorithms.count_if;
export import genex.algorithms.ends_with;
export import genex.algorithms.equal_range;
export import genex.algorithms.equals;
export import genex.algorithms.find;
export import genex.algorithms.find_if;
export import genex.algorithms.find_if_not;
export import genex.algorithms.find_last;
export import genex.algorithms.find_last_if;
export import genex.algorithms.find_last_if_not;
export import genex.algorithms.fold_left;
export import genex.algorithms.fold_left_first;
export import genex.algorithms.fold_right;
export import genex.algorithms.fold_right_first;
export import genex.algorithms.for_each;
export import genex.algorithms.is_sorted;
export import genex.algorithms.lower_bound;
export import genex.algorithms.max_element;
export import genex.algorithms.min_element;
export import genex.algorithms.minmax_element;
export import genex.algorithms.mismatch;
export import genex.algorithms.none_of;
export import genex.algorithms.nth_element;
export import genex.algorithms.partial_sort;
export import genex.algorithms.partition;
export import genex.algorithms.position;
export import genex.algorithms.position_last;
export import genex.algorithms.reverse;
export import genex.algorithms.rotate;
export import genex.algorithms.search;
export import genex.algorithms.shuffle;
export import genex.algorithms.sort;
export import genex.algorithms.sorted;
export import genex.algorithms.stable_partition;
export import genex.algorithms.stable_sort;
export import genex.algorithms.starts_with;
export import genex.algorithms.upper_bound;

// Conditionals
export import genex.conditional.if_;

// Iterators
export import genex.iterators.access;
export import genex.iterators.advance;
export import genex.iterators.distance;
export import genex.iterators.iter_pair;
export import genex.iterators.iter_swap;
export import genex.iterators.next;
export import genex.iterators.prev;

// Operations
export import genex.operations.access;
export import genex.operations.cmp;
export import genex.operations.empty;
export import genex.operations.size;
export import genex.operations.tuple;

// Parallel
export import genex.parallel.for_each;
export import genex.parallel.params;

// Strings
export import genex.strings.cases;

// Views
export import genex.views.address_of;
export import genex.views.as_const;
export import genex.views.cartesian_product;
export import genex.views.cast_dynamic;
export import genex.views.cast_static;
export import genex.views.chunk;
export import genex.views.chunk_by;
export import genex.views.concat;
export import genex.views.cycle;
export import genex.views.divide;
export import genex.views.drop;
export import genex.views.drop_last;
export import genex.views.drop_while;
export import genex.views.duplicates;
export import genex.views.empty;
export import genex.views.enumerate;
export import genex.views.filter;
export import genex.views.filter_map;
export import genex.views.flat_map;
export import genex.views.generate;
export import genex.views.in;
export import genex.views.indirect;
export import genex.views.interleave;
export import genex.views.intersperse;
export import genex.views.iota;
export import genex.views.join;
export import genex.views.join_with;
export import genex.views.map;
export import genex.views.materialize;
export import genex.views.move;
export import genex.views.move_reverse;
export import genex.views.pairwise;
export import genex.views.ptr;
export import genex.views.remove;
export import genex.views.remove_if;
export import genex.views.repeat;
export import genex.views.replace;
export import genex.views.replace_if;
export import genex.views.reverse;
export import genex.views.scan;
export import genex.views.set_algorithms;
export import genex.views.single;
export import genex.views.slice;
export import genex.views.slide;
export import genex.views.split;
export import genex.views.stride;
export import genex.views.take;
export import genex.views.take_last;
export import genex.views.take_while;
export import genex.views.transform;
export import genex.views.tuple_nth;
export import genex.views.unique;
export import genex.views.view;
export import genex.views.zip;
export import genex.views.zip_with;
