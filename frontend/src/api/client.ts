import type { Algorithm, Coordinate, GraphMetadata, GraphSummary, OutsideCoverageDetail, RouteResponse, TourResponse, Weight } from "./types";
const BASE = (import.meta.env.VITE_API_BASE as string | undefined) ?? "";
export class ApiError extends Error {
  constructor(message: string, readonly status = 0, readonly detail: unknown = null) { super(message); }
  get outsideCoverage(): OutsideCoverageDetail | null {
    const d = this.detail as Partial<OutsideCoverageDetail> | null;
    return d && d.code === "outside_coverage" ? (d as OutsideCoverageDetail) : null;
  }
}
async function request<T>(path: string, init?: RequestInit): Promise<T> {
  const res = await fetch(`${BASE}/api/v1${path}`, { headers: { "Content-Type": "application/json" }, ...init });
  if (!res.ok) throw new ApiError(`${res.status} ${res.statusText}`, res.status);
  return res.json() as Promise<T>;
}
const post = (body: unknown): RequestInit => ({ method: "POST", body: JSON.stringify(body) });
export const api = {
  metadata: () => request<GraphMetadata>("/graph/metadata"),
  compare: (source: Coordinate, destination: Coordinate, algorithms: Algorithm[], weight: Weight) =>
    request<RouteResponse>("/routes/compare", post({ source, destination, algorithms, weight, record_trace: true })),
  tour: (stops: Coordinate[], weight: Weight) => request<TourResponse>("/tours", post({ stops, weight })),
  graphs: () => request<GraphSummary[]>("/graphs"),
  selectGraph: (name: string) => request<GraphMetadata>("/graphs/select", post({ name })),
  loadArea: (target: { center: Coordinate } | { place: string }, radius_m: number) =>
    request<GraphMetadata>("/graphs/area", post({ ...target, radius_m })),
};
