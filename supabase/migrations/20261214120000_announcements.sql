-- announcements the launcher shows when it opens (see supabase/README.md).
-- added by hand in the dashboard's Table Editor; the launcher and tools only read them

create table public.announcements (
  id bigint generated always as identity primary key,
  message text not null check (char_length(message) between 1 and 250),
  hidden boolean not null default false, -- taken down by hand in the dashboard
  created_at timestamptz not null default now()
);

alter table public.announcements enable row level security;

create policy "anyone reads announcements that aren't hidden" on public.announcements
  for select using (not hidden);

revoke insert, update, delete on public.announcements from anon, authenticated;
