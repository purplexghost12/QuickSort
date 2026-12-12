from pathlib import Path
import platform
import matplotlib.pyplot as plt
import pandas as pd

# Настройки подписи графика 
CPU_NAME = "Amd Ryzen 7 7700"
BUILD_INFO = "Release x64, Microsoft Visual C++ /O2 (Maximize Speed)"

BASE_DIR = Path(__file__).resolve().parent


def plot_crossover(csv_name: str, out_name: str, data_label: str) -> None:
  csv_path = BASE_DIR / csv_name
  if not csv_path.exists():
    print(f"[SKIP] Файл не найден: {csv_path.name}")
    return

  df = pd.read_csv(csv_path)
  ins = df["insertion_ns"]
  qs = df["quicksort_pure_ns"]

  # Ищем первую устойчивую точку, где QuickSort быстрее InsertionSort
  cross_idx = None
  for i in range(len(df) - 1):
    if qs.iloc[i] < ins.iloc[i] and qs.iloc[i + 1] < ins.iloc[i + 1]:
      cross_idx = i
      break
  if cross_idx is None:
    faster = df[qs < ins]
    if not faster.empty:
      cross_idx = faster.index[0]

  plt.figure(figsize=(9.5, 5.2))
  plt.plot(df["size"], ins, marker="o", markersize=3.5, label="Insertion Sort")
  plt.plot(
      df["size"], qs, marker="s", markersize=3.5, label="Pure QuickSort (K=0)"
  )

  if cross_idx is not None:
    threshold = int(df.loc[cross_idx, "size"])
    cross_y = float(qs.loc[cross_idx])
    plt.axvline(
        threshold,
        color="red",
        linestyle="--",
        linewidth=1.4,
        label=f"Пересечение: N = {threshold}",
    )
    plt.scatter([threshold], [cross_y], color="red", zorder=5)
    print(f"[INFO] {data_label} -> точка пересечения N = {threshold}")
  else:
    print(f"[INFO] {data_label} -> пересечение не найдено на диапазоне.")

  plt.title(
      f"Insertion Sort vs QuickSort — {data_label}\n"
      f"({BUILD_INFO} | {CPU_NAME} | медиана 15×500 массивов)"
  )
  plt.xlabel("Размер массива N (элементов)")
  plt.ylabel("Время сортировки одного массива, нс")
  plt.legend()
  plt.grid(True, linestyle="--", alpha=0.6)

  out_path = BASE_DIR / out_name
  plt.savefig(out_path, dpi=150, bbox_inches="tight")
  plt.close()
  print(f"[OK] Сохранён график: {out_path.name}")


def plot_threshold() -> None:
  csv_path = BASE_DIR / "threshold_bench.csv"
  if not csv_path.exists():
    print(f"[SKIP] Файл не найден: {csv_path.name}")
    return

  df = pd.read_csv(csv_path)
  time_ms = df["time_us"] / 1000.0
  best_idx = time_ms.idxmin()
  best_k = int(df.loc[best_idx, "threshold"])
  best_ms = float(time_ms.loc[best_idx])

  plt.figure(figsize=(9.5, 5.0))
  plt.plot(df["threshold"], time_ms, marker="o", label="Hybrid QuickSort")
  plt.axvline(
      best_k,
      color="green",
      linestyle="--",
      linewidth=1.4,
      label=f"Минимум при K = {best_k} ({best_ms:.2f} мс)",
  )
  plt.scatter([best_k], [best_ms], color="green", zorder=5)

  plt.title(
      "Зависимость времени сортировки (N = 100 000) от порога Insertion Sort\n"
      f"({BUILD_INFO} | {CPU_NAME})"
  )
  plt.xlabel("Порог K (размер подмассива)")
  plt.ylabel("Медианное время сортировки, мс")
  plt.xticks(df["threshold"])
  plt.legend()
  plt.grid(True, linestyle="--", alpha=0.6)

  out_path = BASE_DIR / "plot_threshold.png"
  plt.savefig(out_path, dpi=150, bbox_inches="tight")
  plt.close()
  print(f"[INFO] Минимум на N=100 000 достигнут при K = {best_k} ({best_ms:.2f} мс)")
  print(f"[OK] Сохранён график: {out_path.name}")


def plot_scaling() -> None:
  csv_path = BASE_DIR / "scaling_bench.csv"
  if not csv_path.exists():
    print(f"[SKIP] Файл не найден: {csv_path.name}")
    return

  df = pd.read_csv(csv_path)
  pattern_titles = {
      "random": "Случайные данные",
      "sorted": "Уже отсортированные",
      "reversed": "Обратный порядок",
      "duplicates": "Много дубликатов (0..15)",
  }

  patterns = list(df["pattern"].unique())
  fig, axes = plt.subplots(2, 2, figsize=(11.5, 8.2))
  fig.suptitle(
      f"Сравнение производительности сортировок ({BUILD_INFO} | {CPU_NAME})",
      fontsize=13,
  )

  for ax, pattern in zip(axes.flat, patterns):
    group = df[df["pattern"] == pattern]
    ax.plot(
        group["size"],
        group["quicksort_opt_us"] / 1000.0,
        marker="o",
        label="QuickSort (hybrid)",
    )
    ax.plot(
        group["size"],
        group["quicksort_pure_us"] / 1000.0,
        marker="s",
        linestyle="--",
        label="QuickSort (K=0)",
    )
    ax.plot(
        group["size"],
        group["std_sort_us"] / 1000.0,
        marker="^",
        label="std::sort",
    )
    ax.set_title(pattern_titles.get(pattern, pattern))
    ax.set_xlabel("Размер массива N")
    ax.set_ylabel("Время, мс")
    ax.legend()
    ax.grid(True, linestyle="--", alpha=0.6)

  plt.tight_layout()
  out_path = BASE_DIR / "plot_scaling.png"
  plt.savefig(out_path, dpi=150, bbox_inches="tight")
  plt.close()
  print(f"[OK] Сохранён график: {out_path.name}")


if __name__ == "__main__":
  plot_crossover(
      "crossover_reversed.csv",
      "plot_crossover_reversed.png",
      "обратный порядок (худший случай Insertion Sort)",
  )
  plot_crossover(
      "crossover_random.csv",
      "plot_crossover_random.png",
      "случайные данные (проверка)",
  )
  plot_threshold()
  plot_scaling()