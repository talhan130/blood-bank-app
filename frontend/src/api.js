// api.js - the ONLY place where the frontend talks to the C++ backend (via fetch)
// Dev (npm run dev): backend on localhost:8080. Production build: backend serves the site itself, so "/api" works.
const BASE = import.meta.env.VITE_API_URL || (import.meta.env.DEV ? "http://localhost:8080/api" : "/api");

async function request(path, options = {}) {
  let res;
  try {
    res = await fetch(BASE + path, {
      headers: { "Content-Type": "application/json" },
      ...options,
    });
  } catch {
    throw new Error("Cannot reach the backend. Is the C++ server running on " + BASE + " ?");
  }
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(data.error || "Request failed (" + res.status + ")");
  return data;
}

const query = (params) => {
  const q = new URLSearchParams(Object.entries(params).filter(([, v]) => v));
  return q.toString() ? "?" + q.toString() : "";
};

const post = (path, body) => request(path, { method: "POST", body: JSON.stringify(body) });

export const api = {
  health: () => request("/health"),
  stats: () => request("/stats"),

  getDonors: (params = {}) => request("/donors" + query(params)),
  addDonor: (donor) => post("/donors", donor),
  deleteDonor: (id) => request("/donors/" + id, { method: "DELETE" }),
  compatibleDonors: (group) => request("/compatible-donors" + query({ group })),

  getInventory: (params = {}) => request("/inventory" + query(params)),
  stockSummary: () => request("/inventory/summary"),
  addUnit: (unit) => post("/inventory", unit),
  removeUnit: (id) => request("/inventory/" + id, { method: "DELETE" }),
  removeExpired: () => post("/inventory/remove-expired", {}),

  getRequests: () => request("/requests"),
  addRequest: (r) => post("/requests", r),
  cancelRequest: (id) => request("/requests/" + id, { method: "DELETE" }),
  fulfillNext: () => post("/requests/fulfill-next", {}),

  getHistory: () => request("/history"),
};
