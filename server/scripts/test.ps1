$ErrorActionPreference = "Stop"

Write-Host "Pairing device..."
$pair = Invoke-RestMethod -Method Post `
  -Uri "http://localhost:3000/pair" `
  -ContentType "application/json" `
  -Body '{"device_name":"Dev-PC","platform":"windows"}'

$deviceId = $pair.data.device_id
$token = $pair.data.pairing_token

Write-Host "Device ID: $deviceId"
Write-Host "Pairing Token: $token"

Write-Host "Pushing a task change..."
$change = @{
  changes = @(
    @{
      id = "chg_001"
      entity = "task"
      entity_id = "task_001"
      op = "insert"
      payload = @{
        id = "task_001"
        title = "Write report"
        description = "Draft Q1 report"
        status = "todo"
        priority = 1
        progress = 0
        created_at = 0
        updated_at = 0
        deleted = 0
      }
      client_updated_at = [int64]([DateTimeOffset]::Now.ToUnixTimeMilliseconds())
    }
  )
} | ConvertTo-Json -Depth 6

$push = Invoke-RestMethod -Method Post `
  -Uri "http://localhost:3000/sync/push" `
  -Headers @{ "X-Device-Id" = $deviceId; "X-Pairing-Token" = $token } `
  -ContentType "application/json" `
  -Body $change

Write-Host "Push response:" ($push | ConvertTo-Json -Depth 6)

Write-Host "Pulling changes..."
$pull = Invoke-RestMethod -Method Get `
  -Uri "http://localhost:3000/sync/pull?since=0" `
  -Headers @{ "X-Device-Id" = $deviceId; "X-Pairing-Token" = $token }

Write-Host "Pull response:" ($pull | ConvertTo-Json -Depth 6)

Write-Host "Fetching snapshot..."
$snapshot = Invoke-RestMethod -Method Get `
  -Uri "http://localhost:3000/sync/snapshot" `
  -Headers @{ "X-Device-Id" = $deviceId; "X-Pairing-Token" = $token }

Write-Host "Snapshot response:" ($snapshot | ConvertTo-Json -Depth 6)
