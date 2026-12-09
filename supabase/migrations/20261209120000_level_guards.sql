-- a level's version only goes up one zip at a time, and when it last changed is
-- the server's time; creator names are told apart ignoring case, and have no
-- control characters

create function public.guard_level_update() returns trigger
  language plpgsql set search_path = '' as $$
    begin
      if new.version not in (old.version, old.version + 1) then
        raise exception 'a level''s version goes up one at a time';
      end if;
      if new.version <> old.version then
        new.updated_at := now();
      end if;
      return new;
    end;
  $$;

create trigger guard_level_update before update on public.levels
  for each row execute function public.guard_level_update();

revoke update on public.levels from authenticated;
grant update (name, version) on public.levels to authenticated;

create unique index profiles_name_ignoring_case on public.profiles (lower(name));
alter table public.profiles add constraint profiles_name_printable
  check (name !~ '[[:cntrl:]]');
