# Architectural and Mathematical Documentation

## System Overview

This project implements an **Order-$N$ Markov language model** together with a graph-theoretic analysis of its learned state space.

The project consists of two independent components.

### C++: Training & Text Generation

- parses and normalizes a text corpus
- constructs an Order-$N$ Markov model
- stores transition frequencies in a sparse data structure
- caches the learned model on disk
- generates text using weighted random sampling

### Python: Graph Analysis

- reads the cached model
- constructs the corresponding directed state graph
- computes structural graph properties
- analyzes strongly connected components
- analyzes sink states
- computes branching factors and node centrality

---

## Mathematical Model

A first-order Markov chain satisfies the Markov property

$$
P(X_{t+1}\mid X_t,X_{t-1},\ldots,X_0)
=
P(X_{t+1}\mid X_t).
$$

Natural language depends on more than one previous word, so the state space is enlarged.

For an Order-$N$ model, one state is

$$
S_t=(W_{t-N+1},\ldots,W_t),
$$

where each $W_i$ denotes one token.

Instead of conditioning on a single word, the model estimates

$$
P(W_{t+1}\mid S_t)
=
P(W_{t+1}\mid W_{t-N+1},\ldots,W_t).
$$

After generating the next word, the history window shifts by one position,

$$
S_{t+1}
=
(W_{t-N+2},\ldots,W_t,W_{t+1}).
$$

The resulting process again satisfies the Markov property, now on the enlarged state space.

---

## Sparse Transition Representation

If the vocabulary contains $V$ unique words, the number of possible states is

$$
|\mathcal{S}|=V^N.
$$

A full transition matrix would therefore contain

$$
V^N \times V^N
$$

entries, which quickly becomes computationally infeasible.

Instead, the implementation stores **only observed transitions** using

```cpp
unordered_map<string,
    unordered_map<string,int>>
```

The outer map represents one history state

$$
S_t,
$$

while the inner map stores every observed successor together with its frequency

$$
c(S_t,w).
$$

Only transitions appearing in the corpus consume memory.

---

## Transition Probabilities

The model stores frequency counts

$$
c(S,w)
$$

instead of probabilities.

During generation they are normalized implicitly,

$$
P(w\mid S)
=
\frac{c(S,w)}
{\sum_v c(S,v)}.
$$

The next word is then drawn using weighted random sampling.

---

## Model Caching

Training requires scanning the entire corpus and tokenizing every word.

To avoid rebuilding the model every time, it is cached in the format

```text
State<TAB>NextWord<TAB>Count
```

Example:

```text
the cat    sat    17
the cat    slept  4
```

Future executions load this cached model directly.

---

## Graph Representation

The cached model naturally defines a directed graph

$$
G=(V,E).
$$

Each vertex corresponds to one Markov state.

Each directed edge represents one observed transition between consecutive states.

Example

```text
the black cat
```

followed by

```text
sat
```

produces the successor state

```text
black cat sat
```

by shifting the history window one position.

---

## Graph Analysis

### Strongly Connected Components

Strongly connected components are computed using NetworkX.

A component is called **closed** if none of its vertices has an outgoing edge leaving the component.

These correspond to closed communicating classes of the observed Markov graph.

---

### Sink States

Many sentence-final states have no outgoing edges because the corpus ends there.

Graph-theoretically these are sink nodes satisfying

$$
\deg_{\mathrm{out}}(v)=0.
$$

During generation the program performs a random restart whenever such a state is encountered.

---

### Average Branching Factor

The average branching factor is

$$
\frac{1}{|V|}
\sum_{v\in V}
\deg_{\mathrm{out}}(v).
$$

It measures the average number of possible continuations from one state.

Lower values indicate that many states admit only a few continuations.

---

### In-Degree Analysis

The in-degree of a node counts how many different predecessor states transition into it.

Nodes with high in-degree often correspond to frequently recurring linguistic contexts.

The analysis reports the five highest-ranked nodes.

---

## Computational Complexity

Let

- $T$ denote the number of tokens.
- $M$ denote the number of observed transitions.

Training:

$$
O(T)
$$

Memory:

$$
O(M)
$$

Model loading:

$$
O(M)
$$

Each generation step requires computing the total transition weight and sampling one successor.

Its running time is therefore proportional to the out-degree of the current state.

---

## Summary

This project combines

- an efficient sparse Order-$N$ Markov language model
- persistent model caching
- weighted probabilistic text generation
- graph-theoretic analysis of the learned state space

Rather than analyzing the language model only probabilistically, the Python component additionally studies the induced directed graph, providing insight into connectivity, branching behavior, terminal states, and frequently recurring linguistic contexts.
