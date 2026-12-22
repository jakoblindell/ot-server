import { fail } from '@sveltejs/kit';
import { commandResult, sendCommand } from '$lib/server/commands';
import { applyNow, available, CONFIG_FIELDS, readConfig, readStaged, saveStaged, writeConfig } from '$lib/server/gamefiles';
import { getSettings, setSetting, SITE_FIELDS, siteFieldError } from '$lib/server/settings';
import { audit, requireStaff } from '$lib/server/staff';
import type { Actions, PageServerLoad } from './$types';

export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'files');
	const site = { siteFields: SITE_FIELDS, siteValues: await getSettings() };
	if (!(await available())) return { available: false as const, ...site };
	const file = await readStaged('config.lua');
	return { available: true as const, fields: CONFIG_FIELDS, values: file ? readConfig(file.content) : {}, ...site };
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
		const changed = CONFIG_FIELDS.filter((field) => before[field.key] !== values[field.key]).map((field) => `${field.key} ${before[field.key] || '(empty)'} → ${values[field.key] || '(empty)'}`);
		if (!changed.length) return { message: 'Nothing changed.' };
		await saveStaged('config.lua', content, staff.name, `Config: ${changed.join(', ')}`);
		await audit(event, 'files.config', `Config: ${changed.join(', ')}`);
		if (form.get('reload') !== 'on') return { message: `Saved: ${changed.join(', ')}. Goes live at the next server save.` };
		await applyNow('config.lua', staff.name);
		const result = await commandResult(await sendCommand('reload', staff.name, { target: 'config' }));
		await audit(event, 'files.apply', 'Applied config.lua now (reload config)');
		return result.status === 'failed' ? fail(400, { error: `Saved, but the reload failed: ${result.result}` }) : { message: `Live now: ${changed.join(', ')}.` };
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
