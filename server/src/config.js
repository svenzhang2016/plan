"use strict";

const path = require("path");
const { z } = require("zod");

require("dotenv").config({ path: path.resolve(process.cwd(), ".env") });

const envSchema = z.object({
  PORT: z.coerce.number().int().positive().default(3000),
  DATABASE_URL: z.string().min(1, "DATABASE_URL is required"),
  API_VERSION: z.string().default("v1"),
});

const parsed = envSchema.safeParse(process.env);

if (!parsed.success) {
  const issues = parsed.error.issues
    .map((issue) => {
      const key = issue.path.length ? issue.path.join(".") : "env";
      return `${key}: ${issue.message}`;
    })
    .join("; ");
  throw new Error(`Invalid environment: ${issues}`);
}

const { PORT, DATABASE_URL, API_VERSION } = parsed.data;

module.exports = {
  port: PORT,
  databaseUrl: DATABASE_URL,
  apiVersion: API_VERSION,
};
