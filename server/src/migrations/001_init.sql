-- Devices
CREATE TABLE IF NOT EXISTS device (
  device_id TEXT PRIMARY KEY,
  device_name TEXT NOT NULL,
  platform TEXT NOT NULL,
  pairing_token TEXT NOT NULL,
  paired_at BIGINT NOT NULL,
  last_seen_at BIGINT NOT NULL
);

-- Tasks
CREATE TABLE IF NOT EXISTS task (
  id TEXT PRIMARY KEY,
  title TEXT NOT NULL,
  description TEXT,
  status TEXT NOT NULL,
  priority INTEGER NOT NULL DEFAULT 0,
  start_at BIGINT,
  due_at BIGINT,
  estimate_minutes INTEGER,
  actual_minutes INTEGER,
  progress INTEGER NOT NULL DEFAULT 0,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0
);

-- Task dependencies
CREATE TABLE IF NOT EXISTS task_dependency (
  id TEXT PRIMARY KEY,
  task_id TEXT NOT NULL,
  depends_on_task_id TEXT NOT NULL,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0
);

-- Calendar events
CREATE TABLE IF NOT EXISTS calendar_event (
  id TEXT PRIMARY KEY,
  task_id TEXT,
  title TEXT NOT NULL,
  start_at BIGINT NOT NULL,
  end_at BIGINT NOT NULL,
  all_day INTEGER NOT NULL DEFAULT 0,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0
);

-- Reminders
CREATE TABLE IF NOT EXISTS reminder (
  id TEXT PRIMARY KEY,
  target_type TEXT NOT NULL,
  target_id TEXT NOT NULL,
  remind_at BIGINT NOT NULL,
  fired INTEGER NOT NULL DEFAULT 0,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0
);

-- Tags
CREATE TABLE IF NOT EXISTS tag (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL UNIQUE,
  color TEXT,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0
);

-- Task tags
CREATE TABLE IF NOT EXISTS task_tag (
  task_id TEXT NOT NULL,
  tag_id TEXT NOT NULL,
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0,
  PRIMARY KEY (task_id, tag_id)
);

-- Change log
CREATE TABLE IF NOT EXISTS change_log (
  id TEXT PRIMARY KEY,
  device_id TEXT NOT NULL,
  entity TEXT NOT NULL,
  entity_id TEXT NOT NULL,
  op TEXT NOT NULL,
  payload_json JSONB NOT NULL,
  client_updated_at BIGINT NOT NULL,
  server_updated_at BIGINT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_change_log_server_updated_at ON change_log(server_updated_at);
CREATE INDEX IF NOT EXISTS idx_change_log_entity_id ON change_log(entity_id);
CREATE INDEX IF NOT EXISTS idx_task_updated_at ON task(updated_at);
CREATE INDEX IF NOT EXISTS idx_event_updated_at ON calendar_event(updated_at);
