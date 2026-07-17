# data/

Gitignored (except this file). Two inputs live here, both produced outside
this repo:

- `city.osm.pbf` — an OpenStreetMap extract for one metro area, downloaded
  from [Geofabrik](https://download.geofabrik.de/). Start small (one city,
  not a country) — see Part L of `PLAN.md`.
- `city.graph.bin` — the preprocessed CSR graph, written by
  `tools/build_graph` from `city.osm.pbf` (Milestone M1), and reloaded fast
  on server start via the M5 serialization format.

Neither file is required until Milestone M1.
