import { useEffect, useState } from "react";
import { api } from "../api.js";
import { formatDate } from "../constants.js";

export default function History({ notify }) {
  const [records, setRecords] = useState([]);

  useEffect(() => {
    api.getHistory().then(setRecords).catch((e) => notify(e.message, "error"));
  }, [notify]);

  return (
    <section className="card">
      <h2>Request history ({records.length})</h2>
      <p className="muted small-text">Newest first (linked list).</p>
      <div className="table-wrap">
        <table>
          <thead>
            <tr><th>#</th><th>Patient</th><th>Group</th><th>Units</th><th>Hospital</th><th>Status</th><th>Requested</th></tr>
          </thead>
          <tbody>
            {records.map((r) => (
              <tr key={r.id}>
                <td>{r.id}</td>
                <td>{r.patientName}</td>
                <td><span className="pill group">{r.bloodGroup}</span></td>
                <td>{r.units}</td>
                <td>{r.hospital}</td>
                <td><span className={r.status === "fulfilled" ? "pill ok" : "pill warn"}>{r.status}</span></td>
                <td>{formatDate(r.createdAt)}</td>
              </tr>
            ))}
            {records.length === 0 && <tr><td colSpan="7" className="muted">Nothing here yet.</td></tr>}
          </tbody>
        </table>
      </div>
    </section>
  );
}
