# Hop-Constrained Power Tools

## Clone
```bash
git clone https://github.com/shi24vang/Research-Project.git
cd Research-Project
```

## Input format (all CLI tools)
- First line: `n m` (number of nodes, number of triplets).
- Next `m` lines: `s d h` where `1 <= s < d <= n` and `h >= 1`.
- Each tool reads this format from standard input.

## Python exact solver
```bash
python3 checker.py --time_limit 60 --workers 8 < input.txt
```
- Requires `ortools` (`pip install ortools`).

## Visualizer
Open `visualizer.html` in a browser and paste your instance.
