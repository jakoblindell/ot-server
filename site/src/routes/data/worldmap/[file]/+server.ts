import { readFile } from 'node:fs/promises';
import path from 'node:path';
import { error } from '@sveltejs/kit';
import { config } from '$lib/server/config';
import type { RequestHandler } from './$types';

// The whole world as a minimap file (ot-server#173). Its name is a random key
// that the game server tells only to those who may see the full map; a new
// map gets a new name (deploy/world-map.sh), so it may be cached for good.
export const GET: RequestHandler = async ({ params }) => {
	if (!/^[0-9a-f]{32}\.otmm$/.test(params.file)) error(404, 'Not found');
	const file = await readFile(path.join(config.gameFiles, 'worldmap', params.file)).catch(() => null);
	if (!file) error(404, 'Not found');
	return new Response(new Uint8Array(file), {
		headers: {
			'content-type': 'application/octet-stream',
			'cache-control': 'private, max-age=31536000, immutable',
			'access-control-allow-origin': '*'
		}
	});
};
