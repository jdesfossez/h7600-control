Hand-written test data, not taken from Eventide's files: `test_db.txt` is a tiny module database
in the 0C record format with made-up, minimal fields, `test_gain.sig` is a sigfile that uses it,
and `test_pages.sig` has one of each kind of knob and menu page for the sigfile parser.

Tests that need the real module database or factory sigfiles read them from the folder named by
`H7600_DATA_DIR` (see the main README) and skip when it is not set.
