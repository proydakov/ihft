# ihft::analytics

This module contains auxiliary Python code for analyzing benchmark results.

## latency_hist.py

The script reads text files with one numeric latency sample per line and builds a histogram and percentile report.

```bash
python3 -m pip install -r requirements.txt
python3 latency_hist.py latency_0.txt latency_1.txt
```

The default unit label is nanoseconds:

```bash
UNITS=nanoseconds python3 latency_hist.py latency_0.txt
```

`UNITS` only changes the axis and report label; it does not convert the input values. Set
`UNITS=microseconds` only when the input files already contain microseconds.

The histogram x-axis range is clipped to `2 * p95`; rare outliers shown in the percentile report may not be visible
on the plot.
