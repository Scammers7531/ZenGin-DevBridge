// Summarizes repeated trials without mixing builds, matrices or attempts.
// Input: JSON lines, one record per attempt:
//   {"dll_sha256","matrix_sha256","scenario","session","attempt","status","reason","retry_reason"?}
// The first attempt is the result of a scenario. Later attempts are listed next to it with the
// reason for repeating, and never replace it. The tool refuses input it cannot attribute.
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';

export const statuses = ['PASS', 'FAIL', 'PARTIAL', 'ERROR', 'NOT RUN'];

export function summarize(records) {
  const groups = new Map();
  records.forEach((record, index) => {
    const where = `record ${index + 1}`;
    for (const key of ['dll_sha256', 'matrix_sha256', 'scenario', 'session', 'status'])
      if (typeof record[key] !== 'string' || !record[key]) throw new Error(`${where}: missing ${key}`);
    for (const key of ['dll_sha256', 'matrix_sha256'])
      if (!/^[A-F0-9]{64}$/.test(record[key])) throw new Error(`${where}: ${key} is not an upper-case SHA-256`);
    if (!statuses.includes(record.status)) throw new Error(`${where}: unknown status ${record.status}`);
    if (!Number.isInteger(record.attempt) || record.attempt < 1) throw new Error(`${where}: attempt must be a positive integer`);
    if (record.attempt > 1 && !record.retry_reason) throw new Error(`${where}: a repeated attempt needs retry_reason`);
    const id = `${record.dll_sha256}/${record.matrix_sha256}`;
    if (!groups.has(id)) groups.set(id, { dll_sha256: record.dll_sha256, matrix_sha256: record.matrix_sha256, scenarios: new Map() });
    const scenarios = groups.get(id).scenarios;
    if (!scenarios.has(record.scenario)) scenarios.set(record.scenario, []);
    scenarios.get(record.scenario).push(record);
  });
  const count = (list) => Object.fromEntries(statuses.map((status) => [status, list.filter((item) => item.status === status).length]));
  return [...groups.values()].map(({ scenarios, ...group }) => {
    const first = [], last = [], repeated = [];
    for (const [scenario, attempts] of scenarios) {
      attempts.sort((a, b) => a.attempt - b.attempt);
      attempts.forEach((item, index) => {
        if (item.attempt !== index + 1) throw new Error(`${scenario}: attempts are not numbered 1..n without gaps or duplicates`);
      });
      first.push(attempts[0]);
      last.push(attempts.at(-1));
      if (attempts.length > 1) repeated.push({ scenario, statuses: attempts.map((item) => item.status), retry_reasons: attempts.slice(1).map((item) => item.retry_reason) });
    }
    return { ...group, records: [...scenarios.values()].flat().length, scenarios: first.length, first_attempt: count(first), last_attempt: count(last), repeated,
      not_passed_first: first.filter((item) => item.status !== 'PASS').map(({ scenario, status, reason }) => ({ scenario, status, reason })) };
  });
}

// A finished operation, a released input and a working API are three separate findings.
// An operation that ended before it could be cancelled is not evidence of cancellation.
export function classifyRelease(row) {
  const keysReleased = row.keys_after === 0 && row.keys_later === 0;
  let cause = 'unexpected_end';
  if (row.reason === row.expected) cause = row.expected === 'cancelled' ? 'cancelled' : 'expected_end';
  else if (row.expected === 'cancelled') cause = 'ended_before_cancel';
  return { cause, input_released: keysReleased, api_available: row.ping === true };
}

export function summarizeReleases(rows) {
  const result = { cases: rows.length, causes: {}, input_released: 0, api_available: 0 };
  for (const row of rows) {
    const item = classifyRelease(row);
    result.causes[item.cause] = (result.causes[item.cause] ?? 0) + 1;
    if (item.input_released) result.input_released++;
    if (item.api_available) result.api_available++;
  }
  return result;
}

function selfTest() {
  const expect = (condition, text) => { if (!condition) throw new Error(`self-test: ${text}`); };
  const throws = (action, pattern, text) => {
    try { action(); } catch (error) { expect(pattern.test(error.message), `${text}: ${error.message}`); return; }
    throw new Error(`self-test: ${text} was accepted`);
  };
  const base = { dll_sha256: 'A'.repeat(64), matrix_sha256: 'B'.repeat(64), session: 's1', attempt: 1, reason: '' };
  const rows = [
    { ...base, scenario: 'one', status: 'PASS' },
    { ...base, scenario: 'two', status: 'ERROR', reason: 'client' },
    { ...base, scenario: 'two', status: 'PASS', session: 's2', attempt: 2, retry_reason: 'client error' },
    { ...base, scenario: 'three', status: 'PASS' },
    { ...base, scenario: 'three', status: 'FAIL', session: 's2', attempt: 2, retry_reason: 'check' }
  ];
  const [group] = summarize(rows);
  expect(group.scenarios === 3 && group.records === 5, 'counts');
  expect(group.first_attempt.PASS === 2 && group.first_attempt.ERROR === 1, 'a repeat replaced the first attempt');
  expect(group.last_attempt.PASS === 2 && group.last_attempt.FAIL === 1, 'last attempts');
  expect(group.repeated.length === 2, 'repeats must be listed');
  expect(summarize([...rows, { ...base, dll_sha256: 'C'.repeat(64), scenario: 'one', status: 'FAIL' }]).length === 2, 'two builds were mixed');
  throws(() => summarize([...rows, { ...base, scenario: 'one', status: 'PASS' }]), /not numbered/, 'a duplicate attempt');
  throws(() => summarize([{ ...base, scenario: 'x', status: 'PASS', attempt: 2, retry_reason: 'r' }]), /not numbered/, 'a missing first attempt');
  throws(() => summarize([{ ...base, scenario: 'x', status: 'PASS', attempt: 2 }]), /retry_reason/, 'an unexplained repeat');
  throws(() => summarize([{ ...base, scenario: 'x', status: 'OK' }]), /unknown status/, 'an unknown status');
  throws(() => summarize([{ ...base, dll_sha256: '', scenario: 'x', status: 'PASS' }]), /dll_sha256/, 'a record without a build');
  const release = { keys_after: 0, keys_later: 0, ping: true };
  expect(classifyRelease({ ...release, expected: 'cancelled', reason: 'target_dead' }).cause === 'ended_before_cancel', 'an early end counted as a cancellation');
  expect(classifyRelease({ ...release, expected: 'cancelled', reason: 'cancelled' }).cause === 'cancelled', 'a cancellation');
  expect(classifyRelease({ ...release, expected: 'timed_out', reason: 'timed_out' }).cause === 'expected_end', 'an expected end');
  expect(!classifyRelease({ ...release, keys_later: 1, expected: 'cancelled', reason: 'cancelled' }).input_released, 'a key held later');
  console.log('PASS: trial summary self-test');
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [mode, file] = process.argv.slice(2);
  if (mode === '--self-test') selfTest();
  else if ((mode === '--trials' || mode === '--releases') && file) {
    const rows = fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '').split(/\r?\n/).filter((line) => line.trim()).map((line) => JSON.parse(line));
    console.log(JSON.stringify(mode === '--trials' ? summarize(rows) : summarizeReleases(rows), null, 2));
  } else {
    console.error('Usage: node tools/summarize-trials.mjs --self-test | --trials FILE.jsonl | --releases FILE.jsonl');
    process.exit(1);
  }
}