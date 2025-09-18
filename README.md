# Database Project

A simple database implementation in C++ with B+ tree indexing and HTTP API.

## What it does

- Stores key-value pairs using B+ tree
- Has a simple HTTP API to insert/get data
- Saves data to disk
- Basic SQL-like queries

## Building

You need:
- C++ compiler (g++ or clang++)
- CMake
- Make

```bash
mkdir build
cd build
cmake ..
make
./mini_postgres
```

## API

- `POST /insert` - Insert key-value pair
- `GET /get/:key` - Get value by key  
- `POST /query` - Run SQL query
- `GET /tree` - See tree structure
- `GET /health` - Check if server is running
- `GET /stats` - Database stats

## Example

```bash
# Insert data
curl -X POST http://localhost:8080/insert \
  -H "Content-Type: application/json" \
  -d '{"key": "name", "value": "john"}'

# Get data
curl http://localhost:8080/get/name

# Query
curl -X POST http://localhost:8080/query \
  -H "Content-Type: application/json" \
  -d '{"query": "SELECT * FROM data"}'
```

## Code structure

- `src/btree/` - B+ tree implementation
- `src/storage/` - File I/O
- `src/query/` - SQL parser
- `src/api/` - HTTP server
- `tests/` - Unit tests

## Notes

This was a school project to learn about database internals. The B+ tree implementation is basic and doesn't handle all edge cases.
