// MapLibre wrapper: click to drop/remove friend pins, drag to reposition
// them, and render ranked venues as markers sized/colored by how good a
// meeting spot they are (a lightweight stand-in for the optional
// GET /heatmap grid overlay from Part G, which this MVP doesn't call).

import { useEffect, useRef } from "react";
import maplibregl, { type StyleSpecification } from "maplibre-gl";
import { Protocol } from "pmtiles";
import { layers as protomapsLayers, namedTheme } from "protomaps-themes-base";
import "maplibre-gl/dist/maplibre-gl.css";

import type { FriendPin, RankedVenue } from "./api";

const OPENFREEMAP_STYLE = "https://tiles.openfreemap.org/styles/liberty";
const PMTILES_URL = import.meta.env.VITE_PMTILES_URL as string | undefined;

const LIECHTENSTEIN_CENTER: [number, number] = [9.521, 47.141];

interface MapProps {
  friends: FriendPin[];
  onFriendsChange: (friends: FriendPin[]) => void;
  results: RankedVenue[];
  maxFriends?: number;
}

// Self-hosted PMTiles basemap (Part C's locked-in decision, no
// tile-provider API key -- see PLAN.md Part L input #4). A raw .pmtiles
// URL isn't itself a MapLibre style; protomaps-themes-base builds the
// standard Protomaps-schema style.json layers for it. Falls back to the
// free, key-free OpenFreeMap style until a PMTiles file is supplied.
function mapStyle(): string | StyleSpecification {
  if (!PMTILES_URL) return OPENFREEMAP_STYLE;
  return {
    version: 8,
    glyphs: "https://cdn.protomaps.com/fonts/pbf/{fontstack}/{range}.pbf",
    sources: {
      protomaps: { type: "vector", url: `pmtiles://${PMTILES_URL}`, attribution: "© OpenStreetMap" },
    },
    layers: protomapsLayers("protomaps", namedTheme("light"), { lang: "en" }),
  };
}

export default function Map({ friends, onFriendsChange, results, maxFriends = 12 }: MapProps) {
  const containerRef = useRef<HTMLDivElement | null>(null);
  const mapRef = useRef<maplibregl.Map | null>(null);
  const friendMarkersRef = useRef<maplibregl.Marker[]>([]);
  const resultMarkersRef = useRef<maplibregl.Marker[]>([]);
  const friendsRef = useRef<FriendPin[]>(friends);
  const onFriendsChangeRef = useRef(onFriendsChange);

  friendsRef.current = friends;
  onFriendsChangeRef.current = onFriendsChange;

  // Map setup: runs once.
  useEffect(() => {
    if (!containerRef.current) return;

    const protocol = new Protocol();
    maplibregl.addProtocol("pmtiles", protocol.tile);

    const map = new maplibregl.Map({
      container: containerRef.current,
      style: mapStyle(),
      center: LIECHTENSTEIN_CENTER,
      zoom: 12,
    });
    map.addControl(new maplibregl.NavigationControl(), "top-right");

    map.on("click", (e) => {
      const current = friendsRef.current;
      if (current.length >= maxFriends) return;
      onFriendsChangeRef.current([...current, { lat: e.lngLat.lat, lon: e.lngLat.lng }]);
    });

    mapRef.current = map;
    return () => {
      map.remove();
      maplibregl.removeProtocol("pmtiles");
      mapRef.current = null;
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  // Friend pins: click removes, drag repositions.
  useEffect(() => {
    const map = mapRef.current;
    if (!map) return;

    friendMarkersRef.current.forEach((m) => m.remove());
    friendMarkersRef.current = friends.map((f, i) => {
      const el = document.createElement("div");
      el.style.width = "20px";
      el.style.height = "20px";
      el.style.borderRadius = "50%";
      el.style.background = "#2563eb";
      el.style.border = "2px solid white";
      el.style.boxShadow = "0 1px 3px rgba(0,0,0,0.4)";
      el.style.cursor = "grab";
      el.title = `Friend ${i + 1} (click to remove)`;

      const marker = new maplibregl.Marker({ element: el, draggable: true })
        .setLngLat([f.lon, f.lat])
        .addTo(map);

      marker.on("dragend", () => {
        const pos = marker.getLngLat();
        const next = [...friendsRef.current];
        next[i] = { lat: pos.lat, lon: pos.lng };
        onFriendsChangeRef.current(next);
      });

      el.addEventListener("click", (evt) => {
        evt.stopPropagation();
        onFriendsChangeRef.current(friendsRef.current.filter((_, idx) => idx !== i));
      });

      return marker;
    });
  }, [friends]);

  // Ranked venue markers: best result rendered biggest/greenest, worst
  // smallest/reddest -- a simple visual proxy for "meeting quality".
  useEffect(() => {
    const map = mapRef.current;
    if (!map) return;

    resultMarkersRef.current.forEach((m) => m.remove());
    resultMarkersRef.current = results.map((r, i) => {
      const quality = results.length > 1 ? 1 - i / (results.length - 1) : 1; // 1 = best
      const size = 14 + quality * 14;
      const hue = quality * 120; // 0 = red, 120 = green

      const el = document.createElement("div");
      el.style.width = `${size}px`;
      el.style.height = `${size}px`;
      el.style.borderRadius = "50%";
      el.style.background = `hsl(${hue}, 80%, 45%)`;
      el.style.border = "2px solid white";
      el.style.boxShadow = "0 1px 4px rgba(0,0,0,0.5)";

      const minutes = (r.score_seconds / 60).toFixed(1);
      const popup = new maplibregl.Popup({ offset: size / 2 + 4 }).setHTML(
        `<strong>${r.name}</strong><br/>score: ${minutes} min<br/>` +
          `per friend: ${r.per_friend_seconds.map((s) => `${(s / 60).toFixed(1)}m`).join(", ")}`,
      );

      return new maplibregl.Marker({ element: el })
        .setLngLat([r.lon, r.lat])
        .setPopup(popup)
        .addTo(map);
    });
  }, [results]);

  return <div ref={containerRef} style={{ width: "100%", height: "100%" }} />;
}
