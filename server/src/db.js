"use strict";

const { Pool } = require("pg");
const config = require("./config");

const pool = new Pool({
  connectionString: config.databaseUrl,
});

async function query(text, params) {
  const result = await pool.query(text, params);
  return result;
}

async function close() {
  await pool.end();
}

module.exports = {
  pool,
  query,
  close,
};
