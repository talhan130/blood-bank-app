import { useCallback, useEffect, useState } from "react";
import { api } from "./api.js";
import Dashboard from "./components/Dashboard.jsx";
import Donors from "./components/Donors.jsx";
import Inventory from "./components/Inventory.jsx";
import Requests from "./components/Requests.jsx";
import History from "./components/History.jsx";

const TABS = [
  ["dashboard", "Dashboard"],
  ["donors", "Donors"],
  ["inventory", "Blood Stock"],
  ["requests", "Requests"],
  ["history", "History"],
];

export default function App() {
  const [tab, setTab] = useState("dashboard");
  const [online, setOnline] = useState(true);
  const [toast, setToast] = useState(null);

  const checkBackend = useCallback(() => {
    api.health().then(() => setOnline(true)).catch(() => setOnline(false));
  }, []);

  useEffect(checkBackend, [checkBackend]);

  const notify = useCallback((message, type = "success") => {
    setToast({ message, type });
    setTimeout(() => setToast(null), 3500);
  }, []);

  return (
    <div className="app">
      <header className="topbar">
        <h1>🩸 Blood Bank</h1>
        <nav>
          {TABS.map(([key, label]) => (
            <button key={key} className={tab === key ? "tab active" : "tab"} onClick={() => setTab(key)}>
              {label}
            </button>
          ))}
        </nav>
      </header>

      {!online && (
        <div className="banner">
          Backend is not reachable. Start the C++ server (<code>make run</code> in /backend).{" "}
          <button className="btn small" onClick={checkBackend}>Retry</button>
        </div>
      )}

      <main>
        {tab === "dashboard" && <Dashboard notify={notify} />}
        {tab === "donors" && <Donors notify={notify} />}
        {tab === "inventory" && <Inventory notify={notify} />}
        {tab === "requests" && <Requests notify={notify} />}
        {tab === "history" && <History notify={notify} />}
      </main>

      {toast && <div className={"toast " + toast.type}>{toast.message}</div>}
    </div>
  );
}
