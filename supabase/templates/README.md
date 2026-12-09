# Email templates

The email Supabase sends when someone signs in to share a level: a code to type into the level editor, with no link. Paste [sign_in_code.html](sign_in_code.html) into both of these templates in the project's dashboard (Authentication, then Emails, then Templates, in **Source**), each with the subject `Your Crash 1 N-Hanced sign-in code`:

- **Confirm signup**: an email's first sign-in
- **Magic Link**: every sign-in after that

Styles are written on each tag, as most mail apps ignore `<style>` blocks.
