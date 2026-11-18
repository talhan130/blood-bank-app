import { useEffect, useState } from "react";
import { api } from "../api.js";

export default function Dashboard({ notify }) {
  const [stats, setStats] = useState(null);
  const [summary, setSummary] = useState([]);

  useEffect(() => {
    Promise.all([api.stats(), api.stockSummary()])
      .then(([s, sum]) => {
        setStats(s);
        setSummary(sum);
      })
      .catch((e) => notify(e.message, "error"));
  }, [notify]);

  if (!stats) return <p className="muted">Loading...</p>;

  const cards = [
    ["Donors", stats.donors],
    ["Blood units in stock", stats.bloodUnits],
    ["Pending requests", stats.pendingRequests],
    ["Critical requests", stats.criticalRequests],
    ["Completed requests", stats.completedRequests],
  ];
  const maxUnits = Math.max(1, ...summary.map((s) => s.units));

  return (
    <section>
      <div className="cards">
        {cards.map(([label, value]) => (
          <div className="card stat" key={label}>
            <div className="stat-value">{value}</div>
            <div className="muted">{label}</div>
          </div>
        ))}
      </div>

      <div className="card">
        <h2>Stock by blood group</h2>
        {summary.map((s) => (
          <div className="bar-row" key={s.bloodGroup}>
            <span className="bar-label">{s.bloodGroup}</span>
            <div className="bar-track">
              <div
                className={"bar-fill" + (s.units === 0 ? " empty" : s.units < 2 ? " low" : "")}
                style={{ width: (s.units / maxUnits) * 100 + "%" }}
              />
            </div>
            <span className="bar-count">{s.units}</span>
          </div>
        ))}
        <p className="muted small-text">Red bars = low stock (less than 2 units).</p>
      </div>
    </section>
  );
}
