"use strict";

const { z } = require("zod");
const db = require("../db");

const changeSchema = z.object({
  id: z.string().min(1),
  entity: z.string().min(1),
  entity_id: z.string().min(1),
  op: z.enum(["insert", "update", "delete"]),
  payload: z.record(z.any()),
  client_updated_at: z.number().int(),
});

const pushSchema = z.object({
  changes: z.array(changeSchema),
});

function getServerTime() {
  return Date.now();
}

const allowedEntities = new Set([
  "task",
  "task_dependency",
  "calendar_event",
  "reminder",
  "tag",
  "task_tag",
]);

const numberFieldsByEntity = {
  task: [
    "priority",
    "progress",
    "estimate_minutes",
    "actual_minutes",
    "start_at",
    "due_at",
    "created_at",
    "updated_at",
    "deleted",
  ],
  task_dependency: ["created_at", "updated_at", "deleted"],
  calendar_event: ["start_at", "end_at", "all_day", "created_at", "updated_at", "deleted"],
  reminder: ["remind_at", "fired", "created_at", "updated_at", "deleted"],
  tag: ["created_at", "updated_at", "deleted"],
  task_tag: ["created_at", "updated_at", "deleted"],
};

function coerceNumberFields(entity, payload) {
  const fields = numberFieldsByEntity[entity] || [];
  const next = { ...payload };

  for (const field of fields) {
    if (field in next && next[field] !== null) {
      next[field] = Number(next[field]);
    }
  }

  return next;
}

async function upsertEntity(entity, payload, serverUpdatedAt) {
  if (!allowedEntities.has(entity)) {
    throw new Error(`Unsupported entity: ${entity}`);
  }
  const updatedPayload = coerceNumberFields(entity, {
    ...payload,
    updated_at: serverUpdatedAt,
  });
  const fields = Object.keys(updatedPayload);
  const values = fields.map((field) => updatedPayload[field]);
  const fieldIndex = new Map(fields.map((field, index) => [field, index + 1]));

  const columns = fields.map((field) => `"${field}"`).join(", ");
  const placeholders = fields.map((_, index) => `$${index + 1}`).join(", ");
  const updates = fields
    .filter((field) => field !== "id")
    .map((field) => `"${field}" = $${fieldIndex.get(field)}`)
    .join(", ");

  const query = `
    INSERT INTO ${entity} (${columns})
    VALUES (${placeholders})
    ON CONFLICT (id)
    DO UPDATE SET ${updates};
  `;

  await db.query(query, values);
}

async function registerRoutes(app) {
  app.post("/sync/push", async (request) => {
    const deviceId = request.headers["x-device-id"];
    const pairingToken = request.headers["x-pairing-token"];

    if (!deviceId || !pairingToken) {
      return app.httpErrors.badRequest("Missing device headers");
    }

    const parsed = pushSchema.safeParse(request.body);
    if (!parsed.success) {
      return app.httpErrors.badRequest(parsed.error.flatten());
    }

    const serverTime = getServerTime();

    const deviceResult = await db.query(
      "SELECT device_id FROM device WHERE device_id = $1 AND pairing_token = $2",
      [deviceId, pairingToken]
    );

    if (deviceResult.rowCount === 0) {
      return app.httpErrors.unauthorized("Invalid device credentials");
    }

    for (const change of parsed.data.changes) {
      await db.query(
        `
          INSERT INTO change_log (
            id, device_id, entity, entity_id, op, payload_json, client_updated_at, server_updated_at
          ) VALUES ($1, $2, $3, $4, $5, $6, $7, $8)
          ON CONFLICT (id) DO NOTHING;
        `,
        [
          change.id,
          deviceId,
          change.entity,
          change.entity_id,
          change.op,
          change.payload,
          change.client_updated_at,
          serverTime,
        ]
      );

      if (change.op === "delete") {
        const deletedPayload = { ...change.payload, deleted: 1 };
        await upsertEntity(change.entity, deletedPayload, serverTime);
      } else {
        await upsertEntity(change.entity, change.payload, serverTime);
      }
    }

    await db.query("UPDATE device SET last_seen_at = $1 WHERE device_id = $2", [
      serverTime,
      deviceId,
    ]);

    return { ok: true, data: { accepted: parsed.data.changes.length, server_time: serverTime }, error: null };
  });

  app.get("/sync/pull", async (request) => {
    const deviceId = request.headers["x-device-id"];
    const pairingToken = request.headers["x-pairing-token"];
    const since = Number(request.query.since || 0);

    if (!deviceId || !pairingToken) {
      return app.httpErrors.badRequest("Missing device headers");
    }

    const deviceResult = await db.query(
      "SELECT device_id FROM device WHERE device_id = $1 AND pairing_token = $2",
      [deviceId, pairingToken]
    );

    if (deviceResult.rowCount === 0) {
      return app.httpErrors.unauthorized("Invalid device credentials");
    }

    const changesResult = await db.query(
      "SELECT * FROM change_log WHERE server_updated_at > $1 ORDER BY server_updated_at ASC",
      [since]
    );

    const serverTime = getServerTime();

    await db.query("UPDATE device SET last_seen_at = $1 WHERE device_id = $2", [
      serverTime,
      deviceId,
    ]);

    return { ok: true, data: { changes: changesResult.rows, server_time: serverTime }, error: null };
  });

  app.get("/sync/snapshot", async (request) => {
    const deviceId = request.headers["x-device-id"];
    const pairingToken = request.headers["x-pairing-token"];

    if (!deviceId || !pairingToken) {
      return app.httpErrors.badRequest("Missing device headers");
    }

    const deviceResult = await db.query(
      "SELECT device_id FROM device WHERE device_id = $1 AND pairing_token = $2",
      [deviceId, pairingToken]
    );

    if (deviceResult.rowCount === 0) {
      return app.httpErrors.unauthorized("Invalid device credentials");
    }

    const serverTime = getServerTime();

    const [tasks, events, dependencies, tags, taskTags, reminders] = await Promise.all([
      db.query("SELECT * FROM task"),
      db.query("SELECT * FROM calendar_event"),
      db.query("SELECT * FROM task_dependency"),
      db.query("SELECT * FROM tag"),
      db.query("SELECT * FROM task_tag"),
      db.query("SELECT * FROM reminder"),
    ]);

    await db.query("UPDATE device SET last_seen_at = $1 WHERE device_id = $2", [
      serverTime,
      deviceId,
    ]);

    return {
      ok: true,
      data: {
        snapshot: {
          tasks: tasks.rows,
          events: events.rows,
          dependencies: dependencies.rows,
          tags: tags.rows,
          task_tags: taskTags.rows,
          reminders: reminders.rows,
        },
        server_time: serverTime,
      },
      error: null,
    };
  });

  app.get("/sync/status", async () => {
    return { ok: true, data: { server_time: getServerTime(), api_version: "v1" }, error: null };
  });
}

module.exports = registerRoutes;
