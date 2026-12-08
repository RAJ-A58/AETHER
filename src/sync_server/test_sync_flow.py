"""
Automated verification test for DhvaniPay Bank Merkle Sync Server.
Tests:
  1. Valid offline batch sync (3 receipts -> Merkle verified -> ₹200 settled)
  2. Tampered Merkle root rejection (400 MERKLE_MISMATCH)
  3. Cross-merchant double-spend detection & wallet freeze
"""

import json
import os
import sys
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(__file__))
from bank_sync_server import compute_merkle_root

BASE_URL = os.environ.get("DHVANIPAY_URL", "http://127.0.0.1:5055")


def post_json(path: str, data: dict):
    req = urllib.request.Request(
        f"{BASE_URL}{path}",
        data=json.dumps(data).encode("utf-8"),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read().decode("utf-8"))


def main():
    # Reset state first
    status, _ = post_json("/api/reset", {})
    assert status == 200, f"Reset failed: {status}"

    # 1. Valid batch at Merchant 01
    receipts_m1 = [
        {"seq_merchant": 1, "payer_id": "BIO_FINGER_12", "seq_payer": 142, "amount": 50, "auth_type": "R307", "challenge": "A7F2"},
        {"seq_merchant": 2, "payer_id": "BIO_FINGER_05", "seq_payer": 88, "amount": 120, "auth_type": "R307", "challenge": "3C91"},
        {"seq_merchant": 3, "payer_id": "PIN_9823", "seq_payer": 19, "amount": 30, "auth_type": "PIN", "challenge": "7E10"},
    ]
    root_m1 = compute_merkle_root(receipts_m1)
    status, res = post_json("/api/sync", {"merchant_id": "KIRANA_NAGPUR_01", "merkle_root": root_m1, "receipts": receipts_m1})
    assert status == 200 and res["status"] == "VERIFIED" and res["settled_inr"] == 200, f"Test 1 failed: {status} {res}"
    print("[PASS] Test 1: Valid Merkle batch verified & ₹200 settled for KIRANA_NAGPUR_01")

    # 2. Tampered Merkle root
    status, res = post_json("/api/sync", {"merchant_id": "KIRANA_NAGPUR_01", "merkle_root": "deadbeef" * 8, "receipts": receipts_m1})
    assert status == 400 and res["reason"] == "MERKLE_MISMATCH", f"Test 2 failed: {status} {res}"
    print("[PASS] Test 2: Tampered Merkle root rejected (400 MERKLE_MISMATCH)")

    # 3. Cross-merchant double-spend attempt (same BIO_FINGER_12 seq 142 at Merchant 02)
    receipts_m2 = [
        {"seq_merchant": 1, "payer_id": "BIO_FINGER_12", "seq_payer": 142, "amount": 50, "auth_type": "R307", "challenge": "B104"},
    ]
    root_m2 = compute_merkle_root(receipts_m2)
    status, res = post_json("/api/sync", {"merchant_id": "MANDI_STALL_02", "merkle_root": root_m2, "receipts": receipts_m2})
    assert status == 200 and res["status"] == "VERIFIED_WITH_CLAWBACK" and res["settled_inr"] == 0, f"Test 3 failed: {status} {res}"
    assert "BIO_FINGER_12:142" in res["flagged_double_spends"], f"Test 3 missing flag: {res}"
    print("[PASS] Test 3: Cross-merchant double-spend caught (BIO_FINGER_12:142 frozen, ₹0 settled)")

    print("\nALL 3 BANK SYNC TESTS PASSED!")


if __name__ == "__main__":
    main()
