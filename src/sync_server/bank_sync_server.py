"""
DhvaniPay Local Bank / RBI e-Rupee (CBDC) Batch Sync Server
-----------------------------------------------------------
Zero-dependency Python 3 server (uses stdlib only).
Receives <2 KB Merkle batch proofs from ESP32 Micro-POS terminals,
verifies SHA-256 Merkle root integrity, detects cross-merchant
double-spends via (payer_id, seq_payer), and renders a live dashboard.

Run:
    python src/sync_server/bank_sync_server.py
Then open:
    http://localhost:5055
"""

import hashlib
import json
import os
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HOST = "0.0.0.0"
PORT = int(os.environ.get("DHVANIPAY_PORT", "5055"))

# In-memory bank state for Stage 2 prototype & CiiA-6 demo
BANK_STATE = {
    "merchants": {},          # merchant_id -> total_settled_inr
    "spent_tokens": {},       # "payer_id:seq_payer" -> first_merchant_id
    "frozen_payers": set(),   # payer_ids caught double-spending
    "batches": [],            # recent batch sync logs
    "alerts": [],             # double-spend / integrity alerts
}


def hash_receipt(r: dict) -> str:
    """Canonical SHA-256 leaf hash for a single offline receipt."""
    canonical = f"{r['seq_merchant']}|{r['payer_id']}|{r['seq_payer']}|{r['amount']}|{r['auth_type']}|{r['challenge']}"
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def compute_merkle_root(receipts: list) -> str:
    """Compute SHA-256 Merkle root over a list of receipt dicts."""
    if not receipts:
        return hashlib.sha256(b"EMPTY").hexdigest()
    level = [hash_receipt(r) for r in receipts]
    while len(level) > 1:
        if len(level) % 2 == 1:
            level.append(level[-1])
        next_level = []
        for i in range(0, len(level), 2):
            combined = (level[i] + level[i + 1]).encode("utf-8")
            next_level.append(hashlib.sha256(combined).hexdigest())
        level = next_level
    return level[0]


DASHBOARD_HTML = """<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>DhvaniPay — RBI e₹ Batch Settlement & Fraud Monitor</title>
  <style>
    * { box-sizing: border-box; font-family: system-ui, -apple-system, sans-serif; }
    body { background: #0b1120; color: #f8fafc; margin: 0; padding: 24px; }
    .wrap { max-width: 1020px; margin: 0 auto; }
    .top { display: flex; justify-content: space-between; align-items: center; border-bottom: 1px solid #1e293b; padding-bottom: 14px; margin-bottom: 18px; }
    .badge { background: #064e3b; color: #34d399; padding: 4px 10px; border-radius: 999px; font-size: 11px; font-weight: 700; letter-spacing: 0.6px; }
    h1 { margin: 6px 0 2px; font-size: 22px; }
    .sub { color: #94a3b8; font-size: 13px; margin: 0; }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 14px; margin-bottom: 18px; }
    .card { background: #111827; border: 1px solid #1f2937; border-radius: 10px; padding: 14px 16px; }
    .lbl { font-size: 11.5px; color: #94a3b8; text-transform: uppercase; letter-spacing: 0.5px; }
    .val { font-size: 26px; font-weight: 800; color: #34d399; margin-top: 4px; }
    .val.warn { color: #f87171; }
    .panel { background: #111827; border: 1px solid #1f2937; border-radius: 10px; padding: 16px; margin-bottom: 16px; }
    h2 { margin: 0 0 10px; font-size: 15px; color: #e2e8f0; }
    table { width: 100%; border-collapse: collapse; font-size: 13px; }
    th, td { text-align: left; padding: 8px 10px; border-bottom: 1px solid #1f2937; }
    th { color: #94a3b8; font-weight: 600; font-size: 12px; }
    .ok { color: #34d399; font-weight: 700; }
    .err { color: #f87171; font-weight: 700; }
    .mono { font-family: monospace; font-size: 12px; color: #38bdf8; }
    button { background: #1e293b; color: #cbd5e1; border: 1px solid #334155; padding: 8px 12px; border-radius: 8px; cursor: pointer; font-weight: 600; }
    button:hover { background: #334155; }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="top">
      <div>
        <span class="badge">DHVANIPAY · RBI e₹ BATCH SETTLEMENT GATEWAY</span>
        <h1>Offline Merkle Sync &amp; Double-Spend Monitor</h1>
        <p class="sub">Auto-refreshes every 2s · Verifies SHA-256 Merkle proofs &amp; cross-merchant biometric claims</p>
      </div>
      <button onclick="resetDemo()">Reset Demo State</button>
    </div>

    <div class="grid">
      <div class="card"><div class="lbl">Total Settled Volume</div><div class="val" id="totalInr">₹0</div></div>
      <div class="card"><div class="lbl">Verified Sync Batches</div><div class="val" id="batchCount">0</div></div>
      <div class="card"><div class="lbl">Double-Spend Alerts</div><div class="val warn" id="alertCount">0</div></div>
    </div>

    <div class="panel">
      <h2>Merchant Balances</h2>
      <table>
        <thead><tr><th>Merchant ID</th><th>Settled Offline Balance</th></tr></thead>
        <tbody id="merchantRows"><tr><td colspan="2" style="color:#64748b">Waiting for ESP32 '#' batch sync...</td></tr></tbody>
      </table>
    </div>

    <div class="panel">
      <h2>Fraud &amp; Integrity Alerts</h2>
      <table>
        <thead><tr><th>Time</th><th>Type</th><th>Details</th></tr></thead>
        <tbody id="alertRows"><tr><td colspan="3" style="color:#64748b">No fraud or double-spend alerts.</td></tr></tbody>
      </table>
    </div>

    <div class="panel">
      <h2>Recent Batch Sync Logs</h2>
      <table>
        <thead><tr><th>Time</th><th>Merchant</th><th>Receipts</th><th>Settled</th><th>Merkle Root (SHA-256)</th><th>Status</th></tr></thead>
        <tbody id="batchRows"><tr><td colspan="6" style="color:#64748b">No batches synced yet.</td></tr></tbody>
      </table>
    </div>
  </div>

  <script>
    async function refresh() {
      const res = await fetch('/api/state');
      const data = await res.json();
      const total = Object.values(data.merchants).reduce((a, b) => a + b, 0);
      document.getElementById('totalInr').textContent = '₹' + total.toLocaleString('en-IN');
      document.getElementById('batchCount').textContent = data.batches.length;
      document.getElementById('alertCount').textContent = data.alerts.length;

      const mEntries = Object.entries(data.merchants);
      document.getElementById('merchantRows').innerHTML = mEntries.length
        ? mEntries.map(([m, v]) => `<tr><td><b>${m}</b></td><td class="ok">₹${v.toLocaleString('en-IN')}</td></tr>`).join('')
        : '<tr><td colspan="2" style="color:#64748b">Waiting for ESP32 \'#\' batch sync...</td></tr>';

      document.getElementById('alertRows').innerHTML = data.alerts.length
        ? data.alerts.slice().reverse().map(a => `<tr><td>${a.time}</td><td class="err">${a.type}</td><td>${a.detail}</td></tr>`).join('')
        : '<tr><td colspan="3" style="color:#64748b">No fraud or double-spend alerts.</td></tr>';

      document.getElementById('batchRows').innerHTML = data.batches.length
        ? data.batches.slice().reverse().map(b => `<tr><td>${b.time}</td><td>${b.merchant_id}</td><td>${b.count}</td><td>₹${b.settled_inr}</td><td class="mono">${b.merkle_root.slice(0,16)}...</td><td class="${b.status==='VERIFIED'?'ok':'err'}">${b.status}</td></tr>`).join('')
        : '<tr><td colspan="6" style="color:#64748b">No batches synced yet.</td></tr>';
    }
    async function resetDemo() {
      await fetch('/api/reset', { method: 'POST' });
      refresh();
    }
    refresh();
    setInterval(refresh, 2000);
  </script>
</body>
</html>
"""


class DhvaniPaySyncHandler(BaseHTTPRequestHandler):
    def _send_json(self, code: int, payload: dict):
        body = json.dumps(payload).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, format, *args):
        return  # keep console clean

    def do_GET(self):
        if self.path == "/" or self.path == "/index.html":
            body = DASHBOARD_HTML.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/api/state":
            self._send_json(200, {
                "merchants": BANK_STATE["merchants"],
                "frozen_payers": sorted(BANK_STATE["frozen_payers"]),
                "batches": BANK_STATE["batches"],
                "alerts": BANK_STATE["alerts"],
            })
        else:
            self._send_json(404, {"error": "Not found"})

    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"

        if self.path == "/api/reset":
            BANK_STATE["merchants"].clear()
            BANK_STATE["spent_tokens"].clear()
            BANK_STATE["frozen_payers"].clear()
            BANK_STATE["batches"].clear()
            BANK_STATE["alerts"].clear()
            self._send_json(200, {"status": "reset"})
            return

        if self.path != "/api/sync":
            self._send_json(404, {"error": "Not found"})
            return

        try:
            data = json.loads(raw.decode("utf-8"))
        except json.JSONDecodeError:
            self._send_json(400, {"error": "Invalid JSON"})
            return

        merchant_id = data.get("merchant_id", "MERCHANT_01")
        claimed_root = data.get("merkle_root", "")
        receipts = data.get("receipts", [])
        now = datetime.now().strftime("%H:%M:%S")

        expected_root = compute_merkle_root(receipts)
        if claimed_root != expected_root:
            BANK_STATE["alerts"].append({
                "time": now,
                "type": "MERKLE_MISMATCH",
                "detail": f"{merchant_id} sent invalid Merkle root (tampered ledger rejected).",
            })
            BANK_STATE["batches"].append({
                "time": now, "merchant_id": merchant_id, "count": len(receipts),
                "settled_inr": 0, "merkle_root": claimed_root or "INVALID", "status": "REJECTED"
            })
            self._send_json(400, {"status": "REJECTED", "reason": "MERKLE_MISMATCH", "expected": expected_root})
            return

        settled_inr = 0
        flagged = []
        for r in receipts:
            token_key = f"{r['payer_id']}:{r['seq_payer']}"
            if token_key in BANK_STATE["spent_tokens"]:
                orig_merchant = BANK_STATE["spent_tokens"][token_key]
                BANK_STATE["frozen_payers"].add(r["payer_id"])
                BANK_STATE["alerts"].append({
                    "time": now,
                    "type": "DOUBLE_SPEND_CLAWBACK",
                    "detail": (
                        f"Payer {r['payer_id']} reused seq #{r['seq_payer']} "
                        f"at {merchant_id} (already spent at {orig_merchant}). "
                        f"Wallet frozen & ₹{r['amount']} clawback triggered."
                    ),
                })
                flagged.append(token_key)
            else:
                BANK_STATE["spent_tokens"][token_key] = merchant_id
                settled_inr += int(r["amount"])

        BANK_STATE["merchants"][merchant_id] = BANK_STATE["merchants"].get(merchant_id, 0) + settled_inr
        status = "VERIFIED_WITH_CLAWBACK" if flagged else "VERIFIED"
        BANK_STATE["batches"].append({
            "time": now,
            "merchant_id": merchant_id,
            "count": len(receipts),
            "settled_inr": settled_inr,
            "merkle_root": expected_root,
            "status": status,
        })

        self._send_json(200, {
            "status": status,
            "settled_inr": settled_inr,
            "merchant_balance": BANK_STATE["merchants"][merchant_id],
            "flagged_double_spends": flagged,
            "merkle_root": expected_root,
        })


if __name__ == "__main__":
    server = ThreadingHTTPServer((HOST, PORT), DhvaniPaySyncHandler)
    print(f"DhvaniPay Bank Sync Server running at http://localhost:{PORT}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.server_close()
