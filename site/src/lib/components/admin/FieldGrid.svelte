<script lang="ts">
	import type { Field } from '$lib/monsterfields';

	// Fields with plain names in even columns. `get` gives a field's text in
	// the file (undefined: not there), `set` changes it (null: takes it out).
	// Fields the file does not have are offered under "More".
	let {
		fields,
		get,
		set,
		keys = [],
		negative = true
	}: {
		fields: Field[];
		get: (key: string) => string | undefined;
		set: (key: string, value: string | null) => void;
		/** everything the file has, so that nothing unknown is hidden */
		keys?: string[];
		/** amounts are damage (below 0 in the file) */
		negative?: boolean;
	} = $props();

	const known = $derived(new Set(fields.map((field) => field.key)));
	const shown = $derived<Field[]>([
		...fields.filter((field) => field.always || get(field.key) !== undefined),
		...keys.filter((key) => !known.has(key)).map((key) => ({ key, label: key, kind: 'text' as const }))
	]);
	const switches = $derived(shown.filter((field) => field.kind === 'yesno'));
	const inputs = $derived(shown.filter((field) => field.kind !== 'yesno'));
	const more = $derived(fields.filter((field) => !field.always && get(field.key) === undefined));

	const display = (field: Field) => {
		const value = get(field.key) ?? '';
		if (value === '' || !Number.isFinite(Number(value))) return value;
		if (field.kind === 'seconds') return String(Number(value) / 1000);
		if (field.kind === 'amount') return String(Math.abs(Number(value)));
		if (field.kind === 'turns') return String(Number(value) + 1);
		return value;
	};
	const store = (field: Field, text: string) => {
		if (isText(field)) return set(field.key, text);
		if (text.trim() === '') return set(field.key, null);
		const number = Number(text.replace(',', '.'));
		// (not a number: the field goes back to what it was)
		if (!Number.isFinite(number)) return;
		if (field.kind === 'seconds') set(field.key, String(Math.round(number * 1000)));
		else if (field.kind === 'amount') set(field.key, String(negative && number ? -Math.abs(number) : Math.abs(number)));
		else if (field.kind === 'turns') set(field.key, String(Math.max(1, Math.round(number) - 1)));
		else set(field.key, String(Math.round(number)));
	};
	const isText = (field: Field) => field.kind === 'text' || field.kind === 'monster';
</script>

{#if switches.length}
	<div class="switches">
		{#each switches as field (field.key)}
			<label class="switch" title={field.key}>
				<input type="checkbox" checked={['1', 'true', 'yes'].includes((get(field.key) ?? '').toLowerCase())} onchange={(event) => set(field.key, event.currentTarget.checked ? '1' : '0')} />
				<span>{field.label}{#if field.hint}<small>{field.hint}</small>{/if}</span>
			</label>
		{/each}
	</div>
{/if}
{#if inputs.length || more.length}
	<div class="field-grid">
		{#each inputs as field (field.key)}
			<div class="cell" class:wide={isText(field)}>
				<label title={field.key}>
					<span class="label">{field.label}</span>
					<span class="control">
						{#if field.choices}
							{@const value = get(field.key) ?? ''}
							<select {value} onchange={(event) => set(field.key, event.currentTarget.value)}>
								{#if !field.choices.some((choice) => choice.value === value)}<option {value}>{value || '–'}</option>{/if}
								{#each field.choices as choice (choice.value)}<option value={choice.value}>{choice.label}</option>{/each}
							</select>
						{:else}
							<input
								value={display(field)}
								inputmode={isText(field) ? undefined : 'decimal'}
								list={field.kind === 'monster' ? 'monster-names' : undefined}
								onchange={(event) => (store(field, event.currentTarget.value), (event.currentTarget.value = display(field)))}
							/>
							{#if field.unit}<span class="unit">{field.unit}</span>{/if}
						{/if}
						{#if !field.always}
							<button type="button" class="icon-btn" title="Take out: {field.label}" aria-label="Take out: {field.label}" onclick={() => set(field.key, null)}>×</button>
						{/if}
					</span>
				</label>
				{#if field.hint}<span class="hint">{field.hint}</span>{/if}
			</div>
		{/each}
		{#if more.length}
			<div class="cell">
				<label>
					<span class="label">More</span>
					<span class="control">
						<select
							value=""
							onchange={(event) => {
								const field = more.find(({ key }) => key === event.currentTarget.value);
								if (field) set(field.key, field.choices?.[0].value ?? (isText(field) ? '' : '1'));
								event.currentTarget.value = '';
							}}
						>
							<option value="">Add a setting…</option>
							{#each more as field (field.key)}<option value={field.key}>{field.label}</option>{/each}
						</select>
					</span>
				</label>
			</div>
		{/if}
	</div>
{/if}

<style>
	.field-grid {
		display: grid;
		grid-template-columns: repeat(auto-fill, minmax(180px, 1fr));
		gap: 14px 16px;
		align-items: start;
	}
	.switches + .field-grid {
		margin-top: 16px;
	}
	.cell {
		min-width: 0;
	}
	.label {
		overflow: hidden;
		text-overflow: ellipsis;
		white-space: nowrap;
		display: block;
		margin-bottom: 4px;
		font-size: 13px;
		color: var(--a-muted);
	}
	.control {
		display: flex;
		align-items: center;
		gap: 8px;
	}
	.control input,
	.control select {
		flex: 1 1 0;
		width: 100%;
		min-width: 0;
	}
	.unit {
		flex: none;
		font-size: 13px;
		color: var(--a-muted);
	}
	.hint,
	.switch small {
		display: block;
		margin-top: 3px;
		font-size: 12px;
		color: var(--a-muted);
	}
	.switches {
		display: grid;
		grid-template-columns: repeat(auto-fill, minmax(200px, 1fr));
		gap: 4px 16px;
	}
	.switch {
		display: flex;
		align-items: center;
		gap: 10px;
		min-height: 36px;
		cursor: pointer;
	}
	@media (min-width: 900px) {
		.wide {
			grid-column: span 2;
		}
	}
	@media (max-width: 480px) {
		.field-grid {
			grid-template-columns: 1fr 1fr;
		}
		.wide {
			grid-column: 1 / -1;
		}
		.switches {
			grid-template-columns: 1fr;
		}
	}
</style>
