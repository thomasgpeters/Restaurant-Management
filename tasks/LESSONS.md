# Lessons

Rules recorded after corrections from the owner. Read at session start.

## Test against the real ALS, never a mock
- Do not write mock servers or mock-based tests. ALS is easy to stand up here: load `sql/schema.sql` and a seed into a
  scratch Postgres, run `ApiLogicServer create --db_url=...`, run it, and test against it.
- Why it matters: the live ALS exposed problems a mock hid (integer filters cast to VARCHAR on psycopg 3, date filters,
  an aborted session after one error, orders that cannot be deleted while lines exist, three error body shapes).
