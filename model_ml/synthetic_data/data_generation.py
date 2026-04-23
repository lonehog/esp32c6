import pandas as pd
import numpy as np

real = pd.read_csv("esp_raw_log.csv")
real["label"] = 0




# looked at the serial output, temps hang around 27-28
# humidity is usually 42-44%
n = len(real)
np.random.seed(7)

moderate = pd.DataFrame(
    {
        "temperature": np.random.normal(29.2, 2.5, n).clip(15, 45).round(2),
        "humidity": np.random.normal(53, 5, n).clip(20, 95).round(2),
        "tvoc": np.random.randint(150, 500, n),
        "eco2": np.random.randint(600, 1000, n),
        "aqi_uba": np.random.randint(2, 4, n),
        "label": 1,
    }
)





poor = pd.DataFrame(
    {
        "temperature": np.random.normal(31, 3, n).clip(15, 50).round(2),
        "humidity": np.random.normal(63, 6, n).clip(20, 95).round(2),
        "tvoc": np.random.randint(500, 5000, n),
        "eco2": np.random.randint(1000, 5000, n),
        "aqi_uba": np.random.randint(4, 6, n),
        "label": 2,
    }
)

merged = pd.concat([real, moderate, poor], ignore_index=True)
merged = merged.sample(frac=1).reset_index(drop=True)
merged.to_csv("synthetic_data.csv", index=False)
print(f"done {len(merged)} samples, {n} per class")
