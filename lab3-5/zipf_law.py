import matplotlib.pyplot as plt
import csv

ranks = []
freqs = []

with open("tokens_frequency.csv", encoding="utf-8") as f:
    reader = csv.DictReader(f)
    for i, row in enumerate(reader, start=1):
        ranks.append(i)
        freqs.append(int(row['count']))

C = freqs[0]
zipf = [C / r for r in ranks]

plt.figure(figsize=(10,7))
plt.loglog(ranks, freqs, marker='.', linestyle='None', label='Реальное распределение')
plt.loglog(ranks, zipf, linewidth=2, label='Закон Ципфа')

plt.xlabel('Ранг')
plt.ylabel('Частота')
plt.title('Распределение токенов и закон Ципфа')
plt.legend()
plt.grid(True, which="both", ls="--", lw=0.5)

plt.savefig("zipf_plot.png", dpi=300)
plt.show()