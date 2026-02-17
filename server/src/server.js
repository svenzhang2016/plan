"use strict";

const Fastify = require("fastify");
const sensible = require("@fastify/sensible");
const config = require("./config");
const registerPairRoutes = require("./routes/pair");
const registerSyncRoutes = require("./routes/sync");

async function buildServer() {
  const app = Fastify({ logger: true });

  await app.register(sensible);

  app.get("/health", async () => ({ ok: true }));

  await registerPairRoutes(app);
  await registerSyncRoutes(app);

  return app;
}

async function start() {
  const app = await buildServer();
  try {
    await app.listen({ port: config.port, host: "0.0.0.0" });
  } catch (error) {
    app.log.error(error);
    process.exit(1);
  }
}

if (require.main === module) {
  start();
}

module.exports = buildServer;
