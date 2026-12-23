import { fail } from '@sveltejs/kit';
import { applyFile } from '$lib/server/apply';
import { available, CONFIG_FIELDS, readConfig, readStaged, saveStaged, writeConfig } from '$lib/server/gamefiles';
import { serverState, waitingSettings } from '$lib/server/serverstate';
import { getSettings, setSetting, SITE_FIELDS, siteFieldError } from '$lib/server/settings';
import { audit, requireStaff } from '$lib/server/staff';
import type { Actions, PageServerLoad } from './$types';

export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'files');
	const site = { siteFields: SITE_FIELDS, siteValues: await getSettings() };
	if (!(await available())) return { available: false as const, ...site };
	const [file, state] = await Promise.all([readStaged('config.lua'), serverState()]);
	const values = file ? readConfig(file.content) : {};
	return { available: true as const, fields: CONFIG_FIELDS, values, uses: state.uses ?? {}, waiting: waitingSettings(values, state.uses), ...site };
};

export const actions: Actions = {
	game: async (event) => {
		const staff = await requireStaff(event, 'files');
		const form = await event.request.formData();
		const file = await readStaged('config.lua');
		if (!file) return fail(500, { error: 'config.lua is missing.' });
		const before = readConfig(file.content);
		const values: Record<string, string> = {};
		for (const field of CONFIG_FIELDS) {
			values[field.key] = field.kind === 'boolean' ? (form.get(field.key) === 'on' ? 'true' : 'false') : String(form.get(field.key) ?? '').replace(/\r\n?/g, '\n').trim();
		}
		let content: string;
		try {
			content = writeConfig(file.content, values);
		} catch (error) {
			return fail(400, { error: (error as Error).message });
		}
		const after = readConfig(content);
		const fields = CONFIG_FIELDS.filter((field) => before[field.key] !== after[field.key]);
		const changed = fields.map((field) => `${field.key} ${before[field.key] || '(empty)'} → ${after[field.key] || '(empty)'}`).join(', ');
		if (fields.length) {
			await saveStaged('config.lua', content, staff.name, `Config: ${changed}`);
			await audit(event, 'files.config', `Config: ${changed}`);
		}
		if (form.get('when') !== 'now') return { message: fields.length ? `Saved for the next restart: ${changed}.` : 'Nothing changed.' };

		// (also with nothing changed: an earlier save may still be waiting)
		const applied = await applyFile(event, 'config.lua', staff.name);
		if (applied.state === 'failed') return fail(400, { error: applied.message });
		if (applied.state === 'waiting') return { warning: applied.message };
		// what the server itself says it uses now
		const waiting = waitingSettings(after, (await serverState()).uses);
		if (!waiting.length) return { message: fields.length ? `Live on the server: ${changed}.` : 'The server uses these settings.' };
		const labels = CONFIG_FIELDS.filter((field) => waiting.includes(field.key)).map((field) => field.label);
		return { warning: `Saved. ${labels.join(' and ')} ${labels.length > 1 ? 'change' : 'changes'} when the server restarts; everything else is live.` };
	},
	site: async (event) => {
		await requireStaff(event, 'files');
		const form = await event.request.formData();
		const before = await getSettings();
		const changes: { key: string; value: string }[] = [];
		for (const field of SITE_FIELDS) {
			const value = String(form.get(field.key) ?? '').trim();
			const error = siteFieldError(field, value);
			if (error) return fail(400, { error });
			if (value !== before[field.key]) changes.push({ key: field.key, value });
		}
		if (!changes.length) return { message: 'Nothing changed.' };
		const changed = changes.map(({ key, value }) => `${key} ${before[key] || '(empty)'} → ${value || '(empty)'}`).join(', ');
		for (const { key, value } of changes) await setSetting(key, value);
		await audit(event, 'site.settings', `Website settings: ${changed}`);
		return { message: `Live now: ${changed}.` };
	}
};
