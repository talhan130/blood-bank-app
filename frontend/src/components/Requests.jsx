import { useCallback, useEffect, useState } from "react";
import { api } from "../api.js";
import { BLOOD_GROUPS, URGENCY_LABELS, formatDate } from "../constants.js";

const EMPTY_FORM = { patientName: "", bloodGroup: "O+", hospital: "", units: 1, urgency: 3 };

export default function Requests({ notify }) {
  const [requests, setRequests] = useState([]);
  const [form, setForm] = useState(EMPTY_FORM);
  const [fulfillResult, setFulfillResult] = useState(null);
  const [donorPanel, setDonorPanel] = useState(null); // { request, donors }

  const load = useCallback(() => {
    api.getRequests().then(setRequests).catch((e) => notify(e.message, "error"));
  }, [notify]);

  useEffect(load, [load]);

  const setField = (key) => (e) => setForm({ ...form, [key]: e.target.value });

  const submit = async (e) => {
    e.preventDefault();
    try {
      await api.addRequest({ ...form, units: Number(form.units), urgency: Number(form.urgency) });
      notify("Request added");
      setForm(EMPTY_FORM);
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const cancel = async (id) => {
    try {
      await api.cancelRequest(id);
      notify("Request cancelled");
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const fulfillNext = async () => {
    try {
      const result = await api.fulfillNext();
      setFulfillResult(result);
      notify(result.message, result.ok ? "success" : "error");
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const findDonors = async (request) => {
    try {
      const donors = await api.compatibleDonors(request.bloodGroup);
      setDonorPanel({ request, donors });
    } catch (err) {
      notify(err.message, "error");
    }
  };

  return (
    <section>
      <form className="card form-grid" onSubmit={submit}>
        <h2>New blood request</h2>
        <input placeholder="Patient name" value={form.patientName} onChange={setField("patientName")} required />
        <select value={form.bloodGroup} onChange={setField("bloodGroup")}>
          {BLOOD_GROUPS.map((g) => <option key={g}>{g}</option>)}
        </select>
        <input placeholder="Hospital" value={form.hospital} onChange={setField("hospital")} required />
        <input type="number" min="1" max="20" placeholder="Units" value={form.units} onChange={setField("units")} required />
        <select value={form.urgency} onChange={setField("urgency")}>
          {Object.entries(URGENCY_LABELS).map(([value, label]) => (
            <option key={value} value={value}>Urgency {value} - {label}</option>
          ))}
        </select>
        <button className="btn primary" type="submit">Add request</button>
      </form>

      <div className="card">
        <div className="toolbar">
          <h2>Pending requests ({requests.length})</h2>
          <button className="btn primary" onClick={fulfillNext} disabled={requests.length === 0}>
            Fulfil most urgent
          </button>
        </div>
        <p className="muted small-text">Most urgent first (priority queue). Equal urgency: older request first.</p>

        {fulfillResult && (
          <div className={"result " + (fulfillResult.ok ? "ok" : "fail")}>
            <strong>{fulfillResult.message}</strong>
            {fulfillResult.ok && (
              <div>
                {fulfillResult.request.patientName} received {fulfillResult.unitsUsed.length} unit(s) of{" "}
                {fulfillResult.request.bloodGroup} (units #{fulfillResult.unitsUsed.map((u) => u.id).join(", #")}).
              </div>
            )}
            {fulfillResult.skipped.length > 0 && (
              <div>
                Skipped for low stock: {fulfillResult.skipped.map((s) => s.patientName + " (" + s.bloodGroup + ")").join(", ")}
              </div>
            )}
          </div>
        )}

        <div className="table-wrap">
          <table>
            <thead>
              <tr><th>#</th><th>Patient</th><th>Group</th><th>Units</th><th>Hospital</th><th>Urgency</th><th>Requested</th><th></th></tr>
            </thead>
            <tbody>
              {requests.map((r) => (
                <tr key={r.id}>
                  <td>{r.id}</td>
                  <td>{r.patientName}</td>
                  <td><span className="pill group">{r.bloodGroup}</span></td>
                  <td>{r.units}</td>
                  <td>{r.hospital}</td>
                  <td><span className={"pill urgency-" + r.urgency}>{URGENCY_LABELS[r.urgency]}</span></td>
                  <td>{formatDate(r.createdAt)}</td>
                  <td className="actions">
                    <button className="btn small" onClick={() => findDonors(r)}>Find donors</button>
                    <button className="btn small danger" onClick={() => cancel(r.id)}>Cancel</button>
                  </td>
                </tr>
              ))}
              {requests.length === 0 && <tr><td colSpan="8" className="muted">No pending requests.</td></tr>}
            </tbody>
          </table>
        </div>
      </div>

      {donorPanel && (
        <div className="card">
          <div className="toolbar">
            <h2>Compatible donors for {donorPanel.request.patientName} ({donorPanel.request.bloodGroup})</h2>
            <button className="btn small" onClick={() => setDonorPanel(null)}>Close</button>
          </div>
          {donorPanel.donors.length === 0 ? (
            <p className="muted">No eligible compatible donors found.</p>
          ) : (
            <ul className="donor-list">
              {donorPanel.donors.map((d) => (
                <li key={d.id}>
                  <strong>{d.name}</strong> <span className="pill group">{d.bloodGroup}</span> - {d.city} - {d.phone}
                </li>
              ))}
            </ul>
          )}
        </div>
      )}
    </section>
  );
}
