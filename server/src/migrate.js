"use strict";

const fs = require("fs");
const path = require("path");
const db = require("./db");

const migrationsDir = path.resolve(__dirname, "migrations");

async function ensureMigrationsTable() {
  await db.query(`
    CREATE TABLE IF NOT EXISTS migrations (
      id SERIAL PRIMARY KEY,
      filename TEXT NOT NULL UNIQUE,
      applied_at BIGINT NOT NULL
    );
  `);
}

async function getAppliedMigrations() {
  const result = await db.query("SELECT filename FROM migrations");
  return new Set(result.rows.map((row) => row.filename));
}

async function applyMigration(filename) {
  const filePath = path.join(migrationsDir, filename);
  const sql = fs.readFileSync(filePath, "utf8");
  await db.query(sql);
  await db.query("INSERT INTO migrations (filename, applied_at) VALUES ($1, $2)", [
    filename,
    Date.now(),
  ]);
}

async function run() {
  await ensureMigrationsTable();
  const applied = await getAppliedMigrations();
  const files = fs.readdirSync(migrationsDir).sort();

  for (const file of files) {
    if (file.endsWith(".sql") && !applied.has(file)) {
      await applyMigration(file);
      console.log(`Applied migration: ${file}`);
    }
  }
}

run()
  .then(() => db.close())
  .catch((error) => {
    console.error(error);
    return db.close().finally(() => process.exit(1));
  });
