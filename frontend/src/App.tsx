import { useEffect, useState } from "react";
import { api } from "./api/client";
import type { Coordinate, GraphMetadata } from "./api/types";
import type { MapController } from "./map/MapController";
import { MapView } from "./map/MapView";

export default function App() {
  const [ctrl, setCtrl] = useState<MapController | null>(null);
  const [meta, setMeta] = useState<GraphMetadata | null>(null);
  const [error, setError] = useState<string | null>(null);
  useEffect(() => { api.metadata().then(setMeta).catch((e: Error) => setError(e.message)); }, []);
  useEffect(() => { if (ctrl && meta) ctrl.showCoverage(meta); }, [ctrl, meta]);
  return (
    <div className="app">
      <aside className="sidebar">
        <header><h1>pathos</h1><p className="tagline">Fewer wrong turns, more right answers.</p></header>
        {error && <div className="error">{error}</div>}
        <p className="instructions">Click the map to inspect coordinates.</p>
        <footer>{meta ? `${meta.graph_version}: ${meta.nodes} nodes` : "Loading graph…"}</footer>
      </aside>
      <main><MapView onReady={setCtrl} onClick={(c: Coordinate) => ctrl?.addPin(c, "•", "#1c7ed6")} /></main>
    </div>
  );
}
