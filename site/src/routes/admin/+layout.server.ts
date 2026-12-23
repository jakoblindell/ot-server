import { openClientReportCount } from '$lib/server/clientreports';
import { pendingCount } from '$lib/server/gamefiles';
import { openReportCount } from '$lib/server/reports';
import { serverState } from '$lib/server/serverstate';
import { can, GOD, requireStaff, type Permission } from '$lib/server/staff';
import type { LayoutServerLoad } from './$types';

const ALL: Permission[] = ['players', 'punish', 'punishHard', 'news', 'server', 'staff', 'files'];

export const load: LayoutServerLoad = async (event) => {
	const account = await requireStaff(event);
	const files = can(account, 'files');
	const [pending, state] = await Promise.all([files ? pendingCount() : null, files || can(account, 'server') ? serverState() : null]);
	return {
		pending: pending ?? { reloadable: 0, restart: 0 },
		serverSilent: state !== null && state.uses !== null && !state.running,
		openReports: can(account, 'players') ? Number(await openReportCount()) : 0,
		openClientReports: can(account, 'players') ? Number(await openClientReportCount()) : 0,
		staff: {
			name: account.name,
			role: account.type >= GOD ? 'God' : 'Gamemaster',
			can: Object.fromEntries(ALL.map((permission) => [permission, can(account, permission)])) as Record<Permission, boolean>
		}
	};
};
