"""Pathos 2.0 endpoints: time-dependent traffic, reliability-aware routing, disruption replanning, fleets."""

from __future__ import annotations

import math
import time

from fastapi import APIRouter, HTTPException, Query, Request

from app.routes.api import _ctx, _engine_call, _num, _snap
from app.schemas.mobility import (
    FleetEventOut,
    FleetRequest,
    FleetRequestOut,
    FleetResponse,
    FleetResultOut,
    FleetVehicleOut,
    ReplanRequest,
    ReplanResponse,
    ReplanStrategyOut,
    TdCandidate,
    TdRouteRequest,
    TdRouteResponse,
    TrafficLevel,
    TrafficResponse,
    TrajectoryOut,
)
from app.schemas.models import Coordinate, LineString, SnappedPoint

router = APIRouter(prefix="/api/v1")

# Congestion buckets drawn on the map: (label, min multiplier). 99 is how the engine marks a road closed right now.
_LEVELS = [("slow", 1.3), ("heavy", 1.7), ("severe", 2.1), ("closed", 50.0)]


def _line(store, nodes: list[int]) -> LineString:
    return LineString(coordinates=store.path_coordinates(nodes))


def _road_lines(store, roads: list[list[int]]) -> list[list[list[float]]]:
    return [store.edge_coordinates(u, v) for u, v in roads]


def _snapped(store, settings, p: Coordinate, label: str) -> SnappedPoint:
    return _snap(store, settings, p, label)


# ------------------------------------------------------------------ traffic
@router.get("/traffic", response_model=TrafficResponse)
def traffic(
    request: Request,
    hour: float = Query(default=8.0, ge=0, lt=24, description="Hour of day (0-24)"),
    min_multiplier: float = Query(default=1.3, ge=1.0, le=5.0),
) -> TrafficResponse:
    """Daily congestion curve and the roads that are clearly slower than free flow at `hour`."""
    _, manager = _ctx(request)
    active = manager.active
    store, engine = active.store, active.engine
    raw = _engine_call(engine.command, {"cmd": "traffic", "t_s": hour * 3600, "min_multiplier": min_multiplier})
    flat = raw.get("edges", [])
    buckets: list[list[list[list[float]]]] = [[] for _ in _LEVELS]
    for i in range(0, len(flat) - 2, 3):
        u, v, m100 = flat[i], flat[i + 1], flat[i + 2]
        m = m100 / 100.0
        k = max(j for j, (_, lo) in enumerate(_LEVELS) if m >= lo)
        buckets[k].append(store.edge_coordinates(u, v))
    levels = [
        TrafficLevel(label=label, min_multiplier=lo, coordinates=lines)
        for (label, lo), lines in zip(_LEVELS, buckets)
    ]
    return TrafficResponse(graph_version=store.version, hour=hour, profile=raw["profile"], levels=levels)
