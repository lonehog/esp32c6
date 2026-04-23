import pandas as pd
import m2cgen as m2c
from sklearn.ensemble import RandomForestClassifier

df = pd.read_csv("synthetic_data.csv")
X = df.drop("label", axis=1)
y = df["label"]



model = RandomForestClassifier(n_estimators=5, max_depth=3, random_state=7)
model.fit(X.values, y)

acc = model.score(X.values, y)
print(f"accuracy: {acc:.3f}")


c_code = m2c.export_to_c(model)
with open("synthetic_model.c", "w") as f:
    f.write(c_code)
print("wrote model to file")
