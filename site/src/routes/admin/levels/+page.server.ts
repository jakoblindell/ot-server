import { fail, type RequestEvent } from '@sveltejs/kit';
import { applyFile } from '$lib/server/apply';
import { available, checkContent, readConfig, readStaged, saveStaged } from '$lib/server/gamefiles';
import { readStages, readVocations, STAGES_FILE, VOCATIONS_FILE, writeStages, writeVocations } from '$lib/server/progress';
import { audit, requireStaff } from '$lib/server/staff';
import type { Stage } from '$lib/progress';
import type { Actions, PageServerLoad } from './$types';

export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'files');
	if (!(await available())) return { available: false as const };
	const [stages, vocations, config] = await Promise.all([readStaged(STAGES_FILE), readStaged(VOCATIONS_FILE), readStaged('config.lua')]);
	const settings = config ? readConfig(config.content) : {};
	return {
		available: true as const,
		stages: stages ? readStages(stages.content) : [],
		vocations: vocations ? readVocations(vocations.content) : [],
		stagesOn: settings.experienceStages !== 'false',
		rateExp: settings.rateExp ?? '1'
	};
};

async function save(event: RequestEvent, file: string, form: FormData, what: string, change: (content: string) => string) {
	const staff = await requireStaff(event, 'files');
	const current = await readStaged(file);
	if (!current) return fail(404, { error: `${file} is missing.` });
	let content: string;
	try {
		content = change(current.content);
	} catch (cause) {
		return fail(400, { error: `Not saved. ${(cause as Error).message}.` });
	}
	const problem = checkContent(file, content);
	if (problem) return fail(400, { error: `Not saved: ${problem}` });

	const message = String(form.get('message') ?? '').trim().slice(0, 200);
	const changed = await saveStaged(file, content, staff.name, message || `Edit ${what}`);
	if (changed) await audit(event, 'files.edit', `Edited ${file}${message ? `: ${message}` : ''}`);
	if (form.get('when') !== 'now') return { message: changed ? 'Saved for the next restart.' : 'No changes to save.' };

	const applied = await applyFile(event, file, staff.name);
	if (applied.state === 'failed') return fail(400, { error: applied.message });
	if (applied.state === 'waiting') return { warning: applied.message };
	return { message: `The new ${what} are live on the server.` };
}

export const actions: Actions = {
	stages: async (event) => {
		const form = await event.request.formData();
		const rates = form.getAll('rate').map(String);
		const stages: Stage[] = form.getAll('from').map((from, index) => ({ from: Number(from || NaN), rate: Number(rates[index] || NaN) }));
		return save(event, STAGES_FILE, form, 'experience stages', (content) => writeStages(content, stages));
	},
	vocations: async (event) => {
		const form = await event.request.formData();
		return save(event, VOCATIONS_FILE, form, 'vocation values', (content) =>
			writeVocations(content, (id, key) => {
				const value = form.get(`${id}.${key}`);
				return value === null ? null : String(value);
			})
		);
	}
};
