import { useCallback, useEffect, useState } from "react";
import { api } from "../api.js";
import { BLOOD_GROUPS } from "../constants.js";

const EMPTY_FORM = { name: "", age: "", bloodGroup: "O+", phone: "", city: "", lastDonation: "" };

export default function Donors({ notify }) {
  const [donors, setDonors] = useState([]);
  const [filters, setFilters] = useState({ group: "", city: "", sort: "id" });
  const [form, setForm] = useState(EMPTY_FORM);

  const load = useCallback(() => {
    api.getDonors(filters).then(setDonors).catch((e) => notify(e.message, "error"));
  }, [filters, notify]);

  useEffect(load, [load]);

  const setField = (key) => (e) => setForm({ ...form, [key]: e.target.value });

  const submit = async (e) => {
    e.preventDefault();
    try {
      await api.addDonor({ ...form, age: Number(form.age) });
      notify("Donor added");
      setForm(EMPTY_FORM);
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  const remove = async (donor) => {
    if (!window.confirm("Delete donor " + donor.name + "?")) return;
    try {
      await api.deleteDonor(donor.id);
      notify("Donor deleted");
      load();
    } catch (err) {
      notify(err.message, "error");
    }
  };

  return (
    <section>
      <form className="card form-grid" onSubmit={submit}>
        <h2>Add donor</h2>
        <input placeholder="Full name" value={form.name} onChange={setField("name")} required />
        <input type="number" placeholder="Age (18-65)" value={form.age} onChange={setField("age")} required />
        <select value={form.bloodGroup} onChange={setField("bloodGroup")}>
          {BLOOD_GROUPS.map((g) => <option key={g}>{g}</option>)}
        </select>
        <input placeholder="Phone" value={form.phone} onChange={setField("phone")} required />
        <input placeholder="City" value={form.city} onChange={setField("city")} required />
        <label className="field-label">
          Last donation (optional)
          <input type="date" value={form.lastDonation} onChange={setField("lastDonation")} />
        </label>
        <button className="btn primary" type="submit">Add donor</button>
      </form>

      <div className="card">
        <div className="toolbar">
          <h2>Donors ({donors.length})</h2>
          <select value={filters.group} onChange={(e) => setFilters({ ...filters, group: e.target.value })}>
            <option value="">All groups</option>
            {BLOOD_GROUPS.map((g) => <option key={g}>{g}</option>)}
          </select>
          <input
            placeholder="Filter by city"
            value={filters.city}
            onChange={(e) => setFilters({ ...filters, city: e.target.value })}
          />
          <select value={filters.sort} onChange={(e) => setFilters({ ...filters, sort: e.target.value })}>
            <option value="id">Sort: newest ID</option>
            <option value="name">Sort: name</option>
            <option value="age">Sort: age</option>
            <option value="bloodGroup">Sort: blood group</option>
          </select>
        </div>

        <div className="table-wrap">
          <table>
            <thead>
              <tr><th>ID</th><th>Name</th><th>Group</th><th>Age</th><th>City</th><th>Phone</th><th>Can donate?</th><th></th></tr>
            </thead>
            <tbody>
              {donors.map((d) => (
                <tr key={d.id}>
                  <td>{d.id}</td>
                  <td>{d.name}</td>
                  <td><span className="pill group">{d.bloodGroup}</span></td>
                  <td>{d.age}</td>
                  <td>{d.city}</td>
                  <td>{d.phone}</td>
                  <td>{d.eligible ? <span className="pill ok">Eligible</span> : <span className="pill warn">Wait 90 days</span>}</td>
                  <td><button className="btn small danger" onClick={() => remove(d)}>Delete</button></td>
                </tr>
              ))}
              {donors.length === 0 && <tr><td colSpan="8" className="muted">No donors found.</td></tr>}
            </tbody>
          </table>
        </div>
      </div>
    </section>
  );
}
