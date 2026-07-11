# Append-Only Key-Value Store

A crash-tolerant command-line key-value database. Updates are appended to a binary log with checksums; startup replays valid records and ignores a truncated/corrupt tail. Every mutation is flushed with `fsync`.

## Build and test
```bash
make
rm -f demo.db
./kv demo.db SET language C
./kv demo.db SET project Darwin
./kv demo.db GET language
./kv demo.db LIST
./kv demo.db DEL language
./kv demo.db GET language
```

Crash-tail recovery test:
```bash
printf '\x01\x02\x03' >> demo.db
./kv demo.db LIST
```
Expected: valid earlier records are recovered and the damaged tail is ignored.
