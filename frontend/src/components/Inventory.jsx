import { useCallback, useEffect, useState } from "react";
import { api } from "../api.js";
import { BLOOD_GROUPS } from "../constants.js";

const EMPTY_FORM = { bloodGroup: "O+", quantityMl: 450, expiryDate: "" };

// "YYYY-MM-DD" strings compare correctly as text
const isoDate = (offsetDays) => new Date(Date.now() + offsetDays * 86400000).toISOString().slice(0, 10);

export default function Inventory({ notify }) {
  const [units, setUnits] = useState([]);
  const [group, setGroup] = useState("");
  const [form, setForm] = useState(EMPTY_FORM);

  const load = useCallback(() => {
    api.getInventory({ group }).then(setUnits).catch((e) => notify(e.message, "error"));
  }, [group, notify]);

  useEffect(load, [load]);

  const setField = (key) => (e) => setForm({ ...form, [key]: e.target.value });

  const submit = async (e) => {
    e.preventDefault();
    try {
      await api.addUnit({ ...form, quantityMl: Number(form.quantityMl) });
      notify("Blood unit added");
      setForm(EMPTY_FORM);
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const remove = async (id) => {
    try {
      await api.removeUnit(id);
      notify("Blood unit removed");
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const removeExpired = async () => {
    try {
      const { removed } = await api.removeExpired();
      notify(removed + " expired unit(s) removed");
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const soon = isoDate(7);
  const today = isoDate(0);

  return (
    <section>
      <form className="card form-grid" onSubmit={submit}>
        <h2>Add blood unit</h2>
        <select value={form.bloodGroup} onChange={setField("bloodGroup")}>
          {BLOOD_GROUPS.map((g) => <option key={g}>{g}</option>)}
        </select>
        <input type="number" placeholder="Quantity (ml)" value={form.quantityMl} onChange={setField("quantityMl")} required />
        <label className="field-label">
          Expiry date
          <input type="date" value={form.expiryDate} onChange={setField("expiryDate")} required />
        </label>
        <button className="btn primary" type="submit">Add unit</button>
      </form>

      <div className="card">
        <div className="toolbar">
          <h2>Stock ({units.length})</h2>
          <select value={group} onChange={(e) => setGroup(e.target.value)}>
            <option value="">All groups</option>
            {BLOOD_GROUPS.map((g) => <option key={g}>{g}</option>)}
          </select>
          <button className="btn" onClick={removeExpired}>Remove expired</button>
        </div>
        <p className="muted small-text">Sorted by expiry date: the oldest unit is used first.</p>

        <div className="table-wrap">
          <table>
            <thead>
              <tr><th>ID</th><th>Group</th><th>Quantity</th><th>Expiry</th><th></th></tr>
            </thead>
            <tbody>
              {units.map((u) => (
                <tr key={u.id}>
                  <td>{u.id}</td>
                  <td><span className="pill group">{u.bloodGroup}</span></td>
                  <td>{u.quantityMl} ml</td>
                  <td>
                    {u.expiryDate}{" "}
                    {u.expiryDate < today && <span className="pill warn">Expired</span>}
                    {u.expiryDate >= today && u.expiryDate <= soon && <span className="pill warn">Expires soon</span>}
                  </td>
                  <td><button className="btn small danger" onClick={() => remove(u.id)}>Remove</button></td>
                </tr>
              ))}
              {units.length === 0 && <tr><td colSpan="5" className="muted">No blood units in stock.</td></tr>}
            </tbody>
          </table>
        </div>
      </div>
    </section>
  );
}
