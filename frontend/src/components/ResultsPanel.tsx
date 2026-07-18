import type { RankedVenue, UnreachableFriend } from "../api";

interface ResultsPanelProps {
  results: RankedVenue[];
  unreachableFriends: UnreachableFriend[];
  loading: boolean;
  error: string | null;
}

function formatMinutes(seconds: number): string {
  return `${(seconds / 60).toFixed(1)} min`;
}

export default function ResultsPanel({ results, unreachableFriends, loading, error }: ResultsPanelProps) {
  return (
    <div className="results-panel">
      <h2>Meeting spots</h2>

      {loading && <p className="status">Ranking…</p>}
      {error && <p className="status error">{error}</p>}

      {unreachableFriends.length > 0 && (
        <p className="status warning">
          {unreachableFriends.length} friend(s) aren't near a mapped road and were skipped.
        </p>
      )}

      {!loading && !error && results.length === 0 && (
        <p className="status">Drop at least 2 friend pins on the map to see ranked venues.</p>
      )}

      <ol className="results-list">
        {results.map((r, i) => (
          <li key={`${r.name}-${i}`}>
            <div className="results-list-header">
              <span className="rank">#{i + 1}</span>
              <span className="name">{r.name}</span>
              <span className="score">{formatMinutes(r.score_seconds)}</span>
            </div>
            <div className="per-friend">
              {r.per_friend_seconds.map((s, j) => (
                <span key={j} className="per-friend-chip">
                  friend {j + 1}: {formatMinutes(s)}
                </span>
              ))}
            </div>
          </li>
        ))}
      </ol>
    </div>
  );
}
