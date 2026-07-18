"""FastAPI thin shell over the pybind11-wrapped C++ engine (M6).

Zero algorithm code: this file validates HTTP input, calls into
mpf_py.EngineHandle (which itself only snaps + translates -- see
bindings/module.cpp), and shapes the JSON response per PLAN.md Part G.
"""

import os
import sys
from pathlib import Path
from typing import Literal, Optional

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field, field_validator

# --- locate the compiled engine module --------------------------------------
_REPO_ROOT = Path(__file__).resolve().parent.parent
_MODULE_DIR = os.environ.get("MPF_PY_MODULE_DIR", str(_REPO_ROOT / "build" / "bindings"))
sys.path.insert(0, _MODULE_DIR)
import mpf_py  # noqa: E402  (import must follow sys.path setup above)

_GRAPH_PATH = os.environ.get("MPF_GRAPH_PATH", str(_REPO_ROOT / "data" / "city.graph.bin"))
_engine = mpf_py.EngineHandle(_GRAPH_PATH)

# --- static candidate seed list ---------------------------------------------
# Part L input #3: "hardcode a static list first, wire Overpass later"
# (M10, optional). These are real, verifiable Liechtenstein town centers --
# not fabricated business names -- each confirmed to sit on the loaded road
# network (see README / build_graph --nearest spot checks). candidate_types
# is accepted for forward API compatibility but doesn't filter this seed
# list yet; real typed POI filtering activates once Overpass is wired in.
_CANDIDATES = [
    (47.141, 9.521, "Vaduz"),
    (47.166, 9.508, "Schaan"),
    (47.106, 9.529, "Triesen"),
    (47.068, 9.501, "Balzers"),
    (47.196, 9.520, "Eschen"),
]

_MAX_FRIENDS = 12
_MAX_RESULTS = 50

app = FastAPI(title="Fair Meeting-Point Finder API")

_CORS_ORIGIN = os.environ.get("MPF_CORS_ORIGIN")  # e.g. https://your-app.vercel.app
if _CORS_ORIGIN:
    app.add_middleware(
        CORSMiddleware,
        allow_origins=[_CORS_ORIGIN],
        allow_methods=["GET", "POST"],
        allow_headers=["*"],
    )


class Friend(BaseModel):
    lat: float = Field(ge=-90, le=90)
    lon: float = Field(ge=-180, le=180)


class RankRequest(BaseModel):
    friends: list[Friend]
    fairness: Literal["utilitarian", "egalitarian"] = "utilitarian"
    candidate_types: Optional[list[str]] = None  # reserved for M10 (Overpass typed POIs)
    max_results: int = 10

    @field_validator("friends")
    @classmethod
    def _friends_bounds(cls, v: list[Friend]) -> list[Friend]:
        if not v:
            raise ValueError("friends must not be empty")
        if len(v) > _MAX_FRIENDS:
            raise ValueError(f"friends must have at most {_MAX_FRIENDS} entries")
        return v

    @field_validator("max_results")
    @classmethod
    def _max_results_bounds(cls, v: int) -> int:
        return max(1, min(v, _MAX_RESULTS))


@app.get("/health")
def health() -> dict:
    return _engine.health()


@app.post("/rank")
def rank(req: RankRequest) -> dict:
    friend_tuples = [(f.lat, f.lon) for f in req.friends]
    try:
        return _engine.rank(friend_tuples, _CANDIDATES, req.fairness, req.max_results)
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e)) from e
