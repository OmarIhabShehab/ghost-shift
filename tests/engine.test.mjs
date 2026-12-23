// Checks the browser version against results written by the C++ program (see make_cases.cpp).
// Run with: node --test tests/engine.test.mjs
import { readFileSync } from "node:fs";
import test from "node:test";
import { checkDecisions, checkSchedules, checkShifts } from "./checks.mjs";

const cases = JSON.parse(readFileSync(new URL("cases.json", import.meta.url), "utf8"));

test("schedules match the C++ program", () => console.log(checkSchedules(cases)));
test("ready queue, reasons and event log match the C++ program", () => console.log(checkDecisions(cases)));
test("whole shifts match the C++ game", () => console.log(checkShifts(cases)));
