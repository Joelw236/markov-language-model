import networkx as nx

def analyze_markov_graph(model_path, max_lines):
    # Initialize a directed graph to map the state space topology
    G = nx.DiGraph()
    
    print(f"Loading model data (Limit: {max_lines} lines)...")
    with open(model_path, "r", encoding="utf-8", errors="ignore") as f:
        for idx, line in enumerate(f):
            if max_lines and idx >= max_lines:
                break
                
            parts = line.strip().split("\t")
            if len(parts) != 3:
                continue
                
            state, next_word, count = parts[0], parts[1], int(parts[2])
            words = state.split()
            
            # Shift history window to discover the target node destination
            if len(words) >= 1:
                next_state = " ".join(words[1:]) + " " + next_word if len(words) > 1 else next_word
                G.add_edge(state, next_state, weight=count)

    print("Computing structural metrics...")
    scc = list(nx.strongly_connected_components(G))
    
    recurrent_nodes = 0
    transient_nodes = 0
    recurrent_classes_count = 0
    absorbing_states = 0
    
    # Evaluate closure properties of each communicating class
    for component in scc:
        is_closed = True
        for node in component:
            # An absorbing state has absolutely zero outbound pathways
            if G.out_degree(node) == 0:
                absorbing_states += 1
            
            for neighbor in G.neighbors(node):
                if neighbor not in component:
                    is_closed = False
                    break
            if not is_closed:
                break
                
        if is_closed:
            recurrent_nodes += len(component)
            recurrent_classes_count += 1
        else:
            transient_nodes += len(component)
            
    total_nodes = G.number_of_nodes()
    
    # Calculate the top linguistic hubs based on incoming edge density
    in_degrees = dict(G.in_degree())
    top_hubs = sorted(in_degrees.items(), key=lambda x: x[1], reverse=True)[:5]
    
    # Calculate the mean branching factor (expected structural choices per state)
    avg_out_degree = sum(dict(G.out_degree()).values()) / total_nodes if total_nodes > 0 else 0

    print("\n")
    print(f"Total Unique States (Nodes):     {total_nodes}")
    print(f"Transient States (Escapable):    {transient_nodes} ({transient_nodes / total_nodes * 100:.2f}%)")
    print(f"Recurrent States (Trapped):      {recurrent_nodes} ({recurrent_nodes / total_nodes * 100:.2f}%)")
    print(f"Isolated Recurrent Classes:       {recurrent_classes_count}")
    print(f"Absorbing States (Dead Ends):     {absorbing_states}")
    print(f"Average Branching Factor:         {avg_out_degree:.2f}")
    print("\nTop 5 Language Hubs (Most Transited Into):")
    for rank, (node, degree) in enumerate(top_hubs, 1):
        print(f"  {rank}. '{node}' (In-Degree: {degree})")
    

if __name__ == "__main__":
    
    analyze_markov_graph("model_3.txt", max_lines=1000000)