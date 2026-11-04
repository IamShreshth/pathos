"""Owns the active road graph and lets the API switch or download areas at runtime."""

from __future__ import annotations

import logging
import re
import threading
from dataclasses import dataclass
from pathlib import Path

from app.config import Settings
from app.services.graph_store import GraphStore

log = logging.getLogger("pathos.graphs")
NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.-]{0,80}$")


class GraphNotFound(LookupError):
    pass


class BuildInProgress(RuntimeError):
    pass


@dataclass(frozen=True)
class ActiveGraph:
    path: Path
    store: GraphStore


class GraphManager:
    def __init__(self, settings: Settings):
        self.settings = settings
        self._active: ActiveGraph | None = None
        self._swap_lock = threading.Lock()
        self._build_lock = threading.Lock()

    @property
    def active(self) -> ActiveGraph:
        with self._swap_lock:
            if self._active is None:
                raise RuntimeError("no graph loaded")
            return self._active

    def load(self, path: Path) -> ActiveGraph:
        store = GraphStore.load(path, self.settings.snap_to_main_component)
        with self._swap_lock:
            self._active = ActiveGraph(path, store)
        return self._active

    def select(self, name: str) -> ActiveGraph:
        path = self.settings.data_dir / f"{name}.graph"
        if not NAME_RE.match(name) or not path.exists():
            raise GraphNotFound(f"no saved map area called '{name}'")
        return self.load(path)

    def shutdown(self) -> None:
        with self._swap_lock:
            self._active = None
