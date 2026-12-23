import { fail } from '@sveltejs/kit';
import { commandResult, sendCommand } from '$lib/server/commands';
import { config } from '$lib/server/config';
import { applyFile } from '$lib/server/apply';
import { available, clashes, discard, pendingChanges, resolveClashes, startStatus } from '$lib/server/gamefiles';
import { audit, requireStaff } from '$lib/server/staff';
import type { Actions, PageServerLoad } from './$types';

export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'files');
	if (!(await available())) return { available: false as const };
	const [changes, start, clashing] = await Promise.all([pendingChanges(), startStatus(), clashes()]);
	return { available: true as const, ...changes, start, clashes: clashing.map(({ file }) => file), serverSave: config.serverSaveTime };
};

export const actions: Actions = {
	discard: async (event) => {
		const staff = await requireStaff(event, 'files');
		const file = String((await event.request.formData()).get('file') ?? '');
		await discard(file, staff.name);
		await audit(event, 'files.discard', `Discarded the pending change to ${file}`);
		return { message: `Discarded the change to ${file}.` };
	},
	apply: async (event) => {
		const staff = await requireStaff(event, 'files');
		const file = String((await event.request.formData()).get('file') ?? '');
		try {
			const applied = await applyFile(event, file, staff.name);
			if (applied.state === 'failed') return fail(400, { error: applied.message });
			return applied.state === 'waiting' ? { warning: applied.message } : { message: applied.message };
		} catch (error) {
			return fail(400, { error: (error as Error).message });
		}
	},
	/** Everything the server can load while it runs */
	applyAll: async (event) => {
		const staff = await requireStaff(event, 'files');
		const files = (await pendingChanges()).files.filter((file) => file.reload);
		if (!files.length) return { message: 'Nothing the server can load without a restart.' };
		const failed: string[] = [];
		for (const { path } of files) {
			const applied = await applyFile(event, path, staff.name);
			if (applied.state === 'waiting') return { warning: applied.message };
			if (applied.state === 'failed') failed.push(`${path}: ${applied.message}`);
		}
		if (failed.length) return fail(400, { error: failed.join(' ') });
		return { message: `Live on the server: ${files.map(({ path }) => path).join(', ')}.` };
	},
	restart: async (event) => {
		const staff = await requireStaff(event, 'server');
		const minutes = Number((await event.request.formData()).get('minutes'));
		if (![0, 5, 15].includes(minutes)) return fail(400, { error: 'Pick when to restart.' });
		const result = await commandResult(await sendCommand('restart', staff.name, { number: minutes }));
		await audit(event, 'server.restart', minutes ? `Restart in ${minutes} minutes` : 'Restart now');
		if (result.status === 'failed') return fail(400, { error: `The server did not restart: ${result.result}` });
		if (result.status === 'pending') return { warning: 'The server does not answer right now.' };
		return { message: minutes ? `The server restarts in ${minutes} minutes; players see a warning.` : 'The server is restarting. It takes about a minute.' };
	},
	resolve: async (event) => {
		const staff = await requireStaff(event, 'files');
		const keep = (await event.request.formData()).get('keep') === 'image' ? 'image' : 'ours';
		let files: string[];
		try {
			files = await resolveClashes(keep, staff.name);
		} catch (error) {
			return fail(400, { error: `Could not merge: ${(error as Error).message}` });
		}
		await audit(event, 'files.resolve', `${keep === 'image' ? "Took the update's lines" : 'Kept our lines'} in ${files.join(', ')}`);
		return { message: keep === 'image' ? "Took the update's lines. They are listed below as pending changes." : 'Kept our lines; the server already uses them.' };
	}
};
