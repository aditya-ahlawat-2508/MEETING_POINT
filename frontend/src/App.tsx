import { useEffect, useState } from "react";

import "./App.css";
import Map from "./Map";
import FairnessToggle from "./components/FairnessToggle";
import ResultsPanel from "./components/ResultsPanel";
import { rankMeetingPoints, type Fairness, type FriendPin, type RankResponse } from "./api";

export default function App() {
  const [friends, setFriends] = useState<FriendPin[]>([]);
  const [fairness, setFairness] = useState<Fairness>("utilitarian");
  const [response, setResponse] = useState<RankResponse | null>(null);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    if (friends.length < 2) {
      setResponse(null);
      setError(null);
      return;
    }

    let cancelled = false;
    setLoading(true);
    setError(null);

    rankMeetingPoints(friends, fairness)
      .then((res) => {
        if (!cancelled) setResponse(res);
      })
      .catch((err: Error) => {
        if (!cancelled) setError(err.message);
      })
      .finally(() => {
        if (!cancelled) setLoading(false);
      });

    return () => {
      cancelled = true;
    };
  }, [friends, fairness]);

  return (
    <div className="app">
      <div className="map-container">
        <Map friends={friends} onFriendsChange={setFriends} results={response?.results ?? []} />
      </div>

      <aside className="side-panel">
        <header>
          <h1>Fair Meeting-Point Finder</h1>
          <p className="subtitle">Click the map to drop friend pins (drag to move, click a pin to remove).</p>
        </header>

        <FairnessToggle value={fairness} onChange={setFairness} />

        <ResultsPanel
          results={response?.results ?? []}
          unreachableFriends={response?.unreachable_friends ?? []}
          loading={loading}
          error={error}
        />
      </aside>
    </div>
  );
}
