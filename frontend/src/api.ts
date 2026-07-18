// fetch() calls to the backend (/rank, /health) -- Part G's contract.

export type Fairness = "utilitarian" | "egalitarian";

export interface FriendPin {
  lat: number;
  lon: number;
}

export interface RankedVenue {
  name: string;
  lat: number;
  lon: number;
  score_seconds: number;
  per_friend_seconds: number[];
}

export interface UnreachableFriend {
  index: number;
  lat: number;
  lon: number;
}

export interface RankResponse {
  results: RankedVenue[];
  unreachable_friends: UnreachableFriend[];
}

const API_BASE = import.meta.env.VITE_API_BASE ?? "http://127.0.0.1:8000";

export async function rankMeetingPoints(
  friends: FriendPin[],
  fairness: Fairness,
  maxResults = 10,
): Promise<RankResponse> {
  const res = await fetch(`${API_BASE}/rank`, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ friends, fairness, max_results: maxResults }),
  });

  if (!res.ok) {
    const detail = await res.json().catch(() => null);
    throw new Error(detail?.detail ?? `/rank failed with status ${res.status}`);
  }

  return res.json();
}

export interface HealthResponse {
  status: string;
  nodes: number;
  edges: number;
}

export async function fetchHealth(): Promise<HealthResponse> {
  const res = await fetch(`${API_BASE}/health`);
  if (!res.ok) throw new Error(`/health failed with status ${res.status}`);
  return res.json();
}
