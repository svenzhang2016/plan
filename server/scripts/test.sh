#!/usr/bin/env bash
set -euo pipefail

echo "Pairing device..."
PAIR_RESPONSE=$(curl -s -X POST "http://localhost:3000/pair" \
  -H "Content-Type: application/json" \
  -d '{"device_name":"Dev-PC","platform":"windows"}')

DEVICE_ID=$(echo "$PAIR_RESPONSE" | python -c "import sys, json; print(json.load(sys.stdin)['data']['device_id'])")
PAIRING_TOKEN=$(echo "$PAIR_RESPONSE" | python -c "import sys, json; print(json.load(sys.stdin)['data']['pairing_token'])")

echo "Device ID: $DEVICE_ID"
echo "Pairing Token: $PAIRING_TOKEN"

echo "Pushing a task change..."
PUSH_PAYLOAD=$(python - <<'PY'
import json, time
payload = {
    "changes": [
        {
            "id": "chg_001",
            "entity": "task",
            "entity_id": "task_001",
            "op": "insert",
            "payload": {
                "id": "task_001",
                "title": "Write report",
                "description": "Draft Q1 report",
                "status": "todo",
                "priority": 1,
                "progress": 0,
                "created_at": 0,
                "updated_at": 0,
                "deleted": 0,
            },
            "client_updated_at": int(time.time() * 1000),
        }
    ]
}
print(json.dumps(payload))
PY
)

curl -s -X POST "http://localhost:3000/sync/push" \
  -H "Content-Type: application/json" \
  -H "X-Device-Id: $DEVICE_ID" \
  -H "X-Pairing-Token: $PAIRING_TOKEN" \
  -d "$PUSH_PAYLOAD" | python -m json.tool

echo "Pulling changes..."
curl -s "http://localhost:3000/sync/pull?since=0" \
  -H "X-Device-Id: $DEVICE_ID" \
  -H "X-Pairing-Token: $PAIRING_TOKEN" | python -m json.tool

echo "Fetching snapshot..."
curl -s "http://localhost:3000/sync/snapshot" \
  -H "X-Device-Id: $DEVICE_ID" \
  -H "X-Pairing-Token: $PAIRING_TOKEN" | python -m json.tool
