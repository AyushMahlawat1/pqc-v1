import os

with open("phase18_audit/production_reproducer.c", "r") as f:
    code = f.read()

target = 'fopen("phase18_audit/raw_production_trials.csv", "w")'
replacement = 'fopen("reproduction_runs/run_20261110_213500/raw_production_trials.csv", "w")'

assert target in code, "Target string not found!"
code_mod = code.replace(target, replacement)

with open("reproduction_runs/run_20261110_213500/reproducer.c", "w") as f:
    f.write(code_mod)

print("Reproducer source successfully copied and prepared in timestamped directory.")

