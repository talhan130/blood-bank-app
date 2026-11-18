export const BLOOD_GROUPS = ["A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"];

export const URGENCY_LABELS = {
  1: "Low",
  2: "Normal",
  3: "High",
  4: "Urgent",
  5: "Critical",
};

export function formatDate(unixSeconds) {
  return new Date(unixSeconds * 1000).toLocaleString();
}
