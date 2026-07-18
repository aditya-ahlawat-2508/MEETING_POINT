import type { Fairness } from "../api";

interface FairnessToggleProps {
  value: Fairness;
  onChange: (value: Fairness) => void;
}

export default function FairnessToggle({ value, onChange }: FairnessToggleProps) {
  return (
    <div className="fairness-toggle" role="radiogroup" aria-label="Fairness mode">
      <button
        type="button"
        role="radio"
        aria-checked={value === "utilitarian"}
        className={value === "utilitarian" ? "active" : ""}
        onClick={() => onChange("utilitarian")}
        title="Minimise everyone's total travel time"
      >
        Utilitarian
      </button>
      <button
        type="button"
        role="radio"
        aria-checked={value === "egalitarian"}
        className={value === "egalitarian" ? "active" : ""}
        onClick={() => onChange("egalitarian")}
        title="Minimise the single worst commute"
      >
        Egalitarian
      </button>
    </div>
  );
}
