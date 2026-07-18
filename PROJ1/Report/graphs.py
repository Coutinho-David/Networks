import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import seaborn as sns

# Sample data (you can replace this with reading from a CSV file)
data = {
    'size': [0.05, 0.10, 0.2, 0.35, 0.5],
    'R': [1.06425, 1.06447, 1.24040, 1.24173, 1.68389],
    'S': [0.71568, 0.71553, 0.61404, 0.61339, 0.45232]
}

# Create DataFrame
df = pd.DataFrame(data)

# If you have a CSV file, use this instead:
# df = pd.read_csv('your_file.csv')

print("Data Overview:")
print(df)
print("\n" + "="*50 + "\n")

# Set up the plotting style
plt.style.use('seaborn-v0_8')
sns.set_palette("husl")

# Create figure with subplots
fig, ((ax1, ax2), (ax3, ax4)) = plt.subplots(2, 2, figsize=(15, 12))
fig.suptitle('Network Efficiency Analysis', fontsize=16, fontweight='bold')

# Plot 1: Efficiency (S) vs Frame Size
ax1.plot(df['size'], df['S'], marker='o', linewidth=2.5, markersize=8,
         markerfacecolor='red', markeredgecolor='darkred')
ax1.set_xlabel('Propagation Delay', fontsize=12, fontweight='bold')
ax1.set_ylabel('Efficiency (S)', fontsize=12, fontweight='bold')
ax1.set_title('Efficiency vs Propagation Delay', fontsize=14, fontweight='bold')
ax1.grid(True, alpha=0.3)
ax1.set_ylim(0.73, 0.79)

# Add value annotations on the plot
for i, (size, eff) in enumerate(zip(df['size'], df['S'])):
    ax1.annotate(f'{eff:.4f}', (size, eff),
                textcoords="offset points", xytext=(0,10),
                ha='center', fontsize=9)

# Plot 2: Bits per Second (R) vs Frame Size
ax2.plot(df['size'], df['R'], marker='s', linewidth=2.5, markersize=8,
         color='green', markerfacecolor='orange', markeredgecolor='darkorange')
ax2.set_xlabel('Propagation Delay', fontsize=12, fontweight='bold')
ax2.set_ylabel('Transfer Time (R)', fontsize=12, fontweight='bold')
ax2.set_title('Transfer Time vs Propagation Delay', fontsize=14, fontweight='bold')
ax2.grid(True, alpha=0.3)
ax2.set_ylim(0.96, 1.04)

# Add value annotations
for i, (size, r) in enumerate(zip(df['size'], df['R'])):
    ax2.annotate(f'{r:.4f}', (size, r),
                textcoords="offset points", xytext=(0,10),
                ha='center', fontsize=9)

# Plot 3: Combined plot (both R and S)
ax3.plot(df['size'], df['R'], marker='o', linewidth=2.5, label='Bits/Second (R)', color='blue')
ax3.plot(df['size'], df['S'], marker='s', linewidth=2.5, label='Efficiency (S)', color='red')
ax3.set_xlabel('Frame Size (bytes)', fontsize=12, fontweight='bold')
ax3.set_ylabel('Values', fontsize=12, fontweight='bold')
ax3.set_title('Combined: R and S vs Frame Size', fontsize=14, fontweight='bold')
ax3.legend()
ax3.grid(True, alpha=0.3)

# Plot 4: Scatter plot with trend lines
# Calculate trend lines
z_r = np.polyfit(df['size'], df['R'], 1)
z_s = np.polyfit(df['size'], df['S'], 1)
p_r = np.poly1d(z_r)
p_s = np.poly1d(z_s)

# Create smooth curves for trend lines
x_smooth = np.linspace(df['size'].min(), df['size'].max(), 100)

ax4.scatter(df['size'], df['R'], s=80, alpha=0.7, label='R data', color='blue')
ax4.scatter(df['size'], df['S'], s=80, alpha=0.7, label='S data', color='red')
ax4.plot(x_smooth, p_r(x_smooth), 'b--', alpha=0.7, label='R trend')
ax4.plot(x_smooth, p_s(x_smooth), 'r--', alpha=0.7, label='S trend')
ax4.set_xlabel('Frame Size (bytes)', fontsize=12, fontweight='bold')
ax4.set_ylabel('Values', fontsize=12, fontweight='bold')
ax4.set_title('Scatter Plot with Trend Lines', fontsize=14, fontweight='bold')
ax4.legend()
ax4.grid(True, alpha=0.3)

plt.tight_layout()
plt.show()

# Additional single plot for better presentation
plt.figure(figsize=(12, 8))

plt.subplot(2, 1, 1)
plt.plot(df['size'], df['S'], 'o-', linewidth=3, markersize=10,
         color='#2E86AB', markerfacecolor='#A23B72', markeredgecolor='black')
plt.xlabel('FER' , fontsize=14, fontweight='bold')
plt.ylabel('Efficiency (S)', fontsize=14, fontweight='bold')
plt.title('Network Efficiency vs FER', fontsize=16, fontweight='bold')
plt.grid(True, alpha=0.3)

# Add value labels
for i, (size, eff) in enumerate(zip(df['size'], df['S'])):
    plt.annotate(f'S = {eff:.4f}', (size, eff),
                textcoords="offset points", xytext=(0,15),
                ha='center', fontsize=10, fontweight='bold')

plt.subplot(2, 1, 2)
plt.plot(df['size'], df['R'], 's-', linewidth=3, markersize=10,
         color='#F18F01', markerfacecolor='#C73E1D', markeredgecolor='black')
plt.xlabel('FER', fontsize=14, fontweight='bold')
plt.ylabel('Transfer Time', fontsize=14, fontweight='bold')
plt.title('Transfer Time vs FER', fontsize=16, fontweight='bold')
plt.grid(True, alpha=0.3)

# Add value labels
for i, (size, r) in enumerate(zip(df['size'], df['R'])):
    plt.annotate(f'R = {r:.4f}', (size, r),
                textcoords="offset points", xytext=(0,15),
                ha='center', fontsize=10, fontweight='bold')

plt.tight_layout()
plt.show()

# Print some statistics
print("Statistical Summary:")
print("=" * 50)
print(f"Efficiency (S) - Min: {df['S'].min():.5f}, Max: {df['S'].max():.5f}, Mean: {df['S'].mean():.5f}")
print(f"Bits/Second (R) - Min: {df['R'].min():.5f}, Max: {df['R'].max():.5f}, Mean: {df['R'].mean():.5f}")
print(f"Optimal Frame Size for max efficiency: {df.loc[df['S'].idxmax(), 'size']} bytes")
print(f"Maximum Efficiency: {df['S'].max():.5f}")

# Calculate and display efficiency improvement
min_eff = df['S'].min()
max_eff = df['S'].max()
improvement = ((max_eff - min_eff) / min_eff) * 100
print(f"Efficiency improvement from smallest to largest frame: {improvement:.2f}%")
