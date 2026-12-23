import { query } from './db';
import { CONFIG_FIELDS } from './gamefiles';

// What the game server really uses, reported by the server itself (table
// site_server_state, written by data/globalevents/scripts/admin_commands.lua)

/** The server reports at least every 10 seconds */
const SILENT_AFTER_SECONDS = 30;

function parse(text: string | undefined) {
	const values: Record<string, string> = {};
	for (const line of (text ?? '').split('\n')) {
		const at = line.indexOf('=');
		if (at > 0) values[line.slice(0, at)] = line.slice(at + 1).replace(/\\(.)/g, (_, char) => (char === 'n' ? '\n' : char));
	}
	return values;
}

/** Whether the server runs, and the settings it uses (null: it never reported) */
export async function serverState() {
	const rows = await query<{ name: string; settings: string; age: number }>(
		'SELECT name, settings, TIMESTAMPDIFF(SECOND, updated_at, UTC_TIMESTAMP()) AS age FROM site_server_state'
	);
	const now = rows.find((row) => row.name === 'now');
	if (!now) return { running: false, uses: null };
	const uses = parse(now.settings);
	const start = parse(rows.find((row) => row.name === 'start')?.settings);
	for (const field of CONFIG_FIELDS) if ('restart' in field && field.key in start) uses[field.key] = start[field.key];
	return { running: now.age < SILENT_AFTER_SECONDS, uses };
}

/** The settings where the server uses something else than what is saved */
export function waitingSettings(saved: Record<string, string>, uses: Record<string, string> | null) {
	if (!uses) return [];
	return CONFIG_FIELDS.filter((field) => field.key in saved && field.key in uses && saved[field.key] !== uses[field.key]).map((field) => field.key as string);
}
