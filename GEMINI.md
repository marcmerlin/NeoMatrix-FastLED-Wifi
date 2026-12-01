# NeoMatrix-FastLED-IR Project Notes

- **Verify column/index mapping before editing tabular files:** Before proposing edits to any column-based config file (such as `demo_map.txt`), read the file header and the parser/`panelconfnames[]` definition in the same turn to confirm 0-based vs. 1-based column mapping — never infer column positions from memory or a `grep` snippet alone.
- **`demo_map.txt` columns:** Columns 1–5 map 0-based to `panelconfnames[0..4]`. `PANELCONF 2` (`Fence 350x12`) is **column 3** (the 3rd number on each line).
- **Attribution & licenses on imported/converted code:** Whenever importing or converting external code/demos, include a comment before each demo noting its source, author (if known), and license (if known), and report the original license(s) in the reply.
