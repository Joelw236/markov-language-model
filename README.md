# Architectural and Mathematical Documentation

## 1. System Overview

This project implements an **Order-\(N\) Markov language model** together with a graph-theoretic analysis of its learned state space. It is divided into two independent components:

1. **Training & Text Generation Engine (C++)**
   - Parses and normalizes a text corpus.
   - Constructs an Order-\(N\) Markov model.
   - Stores transition frequencies in a sparse data structure.
   - Caches the learned model on disk to avoid rebuilding.
   - Generates text using weighted random sampling.

2. **Graph Analysis Engine (Python)**
   - Reads the cached model.
   - Constructs the corresponding directed state graph.
   - Computes structural graph properties such as strongly connected components, sink states, branching factor and node centrality.

---

# 2. Mathematical Model

A first-order Markov chain satisfies the Markov property

$$
P(X_{t+1}\mid X_t,X_{t-1},\dots,X_0)
=
P(X_{t+1}\mid X_t).
$$

Natural language depends on more than one previous word, therefore we extend the state space.

For an Order-\(N\) model, one state is defined as

$$
S_t
=
(W_{t-N+1},\dots,W_t),
$$

where each \(W_i\) denotes one token.

Instead of conditioning on a single word, the model estimates

$$
P(W_{t+1}\mid S_t)
=
P(W_{t+1}\mid W_{t-N+1},\dots,W_t).
$$

After sampling the next word, the history window advances by one position,

$$
S_{t+1}
=
(W_{t-N+2},\dots,W_t,W_{t+1}).
$$

Thus the process again satisfies the ordinary Markov property, but on an enlarged state space.

---

# 3. Sparse Transition Representation

If the vocabulary contains \(V\) unique words, the number of possible states equals

$$
|\mathcal S|
=
V^N.
$$

A complete transition matrix over all states would therefore have size

$$
V^N \times V^N,
$$

which becomes computationally infeasible even for moderate values of \(N\).

Instead, the implementation stores **only observed transitions** using

```cpp
unordered_map<string,
    unordered_map<string,int>>
```

The outer map represents one history state

$$
S_t,
$$

while the inner map stores every observed successor word together with its frequency

$$
c(S_t,w).
$$

Only transitions that actually occur inside the corpus consume memory.

---

# 4. Transition Probabilities

The model does not explicitly store probabilities.

Instead, it stores frequency counts

$$
c(S,w).
$$

During generation these counts are normalized implicitly:

$$
P(w\mid S)
=
\frac{c(S,w)}
{\sum_{v}c(S,v)}.
$$

The next word is then sampled according to this empirical probability distribution using weighted random sampling.

---

# 5. Model Caching

Building the transition model requires scanning the complete corpus and tokenizing every word.

To avoid repeating this expensive preprocessing step, the learned model is cached as

```
State<TAB>NextWord<TAB>Count
```

Example

```
the cat    sat    17
the cat    slept  4
```

Future executions load the cached model directly instead of rebuilding it from the original corpus.

---

# 6. Graph Representation

The cached model naturally defines a directed graph

$$
G=(V,E).
$$

Each vertex corresponds to one Markov state.

Each directed edge represents one observed transition between two consecutive states.

For the state

```
the black cat
```

followed by

```
sat
```

the successor state becomes

```
black cat sat
```

by shifting the history window one position.

---

# 7. Graph Analysis

The Python component analyzes the topology of the generated state graph.

## 7.1 Strongly Connected Components

Strongly connected components are computed using NetworkX.

A component is considered **closed** if none of its vertices has an outgoing edge leaving the component.

Closed components correspond to closed communicating classes in the observed transition graph.

---

## 7.2 Sink States

Many sentence-final states possess no outgoing edges because the training corpus ends at that point.

Graph-theoretically these are **sink nodes** with

$$
\deg_{out}(v)=0.
$$

They represent natural termination points of the observed corpus.

During text generation the program simply performs a random restart whenever such a state is encountered.

---

## 7.3 Average Branching Factor

The average branching factor is defined as

$$
\frac1{|V|}
\sum_{v\in V}
\deg_{out}(v).
$$

It measures the average number of distinct continuations available from one state.

Lower values indicate that many states admit only a few possible continuations.

---

## 7.4 In-Degree Analysis

The in-degree of a node counts how many different predecessor states transition into it.

States with particularly high in-degree often correspond to frequently recurring linguistic contexts that can be reached from many different histories.

The analysis reports the five highest-ranked nodes according to their in-degree.

---

# 8. Computational Complexity

Let

- \(T\) denote the number of tokens,
- \(M\) the number of observed transitions.

Training

$$
O(T)
$$

Memory

$$
O(M)
$$

Model Loading

$$
O(M)
$$

Each generation step requires

- computing the total transition weight,
- sampling one successor,

resulting in time proportional to the number of outgoing transitions of the current state.

---

# 9. Summary

This project combines

- an efficient sparse Order-\(N\) Markov language model,
- persistent model caching,
- weighted probabilistic text generation,
- and graph-theoretic analysis of the learned state space.

Rather than analyzing the language model only probabilistically, the Python component additionally studies its structural properties through the induced directed graph, providing insights into connectivity, branching behavior, terminal states and frequently recurring linguistic contexts.