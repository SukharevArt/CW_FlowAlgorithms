#!/usr/bin/env python3
"""
Generate performance graphs from max flow algorithm testing results
Using only standard library and matplotlib
"""

import csv
import matplotlib.pyplot as plt
import numpy as np

# Set style for better looking plots
plt.rcParams['figure.figsize'] = (12, 8)
plt.rcParams['font.size'] = 10

# Read the CSV file
data = []
with open('comprehensive_test_results_extended.csv', 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        if row['Success'] == 'true':
            data.append({
                'TestType': row['TestType'],
                'TestNum': int(row['TestNum']),
                'NumVertices': int(row['NumVertices']),
                'NumEdges': int(row['NumEdges']),
                'AlgorithmName': row['AlgorithmName'],
                'MaxFlow': int(row['MaxFlow']),
                'ExecutionTimeMs': float(row['ExecutionTimeMs'])
            })

# Define algorithms and test types
algorithms = ['Ford-Fulkerson', 'Edmonds-Karp', 'Dinic', 'Push-Relabel', 'Capacity Scaling']
test_types = ['Sparse', 'RandomPlacement', 'SmallCapacity']

# Color palette for algorithms
colors = {
    'Ford-Fulkerson': '#FF6B6B',
    'Edmonds-Karp': '#4ECDC4',
    'Dinic': '#45B7D1',
    'Push-Relabel': '#96CEB4',
    'Capacity Scaling': '#DDA0DD'
}

print("Generating performance graphs...")

# 1. Performance vs Graph Size for each test type
for test_type in test_types:
    fig, axes = plt.subplots(1, 2, figsize=(14, 6))
    fig.suptitle(f'Algorithm Performance: {test_type} Graphs', fontsize=16, fontweight='bold')
    
    # Filter data for this test type
    test_data = [d for d in data if d['TestType'] == test_type]
    
    # Get unique graph sizes
    graph_sizes = sorted(set(d['NumVertices'] for d in test_data))
    
    # Plot 1: Mean execution time vs graph size
    ax1 = axes[0]
    for algo in algorithms:
        algo_data = [d for d in test_data if d['AlgorithmName'] == algo]
        mean_times = {}
        for size in graph_sizes:
            size_data = [d['ExecutionTimeMs'] for d in algo_data if d['NumVertices'] == size]
            if size_data:
                mean_times[size] = sum(size_data) / len(size_data)
        
        sizes = sorted(mean_times.keys())
        times = [mean_times[size] for size in sizes]
        ax1.plot(sizes, times, marker='o', label=algo, color=colors[algo], linewidth=2)
    
    ax1.set_xlabel('Number of Vertices', fontsize=12)
    ax1.set_ylabel('Mean Execution Time (ms)', fontsize=12)
    ax1.set_title('Performance vs Graph Size', fontsize=14)
    ax1.legend(loc='upper left', fontsize=9)
    ax1.set_xscale('log')
    ax1.set_yscale('log')
    ax1.grid(True, alpha=0.3)
    
    # Plot 2: Coefficient of variation (std/mean) vs graph size
    ax2 = axes[1]
    for algo in algorithms:
        algo_data = [d for d in test_data if d['AlgorithmName'] == algo]
        cv_by_size = {}
        for size in graph_sizes:
            size_data = [d['ExecutionTimeMs'] for d in algo_data if d['NumVertices'] == size]
            if size_data and len(size_data) > 1:
                mean_val = np.mean(size_data)
                std_val = np.std(size_data)
                if mean_val > 0:
                    cv_by_size[size] = (std_val / mean_val) * 100  # as percentage
        
        sizes = sorted(cv_by_size.keys())
        cvs = [cv_by_size[size] for size in sizes]
        ax2.plot(sizes, cvs, marker='s', label=algo, color=colors[algo], linewidth=2)

    ax2.set_xlabel('Number of Vertices', fontsize=12)
    ax2.set_ylabel('Coefficient of Variation (%)', fontsize=12)
    ax2.set_title(f'Variation Coefficient vs Graph Size ({test_type})', fontsize=14)
    ax2.legend(loc='upper left', fontsize=9)
    ax2.set_xscale('log')
    ax2.grid(True, alpha=0.3)

    plt.tight_layout()
    plt.savefig(f'performance_{test_type.lower()}.png', dpi=300, bbox_inches='tight')
    print(f"Generated: performance_{test_type.lower()}.png")
    plt.close()

# 2. Overall performance comparison across all test types
fig, axes = plt.subplots(2, 2, figsize=(16, 12))
fig.suptitle('Overall Algorithm Performance Comparison', fontsize=16, fontweight='bold')

# Plot 1: Overall mean execution time
ax1 = axes[0, 0]
overall_means = {}
for algo in algorithms:
    algo_data = [d['ExecutionTimeMs'] for d in data if d['AlgorithmName'] == algo]
    overall_means[algo] = sum(algo_data) / len(algo_data)

x = np.arange(len(algorithms))
width = 0.6
ax1.bar(x, [overall_means[algo] for algo in algorithms], width, 
        color=[colors[algo] for algo in algorithms], alpha=0.8)
ax1.set_xlabel('Algorithm', fontsize=12)
ax1.set_ylabel('Overall Mean Time (ms)', fontsize=12)
ax1.set_title('Overall Mean Execution Time', fontsize=14)
ax1.set_xticks(x)
ax1.set_xticklabels(algorithms, rotation=45, ha='right')
ax1.set_yscale('log')
ax1.grid(True, alpha=0.3, axis='y')

# Plot 2: Performance by test type
ax2 = axes[0, 1]
x = np.arange(len(test_types))
width = 0.15

for i, algo in enumerate(algorithms):
    means_by_type = []
    for test_type in test_types:
        type_data = [d['ExecutionTimeMs'] for d in data 
                    if d['AlgorithmName'] == algo and d['TestType'] == test_type]
        if type_data:
            means_by_type.append(sum(type_data) / len(type_data))
        else:
            means_by_type.append(0)
    
    ax2.bar(x + i * width, means_by_type, width, label=algo, color=colors[algo], alpha=0.8)

ax2.set_xlabel('Test Type', fontsize=12)
ax2.set_ylabel('Mean Execution Time (ms)', fontsize=12)
ax2.set_title('Algorithm Performance Comparison by Test Type', fontsize=14)
ax2.set_xticks(x + width * 2.5)
ax2.set_xticklabels(test_types)
ax2.legend(loc='upper left', fontsize=8)
ax2.set_yscale('log')
ax2.grid(True, alpha=0.3, axis='y')

# Plot 3: Performance scaling with graph size
ax3 = axes[1, 0]
all_sizes = sorted(set(d['NumVertices'] for d in data))
for algo in algorithms:
    algo_data = [d for d in data if d['AlgorithmName'] == algo]
    mean_by_size = {}
    for size in all_sizes:
        size_data = [d['ExecutionTimeMs'] for d in algo_data if d['NumVertices'] == size]
        if size_data:
            mean_by_size[size] = sum(size_data) / len(size_data)
    
    sizes = sorted(mean_by_size.keys())
    times = [mean_by_size[size] for size in sizes]
    ax3.plot(sizes, times, marker='o', label=algo, color=colors[algo], linewidth=2)

ax3.set_xlabel('Number of Vertices', fontsize=12)
ax3.set_ylabel('Mean Execution Time (ms)', fontsize=12)
ax3.set_title('Performance Scaling with Graph Size', fontsize=14)
ax3.legend(loc='upper left', fontsize=9)
ax3.set_xscale('log')
ax3.set_yscale('log')
ax3.grid(True, alpha=0.3)

# Plot 4: Performance heatmap (simplified as bar chart)
ax4 = axes[1, 1]
heatmap_data = []
for algo in algorithms:
    row = []
    for test_type in test_types:
        type_data = [d['ExecutionTimeMs'] for d in data 
                    if d['AlgorithmName'] == algo and d['TestType'] == test_type]
        if type_data:
            row.append(sum(type_data) / len(type_data))
        else:
            row.append(0)
    heatmap_data.append(row)

for i, algo in enumerate(algorithms):
    ax4.bar(x + i * width, heatmap_data[i], width, label=algo, color=colors[algo], alpha=0.8)

ax4.set_xlabel('Test Type', fontsize=12)
ax4.set_ylabel('Mean Execution Time (ms)', fontsize=12)
ax4.set_title('Algorithm Performance Comparison by Test Type', fontsize=14)
ax4.set_xticks(x + width * 2.5)
ax4.set_xticklabels(test_types)
ax4.legend(loc='upper left', fontsize=8)
ax4.set_yscale('log')
ax4.grid(True, alpha=0.3, axis='y')

plt.tight_layout()
plt.savefig('overall_performance.png', dpi=300, bbox_inches='tight')
print("Generated: overall_performance.png")
plt.close()

# 3. Large graph performance analysis
large_graph_data = [d for d in data if d['NumVertices'] >= 1000]

fig, axes = plt.subplots(2, 2, figsize=(16, 12))
fig.suptitle('Large Graph Performance Analysis (≥1000 vertices)', fontsize=16, fontweight='bold')

# Plot 1: Large graph performance by algorithm
ax1 = axes[0, 0]
large_sizes = sorted(set(d['NumVertices'] for d in large_graph_data))
for algo in algorithms:
    algo_data = [d for d in large_graph_data if d['AlgorithmName'] == algo]
    mean_by_size = {}
    for size in large_sizes:
        size_data = [d['ExecutionTimeMs'] for d in algo_data if d['NumVertices'] == size]
        if size_data:
            mean_by_size[size] = sum(size_data) / len(size_data)
    
    sizes = sorted(mean_by_size.keys())
    times = [mean_by_size[size] for size in sizes]
    ax1.plot(sizes, times, marker='o', label=algo, color=colors[algo], linewidth=2)

ax1.set_xlabel('Number of Vertices', fontsize=12)
ax1.set_ylabel('Mean Execution Time (ms)', fontsize=12)
ax1.set_title('Large Graph Performance by Algorithm', fontsize=14)
ax1.legend(loc='upper left', fontsize=9)
ax1.set_xscale('log')
ax1.set_yscale('log')
ax1.grid(True, alpha=0.3)

# Plot 2: Performance distribution for 10000 vertices
ax2 = axes[0, 1]
data_10k = [d for d in data if d['NumVertices'] == 10000]
for algo in algorithms:
    algo_data = [d['ExecutionTimeMs'] for d in data_10k if d['AlgorithmName'] == algo]
    if algo_data:
        ax2.hist(algo_data, bins=20, alpha=0.6, label=algo, color=colors[algo])

ax2.set_xlabel('Execution Time (ms)', fontsize=12)
ax2.set_ylabel('Frequency', fontsize=12)
ax2.set_title('Performance Distribution (10000 vertices)', fontsize=14)
ax2.legend(loc='upper right', fontsize=8)
ax2.set_xscale('log')
ax2.grid(True, alpha=0.3, axis='y')

# Plot 3: Time per vertex for large graphs
ax3 = axes[1, 0]
for algo in algorithms:
    algo_data = [d for d in large_graph_data if d['AlgorithmName'] == algo]
    time_per_vertex = {}
    for size in large_sizes:
        size_data = [d['ExecutionTimeMs'] for d in algo_data if d['NumVertices'] == size]
        if size_data:
            time_per_vertex[size] = (sum(size_data) / len(size_data)) / size
    
    sizes = sorted(time_per_vertex.keys())
    times = [time_per_vertex[size] for size in sizes]
    ax3.plot(sizes, times, marker='s', label=algo, color=colors[algo], linewidth=2)

ax3.set_xlabel('Number of Vertices', fontsize=12)
ax3.set_ylabel('Time per Vertex (ms)', fontsize=12)
ax3.set_title('Scalability: Time per Vertex', fontsize=14)
ax3.legend(loc='upper right', fontsize=9)
ax3.set_xscale('log')
ax3.set_yscale('log')
ax3.grid(True, alpha=0.3)

# Plot 4: Performance improvement over baseline
ax4 = axes[1, 1]
baseline = 'Ford-Fulkerson'
for algo in algorithms:
    if algo == baseline:
        continue
    improvement_ratios = []
    for size in large_sizes:
        baseline_data = [d['ExecutionTimeMs'] for d in large_graph_data 
                        if d['AlgorithmName'] == baseline and d['NumVertices'] == size]
        algo_data_list = [d['ExecutionTimeMs'] for d in large_graph_data 
                         if d['AlgorithmName'] == algo and d['NumVertices'] == size]
        if baseline_data and algo_data_list:
            baseline_mean = sum(baseline_data) / len(baseline_data)
            algo_mean = sum(algo_data_list) / len(algo_data_list)
            improvement_ratios.append(baseline_mean / algo_mean)
    
    ax4.plot(large_sizes[:len(improvement_ratios)], improvement_ratios, 
             marker='D', label=algo, color=colors[algo], linewidth=2)

ax4.set_xlabel('Number of Vertices', fontsize=12)
ax4.set_ylabel(f'Speedup vs {baseline}', fontsize=12)
ax4.set_title('Performance Improvement', fontsize=14)
ax4.legend(loc='upper left', fontsize=9)
ax4.set_xscale('log')
ax4.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig('large_graph_analysis.png', dpi=300, bbox_inches='tight')
print("Generated: large_graph_analysis.png")
plt.close()

print("\nAll graphs generated successfully!")
print("Generated files:")
print("- performance_sparse.png")
print("- performance_randomplacement.png")
print("- performance_smallcapacity.png")
print("- overall_performance.png")
print("- large_graph_analysis.png")
