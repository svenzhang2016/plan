"use strict";

const crypto = require("crypto");
const { z } = require("zod");
const db = require("../db");

const pairSchema = z.object({
  device_name: z.string().min(1),
  platform: z.string().min(1),
});

function generateId(prefix) {
  return `${prefix}_${crypto.randomBytes(8).toString("hex")}`;
}

function getServerTime() {
  return Date.now();
}

async function registerRoutes(app) {
  app.post("/pair", async (request) => {
    const parsed = pairSchema.safeParse(request.body);
    if (!parsed.success) {
      return app.httpErrors.badRequest(parsed.error.flatten());
    }

    const serverTime = getServerTime();
    const deviceId = generateId("dev");
    const pairingToken = generateId("pt");

    await db.query(
      `
        INSERT INTO device (device_id, device_name, platform, pairing_token, paired_at, last_seen_at)
        VALUES ($1, $2, $3, $4, $5, $6)
      `,
      [deviceId, parsed.data.device_name, parsed.data.platform, pairingToken, serverTime, serverTime]
    );

    return {
      ok: true,
      data: {
        device_id: deviceId,
        pairing_token: pairingToken,
        server_time: serverTime,
      },
      error: null,
    };
  });
}

module.exports = registerRoutes;
