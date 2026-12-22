-- the version of Crash 1 N-Hanced a level was last saved on, as its newest
-- upload's c1x_version.json says: a release, such as 1.9, or dev. null for a
-- level last uploaded before it was kept

alter table public.levels add column c1x_version text
  check (c1x_version ~ '^([0-9]+\.[0-9]+|dev)$' and char_length(c1x_version) <= 15);

revoke update on public.levels from authenticated;
grant update (name, version, c1x_version) on public.levels to authenticated;

create or replace view public.online_levels with (security_invoker = true) as
  select levels.id, levels.owner, levels.folder, levels.name, levels.version,
    levels.downloads, profiles.name as author, levels.updated_at, levels.c1x_version
  from public.levels
  join public.profiles on profiles.id = levels.owner
  where not levels.hidden and levels.version > 0;
