import { fail } from '@sveltejs/kit';
import { query, queryOne } from '$lib/server/db';
import { accountTypes } from '$lib/server/game';
import { audit, requireStaff } from '$lib/server/staff';
import { deleteStaffCharacter, setStaffRole, staffCharacters } from '$lib/server/staffcharacters';
import type { Actions, PageServerLoad } from './$types';

export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'staff');
	const staff = await query<{ id: number; name: string; type: number; characters: string | null; totp: number }>(
		`SELECT a.id, a.name, a.type,
			(SELECT GROUP_CONCAT(p.name ORDER BY p.level DESC SEPARATOR ', ') FROM players p WHERE p.account_id = a.id) AS characters,
			(SELECT s.totp_enabled_at IS NOT NULL FROM site_accounts s WHERE s.account_id = a.id) AS totp
		 FROM accounts a WHERE a.type > 1 ORDER BY a.type DESC, a.name`
	);
	const characters = (await staffCharacters()).map((character) => ({ ...character, online: !!character.online }));
	return { characters, members: staff.map((member) => ({ ...member, totp: !!member.totp, role: accountTypes[member.type] ?? String(member.type) })), types: accountTypes };
};

export const actions: Actions = {
	setRole: async (event) => {
		const me = await requireStaff(event, 'staff');
		const form = await event.request.formData();
		const name = String(form.get('account') ?? '').trim();
		const type = Number(form.get('type'));
		if (!(type in accountTypes)) return fail(400, { error: 'Pick a role.' });
		const account = await queryOne<{ id: number; type: number }>('SELECT id, type FROM accounts WHERE name = :name', { name });
		if (!account) return fail(400, { error: `No account named ${name}.` });
		if (account.id === me.id) return fail(400, { error: 'You cannot change your own role.' });
		const result = await setStaffRole(account.id, type, String(form.get('character') ?? ''));
		if ('error' in result) return fail(400, { error: result.error });
		await audit(event, 'staff.role', `Set ${name} to ${accountTypes[type]}`, { accountId: account.id });
		const notes = [`${name} is now ${accountTypes[type]}.`];
		if (result.created) notes.push(`Added the character ${result.created}.`);
		else if (result.existing) notes.push(`It already has the character ${result.existing}, so no new one was added.`);
		if (result.left.length) {
			notes.push(`Without powers now, but still named like staff: ${result.left.join(', ')}. Better delete it.`);
		}
		return { message: notes.join(' ') };
	},
	deleteCharacter: async (event) => {
		await requireStaff(event, 'staff');
		const form = await event.request.formData();
		const result = await deleteStaffCharacter(String(form.get('character') ?? ''));
		if ('error' in result) return fail(400, { error: result.error });
		await audit(event, 'staff.character.delete', `Deleted the staff character ${result.deleted}`, { accountId: result.accountId, player: result.deleted });
		return { message: `Deleted ${result.deleted}.` };
	}
};
