import { fail, type RequestEvent } from '@sveltejs/kit';
import { currentPrefix, newCharacterName, staffBaseName, staffBaseNameError } from '$lib/staffname';
import { DELETION_DAYS } from './accounts';
import { sendCommand } from './commands';
import { execute, queryOne } from './db';
import { characterNameError } from './names';
import { audit, requireStaff } from './staff';

// Renaming, deleting and restoring any character, for gods: the actions
// behind CharacterActions.svelte. A deleted character waits DELETION_DAYS
// days, on the account page too; `deleted` = 1 marks that staff did it, so
// the game refuses its login and the player cannot restore it.

async function target(form: FormData) {
	return queryOne<{ id: number; name: string; account_id: number }>('SELECT id, name, account_id FROM players WHERE name = :name', {
		name: String(form.get('player') ?? '')
	});
}

export const characterActions = {
	renameCharacter: async (event: RequestEvent) => {
		await requireStaff(event, 'punishHard');
		const form = await event.request.formData();
		const player = await target(form);
		if (!player) return fail(400, { error: 'No such character.' });
		const typed = String(form.get('newName') ?? '');
		const name = newCharacterName(player.name, typed);
		if (name === player.name) return fail(400, { error: `It is already called ${name}.` });
		const error = currentPrefix(player.name)
			? (staffBaseNameError(staffBaseName(typed)) ??
				((await queryOne('SELECT id FROM players WHERE name = :name AND id <> :id', { name, id: player.id })) ? `The name ${name} is taken. Give another.` : null))
			: await characterNameError(name, player.id);
		if (error) return fail(400, { error });
		// The game keeps the name of a character that is online
		const result = await execute('UPDATE players SET name = :name WHERE id = :id AND id NOT IN (SELECT player_id FROM players_online)', {
			name,
			id: player.id
		});
		if (!result.affectedRows) return fail(400, { error: `Log out or kick ${player.name} first.` });
		await execute('DELETE FROM player_namelocks WHERE player_id = :id', { id: player.id });
		await audit(event, 'player.rename', `Renamed ${player.name} to ${name}`, { accountId: player.account_id, player: name });
		return { message: `${player.name} is now called ${name}.` };
	},
	deleteCharacter: async (event: RequestEvent) => {
		const staff = await requireStaff(event, 'punishHard');
		const player = await target(await event.request.formData());
		if (!player) return fail(400, { error: 'No such character.' });
		await execute('UPDATE players SET deletion = UNIX_TIMESTAMP() + :seconds, deleted = 1 WHERE id = :id', {
			seconds: DELETION_DAYS * 86400,
			id: player.id
		});
		if (await queryOne('SELECT player_id FROM players_online WHERE player_id = :id', { id: player.id })) {
			await sendCommand('kick', staff.name, { target: player.name });
		}
		await audit(event, 'player.delete', `Deleted ${player.name}, to be removed in ${DELETION_DAYS} days`, { accountId: player.account_id, player: player.name });
		return { message: `${player.name} cannot log in any more and is removed in ${DELETION_DAYS} days. Until then you can restore it.` };
	},
	restoreCharacter: async (event: RequestEvent) => {
		await requireStaff(event, 'punishHard');
		const player = await target(await event.request.formData());
		if (!player) return fail(400, { error: 'No such character.' });
		await execute('UPDATE players SET deletion = 0, deleted = 0 WHERE id = :id', { id: player.id });
		await audit(event, 'player.restore', `Restored ${player.name}`, { accountId: player.account_id, player: player.name });
		return { message: `${player.name} is restored and can log in again.` };
	}
};
