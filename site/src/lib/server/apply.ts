import type { RequestEvent } from '@sveltejs/kit';
import { commandResult, sendCommand } from './commands';
import { applyNow } from './gamefiles';
import { audit } from './staff';

export type Applied = { state: 'live' | 'waiting' | 'failed'; message: string };

/**
 * Puts a saved file live and has the server load it. "live" only when the
 * server said that it did.
 */
export async function applyFile(event: RequestEvent, file: string, by: string): Promise<Applied> {
	const reload = await applyNow(file, by);
	const result = await commandResult(await sendCommand('reload', by, { target: reload }));
	await audit(event, 'files.apply', `Applied ${file} now (reload ${reload}): ${result.status === 'pending' ? 'no answer from the server' : result.result}`);
	if (result.status === 'done') return { state: 'live', message: `${file} is live on the server.` };
	if (result.status === 'failed') return { state: 'failed', message: `Saved, but the server could not load it (${result.result}). It keeps running with what it had.` };
	return { state: 'waiting', message: 'Saved, but the server does not answer right now. It uses the change as soon as it is running.' };
}
